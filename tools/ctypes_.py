"""Types of expressions for the draft: tuples ("prim", name), ("class", name), ("enum", name), ("ptr", T), ("ref", T), ("array", n, T), ("func", T), ("void",)

Env.node(unit, node)    from a type of the debug records
Env.text(string)        from a type in a mangled name
Env.member(T, offset, size)   the member at an offset: [(".name" or "[2]")...] and its type"""
import re
import struct

import names
import stabs
import world

INT, UINT, BOOL, FLOAT, DOUBLE, CHAR, VOID = [("prim", n) for n in ("int", "unsigned int", "bool", "float", "double", "char", "void")]
ALIAS = {**stabs.SHORT, "short": "short", "long": "long", "unsigned": "unsigned int"}
PRIM_SIZE = {"char": 1, "signed char": 1, "unsigned char": 1, "bool": 1, "short": 2, "unsigned short": 2, "int": 4, "unsigned int": 4, "float": 4, "long": 8,
             "unsigned long": 8, "long long": 8, "unsigned long long": 8, "double": 8, "long double": 8, "wchar_t": 4, "__int128_t": 16, "__uint128_t": 16, "void": 1}


class Env:
    def __init__(self, w):
        self.w = w
        self.by_short = {}
        for n, c in w.classes.items():
            self.by_short.setdefault(names.short(n), c)
        self.enum_names = {names.short(n): v for n, v in w.enums.items()}
        self.keep, self.found = {}, set()
        elf = stabs.Elf(world.EXE)
        self.read, self.at = elf.read, w.at
        self.methods = {}                                    # mangled -> (class, Method)
        for c in w.classes.values():
            for m in c.record.methods:
                self.methods.setdefault(m.mangled, (c, m))
        self.functions = {}
        for f in w.functions:
            for s in f.symbols:
                self.functions.setdefault(s[2], f)
        self.records = {}
        for i, u in enumerate(w.units):
            for f in u.funcs:
                self.records.setdefault(f.name, (i, f))

    def bare(self, members, sizes):
        """classes without a record, with the members that were found from the use: {class: [[type, name, offset]]}"""
        for n, fields in members.items():
            up = next((b for b in members if b != n and self.above(n, b)), None)
            bases = [stabs.Base(("text", up), 0, False, "public")] if up else []
            rec = stabs.Record("struct", sizes[n], bases, [stabs.Field(name, ("text", t), 8 * off, 0, "public") for t, name, off in fields], [], None)
            self.by_short[n] = world.Class(n, rec, 0, 0)
            self.found.add(n)

    def node(self, unit, node, depth=0):
        k = node[0]
        if k == "text":                                      # of a class that config/fixes.json describes
            return self.text(node[1])
        ty = self.w.units[unit].types
        if depth > 40:
            return VOID
        if k == "ref":
            n = ty.name.get(node[1], ("", ""))[1]
            if n in ("__builtin_va_list", "__gnuc_va_list", "va_list"):
                return "ptr", VOID
            if n in stabs.PRIM:
                return "prim", ALIAS.get(n, n)
            if n in ("sceVu0FVECTOR", "sceVu0IVECTOR"):
                return "array", 4, FLOAT if "F" in n else INT
            if n == "sceVu0FMATRIX":
                return "array", 4, ("array", 4, FLOAT)
            full = self.w.tags.get((unit, node[1]))
            inner = ty.t.get(node[1])
            if full and inner is None:
                return "class", names.short(full)
            if full and inner and inner[0] in ("record", "enum", "xref"):
                return ("enum" if inner[0] == "enum" else "class"), names.short(full)
            if inner and inner[0] == "record":
                return "anonymous", unit, node[1]
            return self.node(unit, inner, depth + 1) if inner else VOID
        if k == "xref":
            full = names.short(self.w.tags.get((unit, node[2]), node[2]))
            return ("enum" if full in self.enum_names else "class"), full
        if k == "ptr":
            return "ptr", self.node(unit, node[1], depth + 1)
        if k == "reference":
            return "ref", self.node(unit, node[1], depth + 1)
        if k in ("const", "volatile"):
            return self.node(unit, node[1], depth + 1)
        if k == "array":
            return "array", node[1], self.node(unit, node[2], depth + 1)
        if k == "func":
            return "func", self.node(unit, node[1], depth + 1)
        if k == "method":
            return "func", self.node(unit, node[2], depth + 1)
        if k == "enum":
            return INT
        if k == "record":
            return "record", unit, node
        return VOID if k == "void" else INT

    def text(self, t):
        t = names.short(t).strip()
        if t in self.keep:
            return self.keep[t]
        s = re.sub(r"^const | const$", "", t)
        m = re.match(r"(.*?)\s*\(([*&])\)\s*(\[.*|\(.*)$", s)
        if m and not s.endswith(">"):
            out = (("ptr" if m[2] == "*" else "ref"), ("func", self.text(m[1])) if m[3][0] == "(" else ("array", int(re.match(r"\[(\d+)", m[3])[1]), self.text(m[1])))
        elif s.endswith("*"):
            out = "ptr", self.text(s[:-1])
        elif s.endswith("&"):
            out = "ref", self.text(s[:-1])
        elif s in PRIM_SIZE or s in ALIAS:
            out = "prim", ALIAS.get(s, s)
        elif s in self.enum_names:
            out = "enum", s
        else:
            out = "class", s
        self.keep[t] = out
        return out

    def size(self, t):
        k = t[0]
        if k == "prim":
            return PRIM_SIZE.get(t[1], 4)
        if k == "array":
            return t[1] * self.size(t[2])
        if k == "class":
            c = self.by_short.get(t[1])
            if c:
                return c.record.size
            return 12 if t[1].startswith(("std::vector", "std::map")) and "iterator" not in t[1] else 4
        if k == "anonymous":
            return self.w.units[t[1]].types.t[t[2]][1].size
        if k == "record":
            return t[2][1].size
        return 1 if k == "void" else 4

    def record(self, t):
        """(Record, unit) of a class type"""
        if t[0] == "class" and t[1] in self.by_short:
            c = self.by_short[t[1]]
            return c.record, c.unit
        if t[0] == "anonymous":
            return self.w.units[t[1]].types.t[t[2]][1], t[1]
        if t[0] == "record":
            return t[2][1], t[1]
        return None, None

    def member(self, t, off, size, want=None):
        """The way from an object of type t to the part at `off` with `size` bytes (0: the largest part there): ([(kind, name, scope)], type), or None.
        want: the type that is looked for"""
        if off == 0 and (want == t or want is None and size and self.size(t) == size and t[0] not in ("array", "class", "record", "anonymous")):
            return [], t
        if t[0] == "array":
            n = self.size(t[2])
            if not n or not 0 <= off < max(1, t[1]) * n and t[1]:
                return None
            inner = self.member(t[2], off % n, size, want)
            return ([("[]", off // n)] + inner[0], inner[1]) if inner else None
        rec, unit = self.record(t)
        if rec is None:
            return ([], t) if off == 0 and want is None and not size else None
        best = None
        for f in rec.fields:
            if f.offset is None or f.offset % 8 and f.bits % 8:
                continue
            ft = self.node(unit, f.type)
            n = self.size(ft)
            at = f.offset // 8
            if at <= off < at + max(n, 1):
                inner = self.member(ft, off - at, size, want)
                if inner:
                    return [(".", f.name)] + inner[0], inner[1]
                if at == off and want is None and not size:
                    best = [(".", f.name)], ft
        if best:
            return best
        for b in rec.bases:
            bt = self.node(unit, b.type)
            at = b.offset // 8
            if at <= off < at + self.size(bt):
                inner = self.member(bt, off - at, size, want)
                if inner:
                    return inner
        return ([], t) if off == 0 and want is None and not size else None

    def derived(self, t, base):
        """the offset of a base class in a class, or None"""
        if t == base:
            return 0
        rec, unit = self.record(t)
        for b in rec.bases if rec else ():
            inner = self.derived(self.node(unit, b.type), base)
            if inner is not None:
                return b.offset // 8 + inner
        return None

    def virtual(self, t, slot):
        """the method of a virtual slot: (class name, Method, unit)"""
        while True:
            rec, unit = self.record(t)
            if rec is None or t[1] in self.found:
                table = self.vtable(t)
                a = struct.unpack("<I", self.read(table + 8 + 4 * slot, 4))[0] if table else 0
                n = next((n for n in self.at.get(a, ()) if n.startswith("_ZN") or n.startswith("_ZNK")), None)
                return (t[1], n, None) if n else None
            for m in rec.methods:
                if m.index == slot and (m.name != "__base_dtor"):
                    return t[1], m, unit
            if not rec.bases:
                return None
            t = self.node(unit, rec.bases[0].type)

    def vtable(self, t):
        """the address of the virtual table of a class without a record"""
        if t[0] != "class" or "<" in t[1] or t[1] in self.by_short and t[1] not in self.found:
            return None
        bits = t[1].split("::")
        body = "".join(f"{len(b)}{b}" for b in bits)
        return self.w.address.get("_ZTV" + (body if len(bits) == 1 else f"N{body}E"))

    def above(self, n, base):
        """is `base` a base class of a class without a record?"""
        for _ in range(8):
            bits = n.split("::")
            body = "".join(f"{len(b)}{b}" for b in bits)
            a = self.w.address.get("_ZTI" + (body if len(bits) == 1 else f"N{body}E"))
            if a is None or self.w.size.get(self.w.at[a][0]) != 12:
                return False
            p, = struct.unpack("<I", self.read(a + 8, 4))
            n = next((self.w.text[x][13:] for x in self.w.at.get(p, ()) if x.startswith("_ZTI")), "")
            if n == base:
                return True
        return False

    def in_memory(self, t):
        """is a value of this type returned through a hidden pointer?"""
        if t[0] != "class":
            return False
        if t[1].startswith("std::") and "iterator" not in t[1]:
            return True
        rec, _u = self.record(t)
        if rec is None or t[1] in self.found:
            return False
        return rec.size > 8 or self.nontrivial(t)

    def nontrivial(self, t):
        if t[0] == "array":
            return self.nontrivial(t[2])
        if t[0] != "class":
            return False
        if t[1].startswith("std::"):
            return "iterator" not in t[1] and not t[1].startswith(("std::allocator", "std::less"))
        rec, unit = self.record(t)
        if rec is None:
            return False
        if rec.vptr is not None or any("dtor" in m.name for m in rec.methods):
            return True
        return any(self.nontrivial(self.node(unit, f.type)) for f in rec.fields if f.offset is not None) or any(self.nontrivial(self.node(unit, b.type)) for b in rec.bases)


def spell(t, name=""):
    k = t[0]
    put = lambda b: (b + " " + name).rstrip() if not name.startswith("[") else b + name
    if k in ("prim", "class", "enum"):
        return put(t[1])
    if k == "void":
        return put("void")
    if k in ("ptr", "ref"):
        s = "*" if k == "ptr" else "&"
        return spell(t[1], f"({s}{name})" if t[1][0] in ("array", "func") else s + name)
    if k == "array":
        return spell(t[2], f"{name}[{t[1]}]")
    if k == "func":
        return spell(t[1], f"{name}()")
    return put("int")
