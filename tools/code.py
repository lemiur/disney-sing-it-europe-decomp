"""The executable and our objects side by side: instructions, and what each address in them means.

Original   functions, data and names of the executable
Object     the same of a compiled file
compare(original, object, row)   the differences of one function of config/functions.csv
The rows of kind `engine` in that file are the engine's functions built without optimisation; they are counted apart from the game's."""
import bisect
import collections
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stabs
import world
from names import ROOT

csv.field_size_limit(1 << 24)
EXE = os.path.join(ROOT, "orig", "SINGITD.ELF")
R_32, R_26, R_HI, R_LO, R_GP, R_LIT = 2, 4, 5, 6, 7, 8
INITIALISER = "_Z41__static_initialization_and_destruction_0ii"     # every file has its own under this one name
LOADS = {32: 1, 33: 2, 35: 4, 36: 1, 37: 2, 39: 4, 49: 4, 55: 8, 53: 8, 54: 16, 30: 16}
STORES = {40: 1, 41: 2, 43: 4, 57: 4, 63: 8, 61: 8, 62: 16, 31: 16}


def table(name):
    with open(os.path.join(ROOT, "config", name), encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def base_name(n):
    return re.sub(r"\.\d+$", "", n)                          # the number behind a static of a function depends on the rest of the file


class Original:
    def __init__(self):
        self.elf = stabs.Elf(EXE)
        self.at = collections.defaultdict(list)
        self.size = {}
        for r in table("symbols.csv"):
            a = int(r["address"], 16)
            self.at[a].append(r["name"])
            self.size[a] = max(int(r["size"]), self.size.get(a, 0))
        if os.path.exists(os.path.join(ROOT, "config", "variables.csv")):      # a static has no symbol, but a record
            for r in table("variables.csv"):
                a = int(r["address"], 16)
                if a and r["scope"] != "global" and r["name"] not in self.at[a]:
                    self.at[a].append(r["name"])
                    self.size[a] = max(self.size.get(a, 0), int(r["size"] or 0))
        self.starts = sorted(a for a in self.at if self.at[a])
        self.gp = self.elf.sections[".reginfo"][4]
        self.gp = struct.unpack_from("<i", self.elf.data, self.gp + 20)[0]
        listed = table("functions.csv")
        self.rows = [r for r in listed if r["kind"] != "engine"]         # the game's
        self.engine = [r for r in listed if r["kind"] == "engine"]
        records = world.load()
        self.statics = function_statics(records)
        self.initialisers = {u.file: u.start + f.start for u in records.units for f in u.funcs if f.name == INITIALISER}
        self.lines = {}
        for u in records.units:
            for f in u.funcs:
                self.lines.setdefault(f.name, f.lines)
        self.linkage = {int(r["address"], 16): bool(r["static"]) for r in self.rows if r["kind"] == "function"}

    def read(self, a, n):
        return self.elf.read(a, n)

    def words(self, a, n):
        return struct.unpack(f"<{n // 4}I", self.elf.read(a, n))

    def zeroed(self, a):
        """is the address in .bss or .sbss?"""
        return any(r[1] == 8 and r[3] <= a < r[3] + r[5] for _n, r in self.elf.list)

    def name(self, a):
        """'symbol' or 'symbol+8' or an address"""
        i = bisect.bisect_right(self.starts, a) - 1
        s = self.starts[i]
        if s == a or a < s + self.size[s]:
            return self.at[s][0] + (f"+{a - s}" if a != s else "")
        return f"0x{a:X}"

    def string(self, a):
        """the text at an address, when it looks like one"""
        b = self.elf.read(a, 1)
        if b is None:
            return None
        out = b""
        while len(out) < 2000:
            c = self.elf.read(a + len(out), 1)
            if not c or c == b"\0":
                break
            out += c
        return out if all(32 <= x < 127 or x in (9, 10, 13) or x >= 0x80 for x in out) else None


def extent(orig, address, size, ours):
    """The executable's symbol of a function that the linker had several copies of can have the size of a shorter one: take the length of ours
    when it fits before the next symbol and only zeros follow it."""
    i = bisect.bisect_right(orig.starts, address)
    end = orig.starts[i] if i < len(orig.starts) else address + size
    if size < ours <= end - address and not any(orig.words(address + ours, end - address - ours)):
        return ours
    return size


def function_statics(records):
    """{mangled name of a static of a function, as the compiler writes it: {the addresses that the function's record gives for that name}}"""
    out = collections.defaultdict(set)
    for f in records.functions:
        stack, found = [f.record.block], []
        while stack:
            b = stack.pop()
            stack += b.blocks
            found += [v for v in b.vars if v.where == "function"]
        for _a, _z, n in f.symbols:
            if n.startswith("_Z"):
                for v in found:
                    out[f"_ZZ{n[2:]}E{len(v.name)}{v.name}"].add(v.place)
    return out


def static_key(orig, name):
    """the entry of orig.statics for a name of ours; the second static of one name in a function has _0 behind it"""
    for key in (name, re.sub(r"_\d+$", "", name)):
        if key in orig.statics:
            return key
    return None


def static_place(orig, obj, name, address):
    """Is `address` of the original the static of a function, or the guard of one, that we call `name`? A static has to stand where the function's record says.
    No record names a guard: it must be a zeroed place without a name, belong to a recorded static, and one guard of ours must always be the same place."""
    guard = name.startswith("_ZGVZ")
    if guard:
        if not static_key(orig, "_ZZ" + name[5:]) or orig.at.get(address) or not orig.zeroed(address):
            return False
    else:
        key = static_key(orig, name)
        if not key or address not in orig.statics[key]:
            return False
    return obj.mapped.setdefault(name, address) == address and obj.mapped_back.setdefault(address, name) == name


class Object:
    def __init__(self, path):
        self.elf = stabs.Elf(path)
        self.data = self.elf.data
        self.sections = [r for _n, r in self.elf.list]
        self.names = [n for n, _r in self.elf.list]
        r = self.elf.sections[".symtab"]
        strs = self.sections[r[6]][4]
        self.checking = set()
        self.local = set()
        self.symbols = []                                    # (name, value, size, kind, section)
        for n, v, z, info, _o, sh in struct.iter_unpack("<IIIBBH", self.data[r[4]:r[4] + r[5]]):
            self.symbols.append((self.names[sh] if info & 15 == 3 and sh < 0xFF00 else self.elf.cstr(strs + n), v, z, info & 15, sh))
            if info == 2 and sh:                              # STB_LOCAL | STT_FUNC
                self.local.add(self.symbols[-1][0])
        self.where = {}
        self.inside = collections.defaultdict(list)
        for s in self.symbols:
            if s[3] in (0, 1, 2) and 0 < s[4] < 0xFF00 and s[0]:
                self.where.setdefault(s[0], s)
                self.inside[s[4]].append((s[1], s[0], s[2]))
        for section, v in self.inside.items():
            v.sort()
            # the assembler gives no size to a static without an initial value: it reaches to the next one
            if self.sections[section][1] == 8:
                for k, (value, name, size) in enumerate(v):
                    if not size and name.startswith("_Z"):
                        v[k] = value, name, next((x for x, _n, _z in v[k + 1:] if x > value), self.sections[section][5]) - value
        self.mapped, self.mapped_back = {}, {}               # statics of functions and guards: our name <-> the original's address
        self.own = {}                                        # name -> the address of this file's own copy (set by compare.check)
        self.relocs = collections.defaultdict(dict)          # section -> {offset: (kind, symbol)}
        for r in self.sections:
            if r[1] == 9:
                for o, info in struct.iter_unpack("<II", self.data[r[4]:r[4] + r[5]]):
                    self.relocs[r[7]][o] = info & 255, self.symbols[info >> 8]

    def bytes(self, section, offset, n):
        r = self.sections[section]
        if r[1] == 8:
            return bytes(n)
        return self.data[r[4] + offset:r[4] + offset + n]

    def owner(self, section, offset):
        """(name, offset in it) of the variable at a place of a section, or None"""
        best = None
        for v, n, z in self.inside.get(section, ()):
            if v <= offset and (offset < v + max(z, 1)) and not n.startswith(("$", ".")):
                best = n, offset - v
        return best


def signed(x):
    return x - 0x10000 if x & 0x8000 else x


class Difference(Exception):
    pass


def same_data(orig, obj, section, offset, address, size, depth=0):
    """None, or what is different between our bytes at a place of a section and the original's at an address"""
    if orig.zeroed(address):
        ours = obj.bytes(section, offset, size)
        return None if not any(ours) else "the original's is zero"
    ours, theirs = obj.bytes(section, offset, size), orig.read(address, size)
    if theirs is None:
        return f"nothing at 0x{address:X}"
    rel = obj.relocs.get(section, {})
    for k in range(0, size - size % 4 if any(offset <= o < offset + size for o in rel) else 0, 4):
        if offset + k in rel:
            _kind, sym = rel[offset + k]
            a, = struct.unpack_from("<I", theirs, k)
            why = same_place(orig, obj, sym, struct.unpack_from("<I", ours, k)[0], a, 0, depth + 1)
            if why:
                return f"at +{k}: {why}"
        elif ours[k:k + 4] != theirs[k:k + 4]:
            return f"at +{k}: {ours[k:k + 4].hex()} instead of {theirs[k:k + 4].hex()}"
    if not any(offset <= o < offset + size for o in rel) and ours != theirs:
        k = next(i for i in range(size) if ours[i] != theirs[i])
        return f"at +{k}: {ours[k:k + 8].hex()} instead of {theirs[k:k + 8].hex()}"
    return None


def same_place(orig, obj, sym, addend, address, width, depth=0, function=None):
    """Is what our symbol + addend means the thing that the original has at `address`? None, or the difference. width: of the load, 0 when the address itself is used.
    function: (our section, our start, the original's start) for a jump table"""
    name, value, _size, kind, section = sym
    if kind != 3 and not name.startswith(("$", ".L")):
        want = orig.at.get((address - addend) & 0xFFFFFFFF, [])
        if name in want or base_name(name) in [base_name(n) for n in want] or static_place(orig, obj, name, (address - addend) & 0xFFFFFFFF):
            return None
        return f"{name}{f'+{addend}' if addend else ''} instead of {orig.name(address)}"
    offset = value + addend
    label = obj.names[section]
    own = obj.owner(section, offset) if not label.startswith((".text", ".gnu.linkonce.t")) else None
    if own:
        want = orig.at.get(address - own[1], [])
        if base_name(own[0]) in [base_name(n) for n in want] or static_place(orig, obj, own[0], address - own[1]):
            return None
        return f"{own[0]}{f'+{own[1]}' if own[1] else ''} instead of {orig.name(address)}"
    if label.startswith((".text", ".gnu.linkonce.t")):
        # A header compiled alone has its own numbering for atexit callbacks.
        # Follow the pointer in the original caller and check that exact body.
        if function and not (function[2] <= address < function[2] + function[3]):
            target = obj.owner(section, offset)
            if target and not target[1] and re.fullmatch(r"__tcf_\d+", target[0]):
                if not any(re.fullmatch(r"__tcf_\d+", n) for n in orig.at.get(address, ())):
                    return f"{target[0]} instead of {orig.name(address)}"
                if target[0] in obj.checking:
                    return "recursive cleanup callback"
                obj.checking.add(target[0])
                try:
                    diff = compare(orig, obj, target[0], address, orig.size[address])
                finally:
                    obj.checking.remove(target[0])
                if diff == []:
                    return None
                return f"{target[0]} differs from cleanup at 0x{address:X}: {diff}"
        if function and section == function[0]:
            if offset - function[1] == address - function[2]:
                return None
            # the file's own static initialiser: what stands between it and its caller may differ, so it goes by its address
            start = obj.where.get(INITIALISER)
            if start and start[4] == section and start[1] == offset and not 0 <= offset - function[1] < function[3] and obj.own.get(INITIALISER) == address:
                return None
            return f"a jump to +0x{offset - function[1]:X} instead of +0x{address - function[2]:X}"
        return f"code at {label}+0x{offset:X} instead of {orig.name(address)}"
    if orig.at.get(address) and orig.size[address] and not any(n.startswith((".", "$")) for n in orig.at[address]):
        return f"a constant without a name instead of {orig.name(address)}"
    rel = obj.relocs.get(section, {})
    if offset in rel and not width:                          # a table of jumps
        k = 0
        while offset + k in rel and (k == 0 or not obj.owner(section, offset + k)):
            sym2 = rel[offset + k][1]
            theirs, = struct.unpack("<I", orig.read(address + k, 4))
            why = same_place(orig, obj, sym2, struct.unpack("<I", obj.bytes(section, offset + k, 4))[0], theirs, 0, depth + 1, function)
            if why:
                if k and function and not function[2] <= theirs < function[2] + function[3]:
                    break                                    # the table ends, another one follows in ours
                return f"entry {k // 4} of the jump table: {why}"
            k += 4
        return None
    if width:
        ours, theirs = obj.bytes(section, offset, width), orig.read(address, width)
        if ours == theirs:
            return None
        if width in (4, 8):
            f = "<f" if width == 4 else "<d"
            return f"the constant {struct.unpack(f, ours)[0]!r} instead of {struct.unpack(f, theirs)[0]!r}" if theirs else "a constant instead of nothing"
        return f"{ours.hex()} instead of {theirs.hex()}"
    r = obj.sections[section]
    raw = obj.data[r[4] + offset:r[4] + r[5]] if r[1] != 8 else b""
    ours = raw[:raw.find(b"\0") + 1]
    theirs = orig.read(address, len(ours)) if ours else None
    if ours and ours == theirs:
        if len(ours) == 1:                                   # "" or a constant that starts with zero
            more = min(16, len(raw))
            if raw[:4] != (orig.read(address, 4) or b"")[:4] and orig.string(address) != b"":
                return f"{raw[:more].hex()} instead of {(orig.read(address, more) or b'').hex()}"
        return None
    text = orig.string(address)
    return f"the text {ours[:-1]!r} instead of {text if text is not None else orig.name(address)!r}"


def references(orig, address, words):
    """{index: (address meant, width of the load or 0)} for the original's instructions that hold a part of an address"""
    out, high = {}, {}
    for i, x in enumerate(words):
        op, rs, rt, imm = x >> 26, x >> 21 & 31, x >> 16 & 31, x & 0xFFFF
        if op == 3 or op == 2:
            out[i] = (x & 0x3FFFFFF) << 2, 0
        elif op == 15:
            high[rt] = i, imm << 16
        elif rs == 28 and (op in LOADS or op in STORES or op == 9):
            out[i] = (orig.gp + signed(imm)) & 0xFFFFFFFF, LOADS.get(op, STORES.get(op, 0))
        elif rs in high and (op in LOADS or op in STORES or op in (9, 25)):
            at, hi = high[rs]
            a = (hi + signed(imm)) & 0xFFFFFFFF
            if 0x100000 <= a < 0x700000:
                out[i] = a, LOADS.get(op, STORES.get(op, 0))
                out.setdefault(at, (a, 0))
            if rt == rs:
                high.pop(rs, None)
        elif op == 13 and rs in high:                        # lui; ori is a number
            high.pop(rs)
    return out


def compare(orig, obj, name, address, size):
    """[(index, text)] of the differences; None when the object has no such function"""
    s = obj.where.get(name)
    if s is None or s[3] != 2:
        return None
    _n, start, length, _k, section = s
    ours = struct.unpack(f"<{length // 4}I", obj.bytes(section, start, length))
    theirs = orig.words(address, size)
    out = []
    if address in orig.linkage and (name in obj.local) != orig.linkage[address]:
        out.append((-1, "missing static" if orig.linkage[address] else "unexpected static"))
    if len(ours) != len(theirs):
        out.append((-1, f"{len(ours)} instructions instead of {len(theirs)}"))
    rel = obj.relocs.get(section, {})
    function = section, start, address, size
    pending = {}
    refs = references(orig, address, theirs)
    for i in range(min(len(ours), len(theirs))):
        x, y = ours[i], theirs[i]
        r = rel.get(start + 4 * i)
        if r is None:
            if x != y:
                out.append((i, ""))
            continue
        kind, sym = r
        if kind == R_26:
            if x >> 26 != y >> 26:
                out.append((i, ""))
                continue
            why = same_place(orig, obj, sym, (x & 0x3FFFFFF) << 2, (y & 0x3FFFFFF) << 2, 0, 0, function)
        elif kind == R_HI:
            if x >> 16 != y >> 16:
                out.append((i, ""))
            pending[x >> 16 & 31] = i, (x & 0xFFFF) << 16
            continue
        elif kind in (R_LO, R_GP, R_LIT):
            if x >> 16 != y >> 16 or i not in refs:
                out.append((i, "" if x >> 16 != y >> 16 else "an address instead of a number"))
                continue
            address_meant, width = refs[i]
            addend = signed(x & 0xFFFF)
            if kind == R_LO:
                addend += pending.get(x >> 21 & 31, (0, 0))[1]
            elif sym[3] == 3:
                addend += gp_of(obj)
            why = same_place(orig, obj, sym, addend, address_meant, width if kind != R_LO or width else 0, 0, function)
        else:
            why = f"relocation {kind}"
        if why:
            out.append((i, why))
    return out


def gp_of(obj):
    if not hasattr(obj, "gp"):
        r = obj.elf.sections.get(".reginfo")
        obj.gp = struct.unpack_from("<i", obj.data, r[4] + 20)[0] if r else 0
    return obj.gp


def variables(orig, obj):
    """[(name, what is different)] of the variables and tables that an object defines"""
    out = []
    if not hasattr(orig, "called"):
        orig.called = collections.defaultdict(set)
        for a in orig.starts:
            for n in orig.at[a]:
                orig.called[base_name(n)].add(a)
    for name, value, size, kind, section in obj.symbols:
        if kind != 1 or not 0 < section < 0xFF00 or not size:
            continue
        key = static_key(orig, name)
        if key:                                               # a static of a function: at the address of the function's record
            at = [obj.mapped[name]] if name in obj.mapped else list(orig.statics[key])
        else:
            at = list(orig.called.get(base_name(name), ()))   # several statics with one name: not compared
        if len(at) != 1:
            continue
        a = at[0]
        if orig.size[a] and orig.size[a] != size:
            out.append((name, f"{size} bytes instead of {orig.size[a]}"))
            continue
        why = same_data(orig, obj, section, value, a, size)
        if why:
            out.append((name, why))
    return out
