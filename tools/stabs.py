"""Read the debug records (stabs inside ECOFF .mdebug) that are in the game, as GCC 3.2 writes them for C++.

units(elf) yields a Unit for every original source file: its types, its functions (parameters, blocks with their locals, source lines) and its variables.
The records name a class without the namespace or class around it; names.py finds those in the mangled names of its methods."""
import collections
import re
import struct

N_GSYM, N_FUN, N_STSYM, N_LCSYM, N_RSYM, N_SO, N_LSYM, N_SOL, N_PSYM, N_LBRAC, N_RBRAC = (
    0x20, 0x24, 0x26, 0x28, 0x40, 0x64, 0x80, 0x84, 0xA0, 0xC0, 0xE0)
ST_LABEL, ST_PROC, ST_END, ST_STATIC_PROC = 5, 6, 8, 14


def game_source(name):
    """Where a source file of the debug records stands under src/, or None when it isn't one of the game's"""
    m = re.match(r"(?:\.\./)*src/main/(.*)", name.replace("\\", "/"))
    if not m:
        return None
    parts = []
    for p in m[1].split("/"):
        if p == "..":
            parts.pop()
        elif p != ".":
            parts.append(p)
    if parts and parts[0] in ("Frontend", "Game"):           # some files include the headers of these folders with another spelling
        parts[0] = parts[0].lower()
    if parts[:2] == ["frontend", "Screens"]:
        parts[1] = "screens"
    return "/".join(parts)


# ---------------------------------------------------------------- ELF

class Elf:
    """Just enough of a 32-bit little-endian ELF: sections, symbols, bytes by address."""

    def __init__(self, path):
        with open(path, "rb") as f:
            self.data = d = f.read()
        if d[:4] != b"\x7fELF":
            raise SystemExit(f"{path} is not an ELF file")
        off, = struct.unpack_from("<I", d, 32)
        ent, num, strx = struct.unpack_from("<HHH", d, 46)
        rows = [struct.unpack_from("<10I", d, off + i * ent) for i in range(num)]
        self.list = [(self.cstr(rows[strx][4] + r[0]), r) for r in rows]     # several sections share the name .DVP.overlay..
        self.sections = dict(self.list)

    def cstr(self, p):
        return self.data[p:self.data.index(b"\0", p)].decode("latin-1")

    def section(self, name):
        r = self.sections[name]
        return self.data[r[4]:r[4] + r[5]]

    def symbols(self, kinds=(1, 2)):
        """[(address, size, name, is_function, is_global)] from .symtab, by address"""
        r = self.sections[".symtab"]
        strs = self.list[r[6]][1][4]
        out = []
        for n, value, size, info, _o, shndx in struct.iter_unpack("<IIIBBH", self.data[r[4]:r[4] + r[5]]):
            if info & 15 in kinds and shndx and n:
                out.append((value, size, self.cstr(strs + n), info & 15 == 2, info >> 4 != 0))
        return sorted(out)

    def read(self, addr, size):
        for _n, r in self.list:
            if r[2] & 2 and r[1] != 8 and r[3] <= addr and addr + size <= r[3] + r[5]:
                p = r[4] + addr - r[3]
                return self.data[p:p + size]
        return None


def mdebug_files(elf):
    """[(file name as recorded, start address, [(stab code or None, value, string, index, symbol type, storage class)])]"""
    sec = elf.sections[".mdebug"]
    d, base = elf.section(".mdebug"), sec[4]
    head = struct.unpack_from("<23I", d, 4)
    sym, strs, nfd, fds = head[8] - base, head[14] - base, head[17], head[18] - base
    for i in range(nfd):
        adr, rss, issb, _cb, isymb, csym = struct.unpack_from("<6I", d, fds + 72 * i)
        text = lambda o: d[strs + issb + o:d.index(b"\0", strs + issb + o)].decode("latin-1")
        recs, joined = [], ""
        for j in range(csym):
            iss, value, bits = struct.unpack_from("<III", d, sym + 12 * (isymb + j))
            idx = bits >> 12
            code = idx & 0xFF if idx & 0xFFF00 == 0x8F300 else None
            s = text(iss) if iss != 0xFFFFFFFF else ""
            if code is not None and s.endswith("\\"):        # long records continue in the next one
                joined += s[:-1]
                continue
            recs.append((code, value, joined + s if code is not None else s, idx, bits & 63, bits >> 6 & 31))
            if code is not None:
                joined = ""
        so = [s for code, _value, s, *_i in recs if code == N_SO and s]
        yield next((s for s in so if not s.endswith("/")), text(rss) if rss != 0xFFFFFFFF else ""), adr, recs


# ---------------------------------------------------------------- types

SHORT = {"long int": "long", "long unsigned int": "unsigned long", "long long int": "long long", "long long unsigned int": "unsigned long long",
         "short int": "short", "short unsigned int": "unsigned short"}
SIZE = {"char": 1, "signed char": 1, "unsigned char": 1, "short int": 2, "short unsigned int": 2, "int": 4, "unsigned int": 4, "bool": 1, "float": 4,
        "long int": 8, "long unsigned int": 8, "long long int": 8, "long long unsigned int": 8, "double": 8, "long double": 8, "wchar_t": 4,
        "__int128_t": 16, "__uint128_t": 16, "__vtbl_ptr_type": 4}
PRIM = set(SIZE) | {"void", "complex int", "complex float", "complex double", "complex long double"}

Field = collections.namedtuple("Field", "name type offset bits access")                  # offset in bits; None: a static member, and bits is its mangled name
Base = collections.namedtuple("Base", "type offset virtual access")
Method = collections.namedtuple("Method", "name type mangled access const static index")
Record = collections.namedtuple("Record", "kind size bases fields methods vptr")         # vptr: its offset in bits when this very class has one
ACCESS = {"0": "private", "1": "protected", "2": "public"}


class Types:
    """The type table of one source file. A node is a tuple: ("ref", number), ("ptr", node), ("record", Record), ("enum", [(name, value)]) and so on."""

    NUMBER = re.compile(r"\d+")

    def __init__(self):
        self.t = {}            # number -> node
        self.name = {}         # number -> ("typedef" | "tag", name)

    def parse(self, s, i=0):
        c = s[i]
        if c.isdigit():
            m = self.NUMBER.match(s, i)
            n, i = int(m.group(0)), m.end()
            if i < len(s) and s[i] == "=":
                self.t[n], i = self.parse(s, i + 1)
                if self.t[n] == ("ref", n):                  # "22=22": void
                    self.t[n] = ("void",)
            return ("ref", n), i
        if c == "@":
            if s[i + 1].isdigit():                           # a pointer to a member: class, type
                cls, j = self.parse(s, i + 1)
                n, j = self.parse(s, j + 1)
                return ("member", cls, n), j
            return self.parse(s, s.index(";", i) + 1)        # an attribute, "@s32;"
        if c == "-":                                         # a built-in type, bool
            return ("range",), s.index(";", i) + 1
        if c == "r":
            j = i
            for _ in range(3):
                j = s.index(";", j) + 1
            return ("range",), j
        if c in "*&fkB":
            n, j = self.parse(s, i + 1)
            return ({"*": "ptr", "&": "reference", "f": "func", "k": "const", "B": "volatile"}[c], n), j
        if c == "#":
            if s[i + 1] == "#":
                n, j = self.parse(s, i + 2)
                return ("method", None, n, None), j + 1
            cls, j = self.parse(s, i + 1)
            ret, j = self.parse(s, j + 1)
            args = []
            while s[j] == ",":
                n, j = self.parse(s, j + 1)
                args.append(n)
            return ("method", cls, ret, args), j + 1
        if c == "x":
            tag, _rest = split_name(s[i + 2:])
            return ("xref", s[i + 1], tag), i + 3 + len(tag)
        if c == "a":
            _idx, j = self.parse(s, i + 1) if s[i + 1] != "r" else (None, i + 2)
            _idx, j = self.parse(s, j)                       # "ar1;0;24;2": an array over a range of type 1
            m = re.compile(r";(-?\d+);(-?\d+);").match(s, j)
            lo, hi = (int(x, 8) if len(x) > 1 and x[0] == "0" else int(x) for x in m.groups())
            elt, j = self.parse(s, m.end())
            return ("array", (-1 if hi == 0xFFFFFFFF else hi) - lo + 1, elt), j
        if c == "e":
            j, vals = i + 1, []
            while s[j] != ";":
                k = s.index(",", j)
                n, v = s[j:k].rsplit(":", 1)
                vals.append((n, int(v)))
                j = k + 1
            return ("enum", vals), j + 1
        if c in "su":
            return self.parse_record(s, i)
        raise ValueError(f"stab type {s[i:i + 40]!r}")

    def parse_record(self, s, i):
        m = self.NUMBER.match(s, i + 1)
        size, j, bases, fields, methods, vptr = int(m.group(0)), m.end(), [], [], [], None
        if s[j] == "!":
            m = re.compile(r"!(\d+),").match(s, j)
            j = m.end()
            for _ in range(int(m[1])):
                virtual, access = s[j] == "1", ACCESS[s[j + 1]]
                m = re.compile(r"(\d+),").match(s, j + 2)
                n, j = self.parse(s, m.end())
                bases.append(Base(n, int(m[1]), virtual, access))
                j += 1
        while s[j] != ";":
            n = split_name(s[j:])[0]
            k = j + len(n)
            if s[k + 1] == ":":
                j = k + 2
                while s[j] != ";":
                    typ, j = self.parse(s, j)
                    k = s.index(";", j + 1)
                    args, access, cv, kind = s[j + 1:k], ACCESS[s[k + 1]], s[k + 2], s[k + 3]
                    j, index = k + 4, None
                    if kind == "*":
                        m = re.compile(r"(\d+);").match(s, j)
                        index = int(m[1])
                        _context, j = self.parse(s, m.end())
                        j += 1
                    methods.append(Method(n, typ, args, access, cv in "BD", kind == "?", index))
                j += 1
                continue
            access, k = "public", k + 1
            if s[k] == "/":
                access, k = ACCESS[s[k + 1]], k + 2
            typ, k = self.parse(s, k)
            if s[k] == ":":
                j = s.index(";", k)
                fields.append(Field(n, typ, None, s[k + 1:j], access))
                j += 1
                continue
            m = re.compile(r",(\d+)(?:,(\d+))?;").match(s, k)
            j = m.end()
            if n.startswith("_vptr"):
                vptr = int(m[1])
            else:
                fields.append(Field(n, typ, int(m[1]), int(m[2]), access))
        j += 1
        if s[j:j + 1] == "~":                                # which class the pointer to the virtual table came from
            j = s.index(";", j) + 1
        return ("record", Record("union" if s[i] == "u" else "struct", size, bases, fields, methods, vptr)), j

    def define(self, stab):
        """A 'name:t...' or 'name:T...' record. A C++ class has "Tt": its tag is a type name as well.  -> (number, name, kinds)"""
        n, rest = split_name(stab)
        kinds = re.match(r"[tT]+", rest).group(0)
        node, _i = self.parse(rest, len(kinds))
        if n.strip():
            if "T" in kinds:
                self.name[node[1]] = ("tag", n)
            elif node[1] not in self.name:
                self.name[node[1]] = ("typedef", n)
        return node[1], n, kinds

    def strip(self, node):
        """the type behind numbers and typedefs"""
        while node[0] == "ref" and node[1] in self.t and not (self.name.get(node[1], (0, ""))[1] in PRIM):
            node = self.t[node[1]]
        return node

    def primitive(self, node):
        """the name of a basic type, or None"""
        node = self.strip(node)
        return self.name[node[1]][1] if node[0] == "ref" and node[1] in self.name else None

    def bits(self, node):
        """size in bits, to tell bit-fields from ordinary members"""
        node = self.strip(node)
        p = self.primitive(node)
        if p in SIZE:
            return SIZE[p] * 8
        k = node[0]
        if k == "array":
            return (self.bits(node[2]) or 0) * node[1]
        return {"ptr": 32, "reference": 32, "enum": 32}.get(k) or (node[1].size * 8 if k == "record" else self.bits(node[1]) if k in ("const", "volatile") else None)


def split_name(stab):
    """'name:rest', where the name may have :: and template arguments in it"""
    depth = i = 0
    while i < len(stab):
        c = stab[i]
        if c == "<" and not stab.startswith("operator<", max(0, i - 8)) and not stab.startswith("operator<<", max(0, i - 9)):
            depth += 1
        elif c == ">" and depth:
            depth -= 1
        elif c == ":" and not depth:
            if stab[i + 1:i + 2] != ":" or stab[i + 2:i + 3].isdigit() or stab.startswith("_Z", i + 2):
                return stab[:i], stab[i + 1:]
            i += 1
        i += 1
    return stab, ""


Var = collections.namedtuple("Var", "name type place where")      # place: offset from the frame's end, an address or a register; where: stack, register, static
Block = collections.namedtuple("Block", "start end vars blocks")  # offsets in the function
Func = collections.namedtuple("Func", "name start size static ret params block lines header once")
# lines: [(offset, line, file)]; header: the file that defines it when that isn't the unit's own; once: a link-once function, start is then no address
Unit = collections.namedtuple("Unit", "file recorded start types order funcs variables")


def units(elf, everything=False):
    """Only the game's own files, unless `everything`"""
    for recorded, adr, recs in mdebug_files(elf):
        src = game_source(recorded)
        if src or everything:
            yield read_unit(src, recorded, adr, recs)


def read_unit(src, recorded, adr, recs):
    ty, order, funcs, variables = Types(), [], [], []
    signed = lambda v: v - (1 << 32) if v >> 31 else v
    here, lines, proc, func, stack = recorded, [], None, None, []
    for code, value, s, idx, st, sc in recs:
        if code is None:
            if st == ST_LABEL and s.startswith("$LM"):
                lines.append((value - adr, idx, here))
            elif st in (ST_PROC, ST_STATIC_PROC):
                proc = [s, value - adr, 0]
                lines = lines[-1:] if lines and lines[-1][0] == value - adr else []
            elif st == ST_END and proc:
                proc[2] = value
            continue
        if code in (N_SO, N_SOL):
            if s and not s.endswith("/"):
                here = s
            continue
        if code == N_FUN:
            if not s:                                        # the end of a function
                func = None
                continue
            n, rest = split_name(s)
            if proc is None:
                raise ValueError(f"{recorded}: {s[:80]!r} has no procedure record")
            block = Block(0, proc[2], [], [])
            stack = [block]
            once = sc != 1
            first = proc[1]
            where = [(o - first, line, f) for o, line, f in lines]
            where = [(o, line, where[k + 1][2] if o == 0 and k == 0 and len(where) > 1 else f) for k, (o, line, f) in enumerate(where)]
            head = where[0][2] if where else here
            func = Func(n, first, proc[2], rest[0] == "f", ty.parse(rest, 1)[0], [], block, where, "" if head == recorded else head, once)
            funcs.append(func)
            pending = []
            lines = []
            continue
        if code == N_LBRAC:
            at = value - (0 if func.once else func.start)
            block = Block(at, 0, pending, [])
            stack[-1].blocks.append(block)
            stack.append(block)
            pending = []
            continue
        if code == N_RBRAC:
            old = stack.pop()
            new = old._replace(end=value - (0 if func.once else func.start))
            stack[-1].blocks[-1] = new
            continue
        n, rest = split_name(s)
        if not rest:
            continue
        c = rest[0]
        if code == N_LSYM and c in "tT":
            order.append(ty.define(s))
        elif code == N_PSYM and c in "pv":
            func.params.append(Var(n, ty.parse(rest, 1)[0], signed(value), "stack"))
        elif code == N_RSYM and c in "Pa":
            func.params.append(Var(n, ty.parse(rest, 1)[0], value, "register"))
        elif code == N_RSYM and c == "r":
            pending.append(Var(n, ty.parse(rest, 1)[0], value, "register"))
        elif code == N_LSYM and (c.isdigit() or c in "#*@"):
            pending.append(Var(n, ty.parse(rest, 0)[0], signed(value), "stack"))
        elif code in (N_GSYM, N_STSYM, N_LCSYM) and c in "GSV":
            var = Var(n, ty.parse(rest, 1)[0], value, {"G": "global", "S": "file", "V": "function"}[c])
            if func and c == "V":
                pending.append(var)
            else:
                variables.append(var)
        else:
            raise ValueError(f"{recorded}: record {code:#x} {s[:80]!r}")
    return Unit(src, recorded, adr, ty, order, funcs, variables)
