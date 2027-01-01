"""link.py [--write]: link the objects of src/ with GNU ld, and see which files come out as they are in the original

Run tools/compare.py first: it leaves the objects in build/obj. Then this script
  1. finds where each section of each object stood in the original: by the symbols it defines, by what the original's
     instructions refer to, or, when nothing refers to it, by its contents between the files in front and behind
  2. lets ld put every section at that address and fill in all references. What this project doesn't have (libraries,
     programs of the vector units, code that isn't written) isn't replaced by anything: it is only known by its address
  3. compares the result with the original, word by word
A file is linked when all its functions are in src/ and every section of it, code, constants and variables, is identical.
It isn't when a function is open, or when its variables stand in another order than in the original.
--write puts the result into config/linked.csv, which tools/progress_report.py reads.
Needs GNU ld for MIPS (mips-linux-gnu-ld, on Debian and Ubuntu in binutils-mips-linux-gnu); on Windows it is started in WSL."""
import collections, csv, json, os, re, shutil, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OBJECTS, WORK = os.path.join(os.environ.get('HH_BUILD') or os.path.join(ROOT, 'build'), 'obj'), os.path.join(ROOT, 'build', 'link')
SYMTAB, NOBITS, REL = 2, 8, 9
WORD, CALL, HIGH, LOW, GPREL, LITERAL = 2, 4, 5, 6, 7, 8          # kinds of references
UNDEFINED, COMMONS = 0, (0xFFF2, 0xFF03, 0xFF04)
Symbol = collections.namedtuple('Symbol', 'name value size kind is_global section')
Section = collections.namedtuple('Section', 'name type flags address offset size link info align')


def signed(word):
    return (word & 0xFFFF ^ 0x8000) - 0x8000


class Elf:
    def __init__(self, path):
        with open(path, 'rb') as f:
            self.data = f.read()
        table, = struct.unpack_from('<I', self.data, 32)
        size, count, names = struct.unpack_from('<HHH', self.data, 46)
        raw = [struct.unpack_from('<10I', self.data, table + i * size) for i in range(count)]
        self.sections = [Section(self.text(raw[names][4] + r[0]), *r[1:9]) for r in raw]
        self.symbols = []
        for s in self.sections:
            if s.type == SYMTAB:
                texts = self.sections[s.link].offset
                self.symbols = [Symbol(self.text(texts + n), v, z, i & 15, i >> 4 != 0, at)
                                for n, v, z, i, _o, at in struct.iter_unpack('<IIIBBH', self.contents(s))]

    def text(self, offset):
        return self.data[offset:self.data.index(b'\0', offset)].decode('latin-1')

    def contents(self, s):
        return self.data[s.offset:s.offset + s.size]

    def read(self, address, size):
        for s in self.sections:
            if s.flags & 2 and s.address <= address and address + size <= s.address + s.size:
                at = s.offset + address - s.address
                return bytes(size) if s.type == NOBITS else self.data[at:at + size]
        return None

    def word(self, address):
        b = self.read(address, 4)
        return struct.unpack('<I', b)[0] if b else None

    def references(self, number):
        """[(offset, kind, symbol, the word there)] of a section"""
        s = self.sections[number]
        return [(at, info & 255, self.symbols[info >> 8], struct.unpack_from('<I', self.data, s.offset + at)[0])
                for r in self.sections if r.type == REL and r.info == number
                for at, info in struct.iter_unpack('<II', self.contents(r))]


def table(name):
    path = os.path.join(ROOT, 'config', name)
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def tidy(source, target):
    """A copy of an object as ld wants it: local symbols first; variables without a value as references to the original's.
    Returns the names and sizes of those"""
    with open(source, 'rb') as f:
        d = bytearray(f.read())
    start, = struct.unpack_from('<I', d, 32)
    size, count, _names = struct.unpack_from('<HHH', d, 46)
    heads = [struct.unpack_from('<10I', d, start + i * size) for i in range(count)]
    for number, h in enumerate(heads):
        if h[1] != SYMTAB:
            continue
        symbols = [bytes(d[k:k + 16]) for k in range(h[4], h[4] + h[5], 16)]
        symbols = [s[:4] + bytes(8) + s[12:14] + bytes(2) if struct.unpack_from('<H', s, 14)[0] in COMMONS else s for s in symbols]
        order = sorted(range(len(symbols)), key=lambda k: (symbols[k][12] >> 4 != 0, k))
        new = {old: k for k, old in enumerate(order)}
        d[h[4]:h[4] + h[5]] = b''.join(symbols[k] for k in order)
        struct.pack_into('<I', d, start + number * size + 28, sum(s[12] >> 4 == 0 for s in symbols))
        for r in heads:
            if r[1] == REL and r[6] == number:
                for k in range(r[4], r[4] + r[5], 8):
                    info, = struct.unpack_from('<I', d, k + 4)
                    struct.pack_into('<I', d, k + 4, new[info >> 8] << 8 | info & 255)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    with open(target, 'wb') as f:
        f.write(d)
    return [(s.name, s.size) for s in Elf(source).symbols if s.section in COMMONS]


class Original(Elf):
    def __init__(self, path):
        super().__init__(path)
        self.names = collections.defaultdict(list)                    # name: [(address, is it global?)]
        for s in self.symbols:
            if s.name and (0 < s.section < 0xFF00 or s.section == 0xFFF1):
                self.names[s.name].append((s.value, s.is_global))
        if not self.names:                                            # a release without a symbol table
            for row in table('functions.csv') + table('variables.csv') + table('symbols.csv'):
                self.names[row['name']].append((int(row['address'], 16), True))
        self.gp = self.names['_gp'][0][0] if '_gp' in self.names else 0
        self.files = collections.defaultdict(dict)                    # source file without its ending: {name: address}
        for row in table('functions.csv') + table('variables.csv'):
            self.files[os.path.splitext(row['file'])[0]].setdefault(row['name'], int(row['address'], 16))


def places(o, unit, original):
    """{number of a section: where it stood}, each by the majority of what says so"""
    votes, own = collections.defaultdict(collections.Counter), original.files.get(unit, {})
    for s in o.symbols:
        if s.name and '.' not in s.name and 0 < s.section < 0xFF00:
            seen = [a for a, is_global in original.names.get(s.name, []) if is_global]
            address = seen[0] if s.is_global and seen else own.get(s.name)
            if address is not None:
                votes[s.section][address - s.value] += 1
    known = lambda n: votes[n].most_common(1)[0][0] if votes[n] else None
    local = lambda s: not s.is_global and 0 < s.section < 0xFF00
    register = next((s for s in o.sections if s.name == '.reginfo'), None)
    own_gp = struct.unpack_from('<I', o.data, register.offset + 20)[0] if register else 0
    code = [i for i, s in enumerate(o.sections) if s.flags & 4 and s.size]
    for n in code + [i for i, s in enumerate(o.sections) if s.flags & 2 and i not in code and s.size and s.type != NOBITS]:
        base, high = known(n), None
        for at, kind, s, ours in o.references(n) if base is not None else []:
            there = original.word(base + at)
            if there is None:
                continue
            if kind == HIGH:
                high = s, ours, there
            elif not local(s):
                continue
            elif kind == LOW and high and high[0] == s:
                votes[s.section][((high[2] & 0xFFFF) << 16) + signed(there) - ((high[1] & 0xFFFF) << 16) - signed(ours) - s.value] += 1
            elif kind in (GPREL, LITERAL):
                votes[s.section][original.gp + signed(there) - signed(ours) - own_gp - s.value] += 1
            elif kind == WORD:
                votes[s.section][there - ours - s.value] += 1
    return {n: known(n) for n, s in enumerate(o.sections) if s.flags & 2 and s.size and s.type in (1, NOBITS) and known(n) is not None}


def by_contents(objects, placed, original):
    """Places the sections that nothing refers to, where the original has the same contents between the neighbours' sections"""
    text = {u: a for (u, n), a in placed.items() if objects[u].sections[n].name == '.text'}
    order = sorted(text, key=text.get)
    for unit, o in objects.items():
        for n, s in enumerate(o.sections):
            if not s.flags & 2 or not s.size or s.type not in (1, NOBITS) or (unit, n) in placed or unit not in text:
                continue
            def near(units):
                return next(((placed[u, k], t.size) for u in units for k, t in enumerate(objects[u].sections) if t.name == s.name and (u, k) in placed), None)
            k = order.index(unit)
            before, behind = near(order[:k][::-1]), near(order[k + 1:])
            if before and behind:
                step = max(s.align, 1)
                for a in range((sum(before) + step - 1) // step * step, behind[0] - s.size + 1, step):
                    if s.type == NOBITS or original.read(a, s.size) == o.contents(s):
                        placed[unit, n] = a
                        break


def for_ld(path):
    path = os.path.abspath(path)
    return re.sub(r'^([A-Za-z]):', lambda m: '/mnt/' + m[1].lower(), path.replace('\\', '/')) if os.name == 'nt' else path


def link(objects, placed, original):
    """ld's result, and {number of an output section: (unit, section)}"""
    path = lambda unit: os.path.join(WORK, 'obj', unit + '.o')
    order = sorted(placed, key=placed.get)
    defined = {s.name for unit, _n in placed for s in objects[unit].symbols if s.is_global and 0 < s.section < 0xFF00}
    wanted = {s.name for unit, _n in placed for s in objects[unit].symbols if s.name and s.section == UNDEFINED} - defined
    lines = [f'INPUT("{for_ld(path(u))}")' for u in sorted({u for u, _n in placed})] + ['SECTIONS {', f'_gp = {original.gp:#x};']
    lines += [f'"{n}" = {original.names[n][0][0]:#x};' for n in sorted(wanted) if n in original.names and n != '_gp']
    for i, (unit, n) in enumerate(order):
        s = objects[unit].sections[n]
        lines.append(f'.x{i} {placed[unit, n]:#x} {"(NOLOAD) " if s.type == NOBITS else ""}: SUBALIGN(1) {{ "{for_ld(path(unit))}"({s.name}) }}')
    lines += ['/DISCARD/ : { *(.reginfo .mdebug .mdebug.* .comment .pdr .gnu.attributes) }', '}']
    script, out = os.path.join(WORK, 'link.ld'), os.path.join(WORK, 'out.elf')
    with open(script, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    if os.path.exists(out):
        os.remove(out)
    r = subprocess.run((['wsl.exe', '-e'] if os.name == 'nt' else []) +
                       ['mips-linux-gnu-ld', '-EL', '-m', 'elf32ltsmip', '--no-check-sections', '--no-warn-mismatch', '-z', 'muldefs', '--noinhibit-exec',
                        '-e', '0', '-T', for_ld(script), '-o', for_ld(out)], capture_output=True, text=True, env={**os.environ, 'MSYS_NO_PATHCONV': '1'})
    if not os.path.exists(out):
        sys.exit('ld made nothing: ' + (r.stdout + r.stderr)[-1500:])
    return Elf(out), order


def main():
    exe = 'SLUS_205.68'                                               # a project without config/game.json
    if os.path.exists(os.path.join(ROOT, 'config', 'game.json')):
        with open(os.path.join(ROOT, 'config', 'game.json'), encoding='utf-8') as f:
            exe = json.load(f)['exe']
    original, objects, placed, faults = Original(os.path.join(ROOT, 'orig', exe)), {}, {}, collections.defaultdict(dict)
    shutil.rmtree(WORK, ignore_errors=True)
    for folder, _d, names in os.walk(OBJECTS):
        for name in names:
            if name.endswith('.o') and not name.endswith('.sym.o'):
                unit = os.path.relpath(os.path.join(folder, name), OBJECTS).replace('\\', '/')[:-2]
                for variable, size in tidy(os.path.join(folder, name), os.path.join(WORK, 'obj', unit + '.o')):
                    there = original.names.get(variable)
                    if not there or any(original.read(there[0][0], size) or b'\1'):
                        faults[unit][variable] = 'has no value here, but one in the original' if there else 'is not in the original'
                objects[unit] = Elf(os.path.join(WORK, 'obj', unit + '.o'))
                placed.update({(unit, n): a for n, a in places(objects[unit], unit, original).items()})
    if not objects:
        sys.exit('no objects in build/obj: run tools/compare.py first')
    by_contents(objects, placed, original)
    result, order = link(objects, placed, original)
    out = {int(s.name[2:]): s for s in result.sections if re.match(r'\.x\d+$', s.name)}
    for unit, o in objects.items():
        for n, s in enumerate(o.sections):
            if s.flags & 2 and s.size and s.type in (1, NOBITS) and (unit, n) not in placed:
                faults[unit][s.name] = 'its place is not known'
    for i, (unit, n) in enumerate(order):
        s, a = objects[unit].sections[n], placed[unit, n]
        overlap = any(0 <= k < len(order) and placed[order[min(i, k)]] + objects[order[min(i, k)][0]].sections[order[min(i, k)][1]].size > placed[order[max(i, k)]]
                      for k in (i - 1, i + 1))
        if i not in out or out[i].address != a:
            faults[unit][s.name] = 'not placed'
        elif overlap:
            faults[unit][s.name] = 'overlaps another file'
        else:
            ours, there = bytes(s.size) if s.type == NOBITS else result.contents(out[i])[:s.size], original.read(a, s.size) or b''
            wrong = sum(ours[k:k + 4] != there[k:k + 4] for k in range(0, s.size, 4))
            if wrong:
                faults[unit][s.name] = f'{wrong} of {(s.size + 3) // 4} words differ'
    files, rows = collections.defaultdict(list), []
    for row in table('functions.csv'):
        if not row.get('copy') and row.get('kind') != 'engine':
            files[row['file']].append(row)
    for file, functions in sorted(files.items()):
        unit = os.path.splitext(file)[0]
        there = {s.name.split('.')[0] for s in objects[unit].symbols if s.kind == 2 and 0 < s.section < 0xFF00} if unit in objects else set()
        missing = sum(f['name'].split('.')[0] not in there for f in functions)
        why = f'{missing} functions are not in its object' if missing else '; '.join(f'{n}: {w}' for n, w in sorted(faults[unit].items()))
        rows.append((file, sum(int(f['size']) for f in functions), 'no' if why else 'yes', why))
    linked, code = [r for r in rows if r[2] == 'yes'], sum(r[1] for r in rows)
    print(f'{len(linked)} of {len(rows)} files are linked, {sum(r[1] for r in linked):,} of {code:,} bytes ({100 * sum(r[1] for r in linked) / code:.2f}%)')
    if '--write' in sys.argv:
        with open(os.path.join(ROOT, 'config', 'linked.csv'), 'w', encoding='utf-8', newline='') as f:
            w = csv.writer(f, lineterminator='\n')
            w.writerow(('file', 'bytes', 'linked', 'why'))
            w.writerows(rows)


if __name__ == '__main__':
    main()
