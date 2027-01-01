"""fmod_members.py [CLASS...]: the offsets that any function of FMOD reads and writes in FMOD's classes

Without CLASS it writes build/fmod_members.tsv for all classes: class, offset, access (read, write, address handed to a call), width,
number of functions, functions, what the calls and parameters tell of the type. With CLASS it prints that class.
It follows `this`, parameters that point at FMOD's classes, members whose class a call through them shows, and values saved on the stack,
along the branches of a function. It doesn't know which functions are static beyond what the headers say, and loses pointers that reach
a function in another way (a global, a list, a callback's void *): an offset that it doesn't list may still exist."""
import collections, glob, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fmod

LOAD = {32: 's1', 33: 's2', 35: '4', 36: 'u1', 37: 'u2', 39: 'u4', 49: 'float', 55: '8', 30: '16', 34: 'unaligned', 38: 'unaligned', 26: 'unaligned', 27: 'unaligned'}
STORE = {40: '1', 41: '2', 43: '4', 57: 'float', 63: '8', 31: '16', 42: 'unaligned', 46: 'unaligned', 44: 'unaligned', 45: 'unaligned'}
CALLED = set(range(1, 16)) | {24, 25, 31}


def demangle(names):
    command = (['wsl.exe', '-e'] if os.name == 'nt' else []) + ['c++filt']
    return dict(zip(names, subprocess.run(command, input='\n'.join(names), capture_output=True, text=True, check=True).stdout.split('\n')))


def split(text):
    """the parameters of a demangled name"""
    out, depth, word = [], 0, ''
    for c in text:
        depth += (c in '(<') - (c in ')>')
        if c == ',' and not depth:
            out, word = out + [word.strip()], ''
        else:
            word += c
    return [w for w in out + [word.strip()] if w and w != 'void']


def statics():
    found = set()
    for path in glob.glob(os.path.join(fmod.ROOT, 'named', 'fmod', '*', '*.h*')):
        cls = None
        for line in open(path, encoding='utf-8'):
            m = re.match(r'\s*(?:class|struct) (\w+)(?!.*;)', line)
            cls = m.group(1) if m else cls
            m = re.match(r'\s*static [^(=]*?\b(\w+)\(', line)
            if m and cls:
                found.add((cls, m.group(1)))
    return found


class Survey:
    def __init__(self):
        self.original, rows = fmod.original_and_rows()
        self.rows = [r for r in rows if int(r['size'])]
        symbols = fmod.link.table('symbols.csv')
        self.symbol = {int(s['address'], 16): s['name'] for s in symbols if s['name'].startswith(('_Z', 'FMOD'))}
        self.plain = demangle(sorted(set(self.symbol.values()) | {r['name'] for r in self.rows}))
        self.vtables = {int(s['address'], 16) + 8: self.plain[s['name']].split('FMOD::')[-1] for s in symbols if s['name'].startswith('_ZTVN4FMOD')}
        static = statics()
        self.signature = {}
        for name, text in self.plain.items():
            m = re.match(r'(?:FMOD::)?([\w:]*?)(\w+|~\w+|operator.*?)\((.*)\)(?: const)?$', text)
            if not m:
                continue
            cls, function, params = m.group(1)[:-2], m.group(2), split(m.group(3))
            method = text.startswith('FMOD::') and bool(cls) and cls[0].isupper() and function != 'validate' and (cls, function) not in static and not (
                function.endswith('Callback') and params and params[0].startswith('FMOD_'))
            self.signature[name] = (cls if method else None, params)
        self.access = collections.defaultdict(set)    # (class, offset, kind, width): functions
        self.types = collections.defaultdict(collections.Counter)  # (class, offset): what is seen of the type
        self.sizes = collections.defaultdict(set)     # class: (bytes asked for, function)
        self.asked = []                               # (function, bytes or None)
        self.member = {}                              # (class, offset): class that the member points to

    def run(self):
        for _turn in range(3):
            self.access.clear(), self.types.clear(), self.sizes.clear()
            self.asked = []
            for r in self.rows:
                self.function(r)
            self.member = {}
            for key, seen in self.types.items():
                found = [(n, t[:-1]) for t, n in seen.items() if re.fullmatch(r'\w+I\*|Global\*|MemPool\*|File\*|Codec\*|Metadata\*|Output\*', t)]
                if found:
                    self.member[key] = max(found)[1]

    def start(self, name):
        state, register = {}, 4
        cls, params = self.signature.get(name, (None, []))
        if cls:
            state[4], register = ('p', cls, 0, False), 5
        for p in params:
            if p in ('float', 'double'):
                continue
            m = re.fullmatch(r'FMOD::(\w+)\*', p)
            if register < 12:
                state[register] = ('p', m.group(1), 0, False) if m else ('arg', p)
            register += 1
        return state

    def function(self, r):
        name, address, count = r['name'], int(r['address'], 16), int(r['size']) // 4
        words = [self.original.word(address + 4 * i) for i in range(count)]
        before, todo, last_jump = {0: self.start(name)}, [0], {}

        def reach(i, state):
            if not 0 <= i < count:
                return
            old = before.get(i)
            new = dict(state) if old is None else merge(old, state)
            if new != old:
                before[i] = new
                todo.append(i)

        def merge(a, b):
            out = {}
            for k, v in a.items():
                w = b.get(k)
                if v == w:
                    out[k] = v
                elif w and v[0] == 'p' == w[0] and v[1] == w[1]:
                    out[k] = ('p', v[1], min(v[2], w[2]), True)
            return out

        while True:
            while todo:
                i = todo.pop()
                state = dict(before[i])
                x = words[i]
                op, rs, rt, fn = x >> 26, x >> 21 & 31, x >> 16 & 31, x & 63
                target = i + 1 + ((x & 0xFFFF ^ 0x8000) - 0x8000)
                branch = op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 17 and rs == 8
                jump = op in (2, 3) or op == 0 and fn in (8, 9)
                if not branch and not jump:
                    self.step(name, x, state)
                    reach(i + 1, state)
                    continue
                likely = op in (20, 21, 22, 23) or op in (1, 17) and rt & 2
                taken = dict(state)
                if i + 1 < count:
                    self.step(name, words[i + 1], taken)
                if branch:
                    reach(target, taken)
                    if not (op == 4 and rs == 0 and rt == 0):
                        reach(i + 2, state if likely else taken)
                elif op == 3 or op == 0 and fn == 9:
                    callee = self.symbol.get((x & 0x3FFFFFF) << 2 | address & 0xF0000000) if op == 3 else None
                    self.call(name, callee, taken, state.get(rs) if op == 0 else None)
                    reach(i + 2, taken)
                elif op == 2:
                    to = (x & 0x3FFFFFF) << 2 | address & 0xF0000000
                    if address <= to < address + 4 * count:
                        reach((to - address) // 4, taken)
                    else:
                        self.call(name, self.symbol.get(to), taken, None)
                elif rs != 31:
                    self.call(name, None, dict(taken), state.get(rs)) if state.get(rs, ('',))[0] == 'f' else None
                    last_jump = taken
            # the cases of a switch are only reached through a table: they start as the jump left the registers
            left = [i for i in range(count) if i not in before]
            if not left or not last_jump:
                break
            reach(left[0], last_jump)

    def step(self, name, x, state):
        op, rs, rt, rd, fn = x >> 26, x >> 21 & 31, x >> 16 & 31, x >> 11 & 31, x & 63
        imm = (x & 0xFFFF ^ 0x8000) - 0x8000
        value = lambda r: ('c', 0) if r == 0 else state.get(r)

        def put(r, v):
            if r and v is not None:
                state[r] = v
            else:
                state.pop(r, None)

        if op in LOAD:
            base, new = value(rs), None
            if rs == 29:
                new = state.get(('s', imm))
            elif base and base[0] == 'p':
                _, cls, off, indexed = base
                offset = off + imm
                if offset >= 0:
                    self.access[cls, offset, 'read' + ('[]' if indexed else ''), LOAD[op]].add(name)
                    if op == 35:
                        t = self.member.get((cls, offset))
                        new = ('p', t, 0, False, cls, offset) if t else ('m', cls, offset)
                        if t:
                            new = ('p', t, 0, False)
                            state[('from', rt)] = (cls, offset)
            elif base and base[0] == 'm' and op == 35 and imm == 0:
                new = ('v', base[1], base[2])
            elif base and base[0] == 'v' and op == 35:
                new = ('f', base[1], base[2], imm)
            if op not in (49,):
                put(rt, new)
        elif op in STORE:
            base, v = value(rs), value(rt) if op != 57 else None
            if rs == 29:
                if v:
                    state[('s', imm)] = v
                else:
                    state.pop(('s', imm), None)
            elif base and base[0] == 'p':
                _, cls, off, indexed = base
                offset = off + imm
                if offset >= 0:
                    self.access[cls, offset, 'write' + ('[]' if indexed else ''), STORE[op]].add(name)
                    if v and v[0] == 'p' and v[2] == 0 and op == 43:
                        self.types[cls, offset][v[1] + '*'] += 1
                    elif v and v[0] == 'arg':
                        self.types[cls, offset][v[1]] += 1
                    elif v and v[0] == 'c' and v[1] in self.vtables and offset == 0:
                        self.types[cls, offset]['table of ' + self.vtables[v[1]]] += 1
            elif base and base[0] == 'a' and v and v[0] == 'c' and v[1] in self.vtables and imm == 0:
                self.sizes[self.vtables[v[1]]].add((base[1], name))
            elif base and base[0] == 'arg' and v and v[0] == 'm' and base[1].endswith('*') and imm == 0:
                self.types[v[1], v[2]][base[1][:-1]] += 1
        elif op in (9, 25):
            a = value(rs)
            if a and a[0] == 'c':
                put(rt, ('c', a[1] + imm))
            elif a and a[0] == 'p':
                put(rt, ('p', a[1], a[2] + imm, a[3]))
            else:
                put(rt, None)
        elif op == 15:
            put(rt, ('c', (x & 0xFFFF) << 16))
        elif op == 13:
            a = value(rs)
            put(rt, ('c', a[1] | x & 0xFFFF) if a and a[0] == 'c' else None)
        elif op in (8, 10, 11, 12, 14, 24):
            a = value(rs)
            if op == 12 and a and a[0] == 'm':
                self.types[a[1], a[2]][f'bits {x & 0xFFFF:#x}'] += 1
            put(rt, None)
        elif op == 0:
            a, b = value(rs), value(rt)
            new = None
            if fn in (0x21, 0x25, 0x2D) and rt == 0:
                new = a
            elif fn in (0x21, 0x25, 0x2D) and rs == 0:
                new = b
            elif fn in (0x21, 0x2D) and a and b:
                if b[0] == 'p':
                    a, b = b, a
                if a[0] == 'p':
                    new = ('p', a[1], a[2] + (b[1] if b[0] == 'c' else 0), a[3] or b[0] != 'c')
                elif a[0] == b[0] == 'c':
                    new = ('c', a[1] + b[1])
            elif fn in (0x21, 0x2D):
                known = a or b
                if known and known[0] == 'p':
                    new = ('p', known[1], known[2], True)
            if fn not in (8, 0x18, 0x19, 0x1A, 0x1B) or rd:
                put(rd, new)
        elif op == 28:
            put(rd, None)
        elif op in (16, 17, 18) and rs in (0, 2):
            put(rt, None)

    def call(self, name, callee, state, pointer):
        cls, params = self.signature.get(callee, (None, []))
        if pointer and pointer[0] == 'f':
            self.types[pointer[1], pointer[2]][f'virtual +{pointer[3]:#x}'] += 1
        registers, register = [], 4
        if cls:
            registers, register = [(4, cls, True)], 5
        for p in params:
            if p not in ('float', 'double'):
                registers.append((register, p, False))
                register += 1
        for register, kind, is_this in registers:
            v = state.get(register)
            if not v:
                continue
            t = kind + '*' if is_this else kind.replace('FMOD::', '')
            if v[0] == 'm':
                self.types[v[1], v[2]][t] += 1
            elif v[0] == 'p' and v[2]:
                self.access[v[1], v[2], 'address' + ('[]' if v[3] else ''), '-'].add(name)
                if is_this:
                    self.types[v[1], v[2]]['holds ' + kind] += 1
                else:
                    self.types[v[1], v[2]]['address as ' + t] += 1
        new = None
        if callee and re.search(r'7MemPool(6calloc|5alloc)E', callee):
            size = state.get(5)
            size = size[1] if size and size[0] == 'c' else None
            self.asked.append((name, size))
            new = ('a', size) if size else None
        elif cls and re.search(r'C[12]E', callee or '') and state.get(4, ('',))[0] == 'a':
            self.sizes[cls].add((state[4][1], name))
        for r in CALLED:
            state.pop(r, None)
        if new:
            state[2] = new

    def lines(self):
        for (cls, offset, kind, width), functions in sorted(self.access.items()):
            seen = ', '.join(f'{t} x{n}' for t, n in self.types.get((cls, offset), collections.Counter()).most_common(3))
            yield cls, f'{offset:#x}\t{kind}\t{width}\t{len(functions)}\t{" ".join(sorted(functions)[:4])}\t{seen}'


def main():
    s = Survey()
    s.run()
    wanted = sys.argv[1:]
    if wanted:
        for cls, line in s.lines():
            if cls in wanted:
                print(line)
        for cls in wanted:
            print(cls, 'sizes asked for:', sorted((hex(n), f) for n, f in s.sizes.get(cls, ())))
        return
    with open(os.path.join(fmod.ROOT, 'build', 'fmod_members.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('class\toffset\taccess\twidth\tfunctions\texamples\ttype\n' + ''.join(f'{c}\t{line}\n' for c, line in s.lines()))
    offsets = collections.defaultdict(set)
    for cls, offset, _kind, _width in s.access:
        offsets[cls].add(offset)
    for cls in ('SystemI', 'ChannelI', 'SoundI', 'DSPI', 'Codec', 'EventI', 'EventGroupI', 'EventSystemI'):
        print(cls, len(offsets[cls]), 'offsets, highest', hex(max(offsets[cls] or [0])), 'sizes', sorted({hex(n) for n, _f in s.sizes.get(cls, ())}))


if __name__ == '__main__':
    main()
