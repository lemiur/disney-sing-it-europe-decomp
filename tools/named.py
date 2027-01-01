"""named.py [--write] [FILE...]: compile named/ and compare it with the original, function by function

named/ has code that is compared by the names of its functions alone: libraries, and files of the game that were
compiled without debug info. config/named.json says how each folder or file of it was compiled, and
config/named.csv lists the functions, with the per cent of the instructions that are right where one still differs. A function matches when all its instructions are the original's and everything it
refers to is the same: the same functions and variables by name, the same constants by their contents, and each variable
without a name always at one address. --write brings the files' names and the results in config/named.csv up to date.
The compilers are where config/toolchain.json or HH_COMPILERS says; on Windows they are started in WSL."""
import collections, csv, difflib, io, json, os, re, shlex, struct, subprocess, sys, tarfile

import link
from link import CALL, GPREL, HIGH, LITERAL, LOW, NOBITS, ROOT, WORD, signed

NAMED, LIST = os.path.join(ROOT, 'named'), os.path.join(ROOT, 'config', 'named.csv')
SOURCES = ('.c', '.cc', '.cpp')


def files_below(folder, ends):
    return sorted(os.path.relpath(os.path.join(top, f), ROOT).replace('\\', '/')
                  for top, _d, names in os.walk(os.path.join(ROOT, folder)) for f in names if f.endswith(ends))


def compile_all(units):
    """{unit: object} and the compiler's messages"""
    with open(os.path.join(ROOT, 'config', 'toolchain.json'), encoding='utf-8') as f:
        compilers = os.environ.get('HH_COMPILERS') or json.load(f)['compilers']
    with open(os.path.join(ROOT, 'config', 'named.json'), encoding='utf-8') as f:
        parts = json.load(f)
    buffer, lines = io.BytesIO(), []
    with tarfile.open(fileobj=buffer, mode='w', format=tarfile.USTAR_FORMAT) as tar:
        for name in units + [n for folder in ('include', 'src', 'named') for n in files_below(folder, ('.h', '.inl', '.def', '.s'))]:
            with open(os.path.join(ROOT, name), 'rb') as f:
                text = f.read().replace(b'\r\n', b'\n')
            info = tarfile.TarInfo(name)
            info.size = len(text)
            tar.addfile(info, io.BytesIO(text))
    for unit in units:
        p = next((p for p in parts if (unit in p['files'] if 'files' in p else unit.startswith('named/' + p['folder']))), None)
        if not p:                                                     # another file includes it
            continue
        plus = not unit.endswith('.c') or p.get('language') == 'c++'
        defines = [x for x in p['cflags'].split() if x[:2] in ('-D', '-U')]
        flags = [x for x in p['cflags'].split() if x[:2] not in ('-D', '-U')]
        q = lambda words: ' '.join(shlex.quote(w) for w in words)
        cc1 = p['cc1'].replace('cc1', 'cc1plus') if plus else p['cc1']
        lines.append(f"""{{ "$C"/{p['cpp']} -E -x {'c++' if plus else 'c'} -nostdinc {q(defines)} {q('-I' + i for i in p['include'])} {shlex.quote(unit)} -o {shlex.quote(unit)}.i &&
"$C"/{cc1} {shlex.quote(unit)}.i -quiet {q(flags)} -o {shlex.quote(unit)}.s < /dev/null && sed -i 's/\\r$//' {shlex.quote(unit)}.s &&
"$C"/{p['as']} {q(x for x in flags if x.startswith('-G'))} -o {shlex.quote(unit)}.o {shlex.quote(unit)}.s; }} > {shlex.quote(unit)}.log 2>&1 &
[ $((++n % 8)) != 0 ] || wait""")
    script = '\n'.join([f'C={compilers}; n=0', 'D=$(mktemp -d /dev/shm/named.XXXXXX) || exit 2', "trap 'rm -rf \"$D\"' EXIT", 'tar -x -C "$D" && cd "$D" || exit 2'] +
                       lines + ['wait', "find named \\( -name '*.o' -o -name '*.log' \\) -printf '%p\\0' | tar -c --null -T - -f -"])
    r = subprocess.run((['wsl.exe', '-e'] if os.name == 'nt' else []) + ['bash', '-s'], input=('{\n' + script + '\nexit\n}\n').encode() + buffer.getvalue(), capture_output=True)
    if r.returncode:
        sys.exit(r.stderr.decode('utf-8', 'replace')[-1500:])
    objects, messages = {}, []
    with tarfile.open(fileobj=io.BytesIO(r.stdout)) as tar:
        for m in tar:
            data = tar.extractfile(m).read()
            if m.name.endswith('.o'):
                path = os.path.join(ROOT, 'build', m.name)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, 'wb') as f:
                    f.write(data)
                objects[m.name[:-2]] = link.Elf(path)
            elif re.search(rb'error|undeclared|parse|No such|Error', data):
                messages.append(data.decode('utf-8', 'replace').strip())
    return objects, messages


def functions(o):
    """{name: (section, offset, size)}"""
    out = {}
    for n, s in enumerate(o.sections):
        if s.flags & 4 and s.size:
            starts = sorted({(x.value, x.name) for x in o.symbols if x.section == n and x.kind == 2})
            for (at, name), after in zip(starts, [x[0] for x in starts[1:]] + [s.size]):
                out[name] = n, at, after - at
    return out


class Comparison:
    """One object against the original"""

    def __init__(self, o, original, home):
        self.o, self.original, self.home = o, original, home          # home: {name: [addresses]} of the functions in config/named.csv
        self.functions, self.places = functions(o), {}
        register = next((s for s in o.sections if s.name == '.reginfo'), None)
        self.own_gp = struct.unpack_from('<I', o.data, register.offset + 20)[0] if register else 0

    def known(self, name):
        return [a for a, _g in self.original.names.get(name, [])] + self.home.get(name, [])

    def same_target(self, s, addend, address, function):
        """Is what we refer to, symbol + addend, what stands at the address in the original?"""
        if s.is_global or not 0 < s.section < 0xFF00:
            name = re.sub(r'\.\d+$', '', s.name)
            return address - addend in self.known(name)
        section, at = self.o.sections[s.section], s.value + addend
        if section.flags & 4:                                         # in the code: another function of this file, or a place in this one
            for name, (n, start, size) in self.functions.items():
                if n == s.section and start <= at < start + size:
                    return address - (at - start) in ([function[1]] if name == function[0] else self.known(name))
            return False
        if self.places.setdefault((s.section, at), address) != address:
            return False
        if section.type == NOBITS:
            there = self.original.read(address, 4)
            return there is not None and not any(there)
        pointers = {offset: (x, word) for offset, _k, x, word in self.o.references(s.section)}
        ours = self.o.contents(section)[at:]
        if at in pointers:                                            # a table of addresses
            x, word = pointers[at]
            there = self.original.word(address)
            return there is not None and (self.same_target(x, word, there, function))
        end = ours.find(b'\0') + 1
        text = end > 2 and all(31 < c < 127 or c in (9, 10, 13) or c > 160 for c in ours[:end - 1])
        size = end if text else min(4, len(ours))
        return self.original.read(address, size) == ours[:size]

    def differences(self, name, address, size):
        """Offsets of the instructions that differ; None for a wrong length"""
        n, start, length = self.functions[name]
        code = self.o.contents(self.o.sections[n])[start:start + length]
        while len(code) > size and not any(code[-4:]):                # alignment behind the function
            code = code[:-4]
        if len(code) != size:
            return None
        references = {at - start: (kind, s) for at, kind, s, _w in self.o.references(n) if start <= at < start + size}
        wrong, high, function = [], {}, (name, address)
        for at in range(0, size, 4):
            ours, = struct.unpack_from('<I', code, at)
            there = self.original.word(address + at)
            kind, s = references.get(at, (0, None))
            if kind == CALL:
                ok = ours >> 26 == there >> 26 and self.same_target(s, (ours & 0x3FFFFFF) << 2, (there & 0x3FFFFFF) << 2, function)
            elif kind == HIGH:
                high[s, ours >> 16 & 31] = high[s] = ours, there
                ok = ours >> 16 == there >> 16
            elif kind in (LOW, GPREL, LITERAL):
                ok = ours >> 16 == there >> 16
                if ok and kind == LOW:
                    first = high.get((s, ours >> 21 & 31)) or high.get(s)
                    ok = bool(first) and self.same_target(s, ((first[0] & 0xFFFF) << 16) + signed(ours), ((first[1] & 0xFFFF) << 16) + signed(there), function)
                elif ok:
                    ok = self.same_target(s, signed(ours) + (0 if s.is_global else self.own_gp), self.original.gp + signed(there), function)
            else:
                ok = ours == there and not kind
                if ok and ours >> 26 == 0 and ours & 63 in (0x21, 0x25, 0x2D) and not ours >> 16 & 31:     # move: the high half of an address goes along
                    copies = {(x[0], ours >> 11 & 31): y for x, y in high.items() if isinstance(x, tuple) and x[1] == ours >> 21 & 31}
                    high.update(copies)
            if not ok:
                wrong.append(at)
        return wrong

    def fits(self, name, address, size):
        """Does it match there? Only a try: what differences() notes about places without a name is forgotten again"""
        noted = dict(self.places)
        wrong = self.differences(name, address, size)
        self.places = noted
        return wrong == []

    def right(self, name, address, size, wrong):
        """Per cent of the instructions that are right. With another length: those that both have in the same order, without
        looking at addresses and constants"""
        if wrong is not None:
            return 100 * (1 - len(wrong) / (size // 4))
        n, start, length = self.functions[name]
        plain = lambda w: w >> 26 if w >> 26 in (2, 3) else w >> 16 if w >> 26 not in (0, 0x1C) else w
        ours, theirs = ([plain(w) for w, in struct.iter_unpack('<I', code)] for code in (
            self.o.contents(self.o.sections[n])[start:start + length // 4 * 4], self.original.read(address, size // 4 * 4)))
        same = sum(b.size for b in difflib.SequenceMatcher(None, ours, theirs, False).get_matching_blocks())
        return 100 * same / max(len(ours), len(theirs))


def main():
    exe = 'SLUS_205.68'                                               # a project without config/game.json
    if os.path.exists(os.path.join(ROOT, 'config', 'game.json')):
        with open(os.path.join(ROOT, 'config', 'game.json'), encoding='utf-8') as f:
            exe = json.load(f)['exe']
    original, rows = link.Original(os.path.join(ROOT, 'orig', exe)), link.table('named.csv')
    wanted = [a.replace('\\', '/') for a in sys.argv[1:] if not a.startswith('--')]
    objects, messages = compile_all(wanted or files_below('named', SOURCES))
    print(*messages, sep='\n', end='\n' * bool(messages))
    home, sizes = collections.defaultdict(list), {int(r['address'], 16): int(r['size']) for r in rows}
    for r in rows:
        home[r['name']].append(int(r['address'], 16))
    comparisons = {unit: Comparison(o, original, home) for unit, o in objects.items()}
    done = matched = 0
    for r in rows:
        where = [u for u, c in comparisons.items() if r['name'] in c.functions and (not r['file'] or u == r['file'] or '--write' in sys.argv)]
        if len(where) > 1:                                            # a name in two files: the one that matches, then the one in the list, then the nearest
            start = int(r['address'], 16)
            end = start + int(r['size'])
            where.sort(key=lambda u: (not comparisons[u].fits(r['name'], start, end - start), u != r['file'], min((min(abs(home[n][0] - end), abs(home[n][0] + sizes[home[n][0]] - start))
                                          for n in comparisons[u].functions if len(home[n]) == 1), default=1 << 32)))
        if not where:
            if not wanted or r['file'] in wanted:
                r['state'] = 'missing'
                print(f"  missing  {r['name']}")
            continue
        wrong = comparisons[where[0]].differences(r['name'], int(r['address'], 16), int(r['size']))
        r['file'], r['state'] = where[0], 'match' if wrong == [] else 'differs'
        r['right'] = '' if wrong == [] else f"{min(99.9, comparisons[where[0]].right(r['name'], int(r['address'], 16), int(r['size']), wrong)):.1f}"
        done, matched = done + 1, matched + (wrong == [])
        if wrong != []:
            print(f"  differs  {r['name']} ({where[0]}): " + ('another length' if wrong is None else f"{len(wrong)} of {int(r['size']) // 4} instructions, the first at +{wrong[0]:#x}"))
    print(f"{matched} of {done if wanted else len(rows)} functions match, {sum(int(r['size']) for r in rows if r['state'] == 'match'):,} of {sum(int(r['size']) for r in rows):,} bytes")
    if '--write' in sys.argv and not wanted:
        with open(LIST, 'w', encoding='utf-8', newline='') as f:
            w = csv.DictWriter(f, ['address', 'size', 'name', 'file', 'state', 'right'], restval='', lineterminator='\n')
            w.writeheader()
            w.writerows(rows)
    return 0 if matched == (done if wanted else len(rows)) else 1


if __name__ == '__main__':
    sys.exit(main())
