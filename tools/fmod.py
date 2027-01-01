"""fmod.py [--write] [FILE...]    compile named/fmod/ and compare it with the original, function by function
fmod.py --dis NAME|ADDRESS...  the original's instructions, with the names of what they refer to
fmod.py --side NAME FILE        the original's and our instructions next to each other

config/fmod.csv lists FMOD's functions with the original's file, config/fmod.json says how they are compiled. FMOD is counted apart from
the other libraries (tools/named.py). NAME is a mangled name or a part of one. FMOD_FLAGS replaces the flags of the compiler for a try."""
import collections, csv, io, json, os, re, shlex, struct, subprocess, sys, tarfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import link
import named
import show

ROOT, LIST, SOURCE = link.ROOT, os.path.join(link.ROOT, 'config', 'fmod.csv'), 'named/fmod'
COLUMNS = ['address', 'size', 'name', 'source', 'state', 'right', 'file']


def settings():
    with open(os.path.join(ROOT, 'config', 'fmod.json'), encoding='utf-8') as f:
        p = json.load(f)
    p['cflags'] = os.environ.get('FMOD_FLAGS') or p['cflags']
    with open(os.path.join(ROOT, 'config', 'toolchain.json'), encoding='utf-8') as f:
        p['compilers'] = os.environ.get('HH_COMPILERS') or json.load(f)['compilers']
    return p


def compile_all(units):
    """{unit: object} and the compiler's messages; four compilers at a time"""
    p, buffer, lines = settings(), io.BytesIO(), []
    headers = [n for folder in ('named/gcc32/include', 'named/newlib/include', SOURCE) for n in named.files_below(folder, ('.h', '.inl', '.hpp'))]
    with tarfile.open(fileobj=buffer, mode='w', format=tarfile.USTAR_FORMAT) as tar:
        for name in sorted(set(units + headers)):
            with open(os.path.join(ROOT, name), 'rb') as f:
                text = f.read().replace(b'\r\n', b'\n')
            info = tarfile.TarInfo(name)
            info.size = len(text)
            tar.addfile(info, io.BytesIO(text))
    q = lambda words: ' '.join(shlex.quote(w) for w in words)
    for unit in units:
        u = shlex.quote('$D/' + unit).replace("'$D/", "\"$D\"'/")  # an object stands beside its source
        flags = (os.environ.get('FMOD_FLAGS') or p.get('files', {}).get(unit, {}).get('cflags') or p['cflags']).split()
        # the original was built in the folder ps2: the texts of __FILE__ are ../src/X.cpp, and src/X.cpp for the files of the PlayStation 2
        source = shlex.quote(os.path.relpath(unit, SOURCE + '/ps2').replace(os.sep, '/'))
        include = ' '.join('-I' + (shlex.quote(os.path.relpath(i, SOURCE + '/ps2').replace(os.sep, '/')) if i.startswith(SOURCE) else f'"$D"/{i}') for i in p['include'])
        lines.append(f"""{{ cd "$D/{SOURCE}/ps2" && "$C"/{p['cpp']} -E -x c++ -nostdinc {p['defines']} {include} {source} -o {u}.i &&
"$C"/{p['cc1']} {u}.i -quiet {q(flags)} -o {u}.s < /dev/null && "$C"/{p['as']} {q(x for x in flags if x.startswith('-G'))} -o {u}.o {u}.s; }} > {u}.log 2>&1 &
[ $((++n % 4)) != 0 ] || wait""")
    script = '\n'.join([f"C={p['compilers']}; n=0", 'D=$(mktemp -d /dev/shm/fmod.XXXXXX) || exit 2', "trap 'rm -rf \"$D\"' EXIT", f'tar -x -C "$D" && cd "$D" && mkdir -p {SOURCE}/ps2 || exit 2'] +
                       lines + ['wait', "find named \\( -name '*.o' -o -name '*.log' \\) -printf '%p\\0' | tar -c --null -T - -f -"])
    r = subprocess.run((['wsl.exe', '-e'] if os.name == 'nt' else []) + ['bash', '-s'], input=('{\n' + script + '\nexit\n}\n').encode() + buffer.getvalue(), capture_output=True)
    if r.returncode:
        sys.exit(r.stderr.decode('utf-8', 'replace')[-1500:])
    objects, logs = {}, {}
    with tarfile.open(fileobj=io.BytesIO(r.stdout)) as tar:
        for m in tar:
            data = tar.extractfile(m).read()
            if m.name.endswith('.o'):
                path = os.path.join(ROOT, 'build', m.name)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, 'wb') as f:
                    f.write(data)
                objects[m.name[:-2]] = link.Elf(path)
            elif data.strip():
                logs[m.name[:-4]] = data.decode('utf-8', 'replace').strip()
    # what the compiler says of a unit that has no object, in whatever words
    messages = [text for unit, text in logs.items() if unit not in objects]
    return objects, messages


def original_and_rows():
    return link.Original(os.path.join(ROOT, 'orig', 'SINGITD.ELF')), link.table('fmod.csv')


def homes(rows):
    home = collections.defaultdict(list)
    for r in rows:
        home[r['name']].append(int(r['address'], 16))
    return home


class Names:
    """what stands at an address of the original: a symbol, a text, a number"""

    def __init__(self, original):
        self.original, self.at = original, {}
        for s in original.symbols:
            if s.name and 0 < s.section < 0xFF00 and (s.is_global or s.value not in self.at):
                self.at[s.value] = s.name
        self.starts = sorted(self.at)
        self.size = {s.value: s.size for s in original.symbols if s.name}

    def __call__(self, address):
        import bisect
        i = bisect.bisect_right(self.starts, address) - 1
        if i >= 0:
            s = self.starts[i]
            if s == address or address < s + self.size.get(s, 0):
                return self.at[s] + (f'+{address - s:#x}' if address != s else '')
        text = b''
        while len(text) < 120:
            c = self.original.read(address + len(text), 1)
            if not c or c == b'\0':
                break
            text += c
        if len(text) > 1 and all(31 < c < 127 or c in (9, 10, 13) for c in text):
            return '"' + text.decode().replace('\n', '\\n') + '"'
        word = self.original.read(address, 4)
        return f'[{address:#x}: {struct.unpack("<I", word)[0]:#x} {struct.unpack("<f", word)[0]:g}]' if word else f'{address:#x}'


def listing(original, names, address, size):
    """[(offset, text)] of the original's instructions"""
    out, high = [], {}
    for at in range(0, size, 4):
        x = original.word(address + at)
        text = show.instruction(x, address + at)
        op, rs, rt = x >> 26, x >> 21 & 31, x >> 16 & 31
        if op == 3:
            text = 'jal ' + names(x << 2 & 0x0FFFFFFF)
        elif op == 2:
            to = x << 2 & 0x0FFFFFFF
            text = f'j +{to - address:#x}' if address <= to < address + size else 'j ' + names(to)
        elif op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 17 and rs == 8:
            text = text.rsplit(' ', 1)[0] + f' +{at + 4 + link.signed(x) * 4:#x}'
        elif op == 15:
            high[rt] = (x & 0xFFFF) << 16
        elif rs in high and op in (9, 13, 32, 33, 35, 36, 37, 39, 40, 41, 43, 49, 55, 57, 63):
            value = high[rs] + (x & 0xFFFF if op == 13 else link.signed(x))
            text += '   ; ' + names(value & 0xFFFFFFFF)
        if op not in (15,) and op in (9, 13, 32, 33, 35, 36, 37, 39, 55):
            high.pop(rt, None)
        out.append((at, text))
    return out


def find(rows, text):
    if text.startswith('0x'):
        return [r for r in rows if int(r['address'], 16) == int(text, 16)]
    return [r for r in rows if r['name'] == text] or [r for r in rows if text in r['name']]


def main():
    args = sys.argv[1:]
    original, rows = original_and_rows()
    names = Names(original)
    if args[:1] == ['--dis']:
        for text in args[1:]:
            for r in find(rows, text)[:12]:
                print(f"== {r['name']}  {r['address']} {r['size']} bytes  {r['source']}")
                for at, line in listing(original, names, int(r['address'], 16), int(r['size'])):
                    print(f'{at:4x} {line}')
        return 0
    side = args[1] if args[:1] == ['--side'] else None
    wanted = [a.replace('\\', '/') for a in (args[2:] if side else args) if not a.startswith('--')]
    objects, messages = compile_all(wanted or named.files_below(SOURCE, ('.cpp',)))
    print(*[m[:1500] for m in messages], sep='\n', end='\n' * bool(messages))
    home = homes(rows)
    comparisons = {unit: named.Comparison(o, original, home) for unit, o in objects.items()}
    if side:
        # a part of a name may first meet a function that these files don't have
        found = [(r, c) for r in find(rows, side) for c in comparisons.values() if r['name'] in c.functions]
        if not found:
            sys.exit(f'no function named like {side} in {" ".join(wanted)}')
        r, c = found[0]
        address, size = int(r['address'], 16), int(r['size'])
        n, start, length = c.functions[r['name']]
        ours = [show.instruction(w, start + 4 * k) for k, (w,) in enumerate(struct.iter_unpack('<I', c.o.contents(c.o.sections[n])[start:start + length]))]
        theirs = [t for _a, t in listing(original, names, address, size)]
        wrong = c.differences(r['name'], address, size)
        print('differences at', None if wrong is None else [hex(w) for w in wrong], f'(original {size}, ours {length})')
        for k in range(max(len(ours), len(theirs))):
            a, b = theirs[k] if k < len(theirs) else '', ours[k] if k < len(ours) else ''
            if wrong is None:  # another length: the words alone, without what a relocation or a branch fills in
                mark = ' ' if a.split(' ; ')[0].split()[:1] == b.split()[:1] and re.findall(r'\$\w+', a) == re.findall(r'\$\w+', b) else '|'
            else:
                mark = '|' if k * 4 in wrong else ' '
            print(f'{4 * k:4x} {a[:70]:70} {mark} {b}')
        return 0
    done = matched = size_matched = 0
    for r in rows:
        # a name that several files have (__static_initialization_and_destruction_0) belongs to the file of its row
        where = [u for u, c in comparisons.items() if r['name'] in c.functions and (len(home[r['name']]) == 1 or os.path.basename(u) == os.path.basename(r['source']))]
        if not where:
            if r['file'] in wanted:
                r['state'], r['file'], r['right'] = '', '', ''
            continue
        address, size = int(r['address'], 16), int(r['size'])
        where.sort(key=lambda u: (not comparisons[u].fits(r['name'], address, size), u != r['file']))
        c = comparisons[where[0]]
        wrong = c.differences(r['name'], address, size)
        r['file'], r['state'] = where[0], 'match' if wrong == [] else 'differs'
        r['right'] = '' if wrong == [] else f"{min(99.9, c.right(r['name'], address, size, wrong)):.1f}"
        done, matched = done + 1, matched + (wrong == [])
        size_matched += size if wrong == [] else 0
        if wrong != [] and wanted:
            print(f"  differs  {r['name']}: {r['right']}% " + ('another length' if wrong is None else f'first at +{wrong[0]:#x}'))
    if wanted:
        print(f'{matched} of {done} functions of these files match, {size_matched:,} bytes')
    good = [r for r in rows if r['state'] == 'match']
    written = [r for r in rows if r['state']]
    print(f"FMOD: {len(good)} of {len(rows)} functions match, {sum(int(r['size']) for r in good):,} of {sum(int(r['size']) for r in rows):,} bytes; {len(written)} written")
    if '--write' in args and not wanted:
        with open(LIST, 'w', encoding='utf-8', newline='') as f:
            w = csv.DictWriter(f, COLUMNS, restval='', lineterminator='\n')
            w.writeheader()
            w.writerows(rows)
    return 0


if __name__ == '__main__':
    sys.exit(main())
