"""Everything the debug info and the symbol table say, put together over all files: classes by their full names, functions, variables.

load() reads the executable once and keeps the result in build/world.pickle; every other script starts from it."""
import collections
import json
import os
import pickle
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import names
import stabs

ROOT = names.ROOT
with open(os.path.join(ROOT, "config", "game.json"), encoding="utf-8") as _f:
    EXE = os.path.join(ROOT, "orig", json.load(_f)["exe"])
CACHE = os.path.join(ROOT, "build", "world.pickle")

# One function of the source. symbols: [(address, size, mangled name)], several for a constructor or destructor. kind: function, method, inline (in a header of the game),
# library (in a header of the engine or the C++ library), generated (written by the compiler)
Function = collections.namedtuple("Function", "name file kind symbols record unit line end")
Class = collections.namedtuple("Class", "name record unit number")


def spelled(ty, node, name="", tags=None, unit=0):
    """A type as C++, with full names. tags: {(unit, tag): full name}"""
    put = lambda base: (base + " " + name).rstrip() if not name.startswith("[") else base + name
    again = lambda n, nm: spelled(ty, n, nm, tags, unit)
    k = node[0]
    if k == "ref":
        full = tags.get((unit, node[1])) if tags else None
        if full:
            return put(names.short(full))
        if node[1] in ty.name:
            kind, n = ty.name[node[1]]
            if n in ("__builtin_va_list", "__gnuc_va_list", "va_list"):
                return "void *" + name
            if n in stabs.PRIM:
                return put(stabs.SHORT.get(n, n))
            if n in KEPT:
                return put(n)
            if kind == "tag":
                return put(names.short(n))
        return again(ty.t.get(node[1], ("void",)), name)
    if k == "void":
        return put("void")
    if k in ("const", "volatile"):
        inner = node[1]
        while inner[0] == "ref" and inner[1] not in ty.name and inner[1] in ty.t:
            inner = ty.t[inner[1]]
        return again(node[1], (k + " " + name).rstrip()) if inner[0] == "ptr" else k + " " + again(node[1], name)
    if k == "xref":
        return put(names.short(tags.get((unit, node[2]), node[2]) if tags else node[2]))
    if k in ("ptr", "reference"):
        star = "*" if k == "ptr" else "&"
        inner = node[1]
        while inner[0] == "ref" and (tags or {}).get((unit, inner[1])) is None and inner[1] in ty.t and (inner[1] not in ty.name or (
                ty.name[inner[1]][0] == "typedef" and ty.name[inner[1]][1] not in stabs.PRIM and ty.name[inner[1]][1] not in KEPT)):
            inner = ty.t[inner[1]]
        return again(node[1], f"({star}{name})" if inner[0] in ("func", "array", "method") else star + name)
    if k == "func":
        return again(node[1], f"{name}()")
    if k == "method":
        return again(node[2], f"{name}()")
    if k == "member":
        return again(node[2], f"{again(node[1], '')}::{name}")
    if k == "array":
        return again(node[2], f"{name}[{node[1]}]")
    if k == "enum":
        return put("enum { " + ", ".join(f"{n} = {v}" for n, v in node[1]) + " }")
    if k == "record":
        inside = " ".join(spelled(ty, f.type, f.name, tags, unit) + bitfield(ty, f) + ";" for f in node[1].fields if f.offset is not None)
        return put(f"{node[1].kind} {{ {inside} }}")
    if k == "range":
        return put("int")
    raise ValueError(f"can't spell {node!r}")


KEPT = {"sceVu0FVECTOR", "sceVu0IVECTOR", "sceVu0FMATRIX"}     # typedefs with an alignment: the type behind them isn't the same


def bitfield(ty, f):
    full = ty.bits(f.type)
    return f" : {f.bits}" if full and f.bits < full and ty.strip(f.type)[0] not in ("array", "record", "ptr") else ""


class World:
    def __init__(self):
        elf = stabs.Elf(EXE)
        self.symbols = elf.symbols()
        self.units = list(stabs.units(elf))
        mangled = {s[2] for s in self.symbols}
        for u in self.units:
            mangled |= {f.name for f in u.funcs}
            for n in u.types.t.values():
                if n[0] == "record":
                    mangled |= {m.mangled for m in n[1].methods} | {f.bits for f in n[1].fields if f.offset is None}
        self.text = names.readable(mangled)
        self.at = collections.defaultdict(list)               # address -> names
        self.address = {}
        for a, size, n, func, glob in self.symbols:
            self.at[a].append(n)
            self.address.setdefault(n, a)
        self.size = {n: size for _a, size, n, _f, _g in self.symbols}
        self.tags = {}                                       # (unit, type number or tag) -> full name
        self.classes = {}                                    # full name -> Class
        self.enums = {}                                      # full name -> values
        self.unscoped = []                                   # enums that no mangled name has
        self.name_classes()
        self.name_enums()
        ends = collections.defaultdict(list)                 # a variable in a namespace is recorded without it
        for _a, _z, n, func, _g in self.symbols:
            if not func and n.startswith("_ZN"):
                ends[names.parts(self.text[n])[1]].append(n)
        for u in self.units:
            for k, v in enumerate(u.variables):
                if v.where == "global" and v.name not in self.address and len(ends[v.name]) == 1:
                    u.variables[k] = v._replace(name=ends[v.name][0])
                elif v.where == "file":                      # a static in a namespace: its symbol says so
                    n = next((n for n in self.at.get(v.place, ()) if n.startswith("_ZN") and names.parts(self.text[n])[1] == v.name), None)
                    if n:
                        u.variables[k] = v._replace(name=n)
        self.functions = []
        self.list_functions()

    def name_classes(self):
        simple, holes = collections.defaultdict(set), {}
        for i, u in enumerate(self.units):
            for k, n in u.types.t.items():
                if n[0] != "record":
                    continue
                full = next((names.parts(self.text[m.mangled])[0] for m in n[1].methods if m.mangled in self.text), None)
                tag = u.types.name.get(k, ("", ""))[1]
                if full is None and tag and "complex" not in tag:
                    full = tag
                if not full:
                    continue
                self.tags[i, k] = full
                if tag:
                    simple[tag].add(full)
                    self.tags.setdefault((i, tag), full)
                if full not in self.classes or holes.get(full):
                    left = self.unknown(u.types, n[1])       # numbers that this file never explains; another file may
                    if full not in self.classes or left < holes[full]:
                        self.classes[full] = Class(full, n[1], i, k)
                        holes[full] = left
        for text in self.text.values():                      # classes without a record, from their methods
            scope = names.parts(text)[0]
            if scope and "<" not in scope and "(" not in scope and scope not in self.classes and names.split_top(scope, "::")[-1][:1].isalpha():
                simple[names.split_top(scope, "::")[-1]].add(scope)
        with open(os.path.join(ROOT, "config", "fixes.json"), encoding="utf-8") as f:
            for n, base in json.load(f)["bases"].items():    # the number of a base class that no file explains
                self.tags[self.classes[n].unit, self.classes[n].record.bases[0].type[1]] = base
        self.simple = simple
        self.holes = {k: v for k, v in holes.items() if v}
        for i, u in enumerate(self.units):                   # what a mangled name says about the types of its parameters
            for f in u.funcs:
                self.unify_call(i, u, self.text.get(f.name), [p.type for p in f.params if p.name != "this"])
            for n in u.types.t.values():
                if n[0] == "record":
                    for m in n[1].methods:
                        node = m.type
                        while node[0] == "ref":
                            node = u.types.t[node[1]]
                        if node[0] == "method" and node[3]:
                            args = node[3][1:-1] if self.void(u, node[3][-1]) else node[3][1:]
                            self.unify_call(i, u, self.text.get(m.mangled), args)
        for i, u in enumerate(self.units):                   # a tag that only one class has
            for n in list(u.types.t.values()):
                self.settle(i, n)

    @staticmethod
    def unknown(ty, record):
        def missing(node):
            if node[0] == "ref":
                return node[1] not in ty.t and node[1] not in ty.name
            return any(missing(x) for x in node[1:] if isinstance(x, tuple) and x and isinstance(x[0], str)) if node[0] not in ("record", "enum", "xref") else False
        return sum(missing(b.type) for b in record.bases) + sum(missing(f.type) for f in record.fields)

    def void(self, u, node):
        return node[0] == "ref" and u.types.name.get(node[1], ("", ""))[1] == "void" or node[0] == "ref" and u.types.t.get(node[1]) == ("void",)

    def settle(self, i, node):
        if node[0] == "xref":
            if (i, node[2]) not in self.tags and len(self.simple.get(node[2], ())) == 1:
                self.tags[i, node[2]] = next(iter(self.simple[node[2]]))
        elif node[0] == "record":
            for f in node[1].fields:
                self.settle(i, f.type)
        else:
            for x in node[1:]:
                if isinstance(x, tuple) and x and isinstance(x[0], str):
                    self.settle(i, x)
                elif isinstance(x, list):
                    for y in x:
                        if isinstance(y, tuple) and y and isinstance(y[0], str) and node[0] != "enum":
                            self.settle(i, y)

    def unify_call(self, i, u, text, nodes):
        if not text:
            return
        params = names.parts(text)[2]
        if params and len(params) == len(nodes):
            for p, n in zip(params, nodes):
                self.unify(i, u, n, p)

    def unify(self, i, u, node, text):
        ty = u.types
        for _ in range(12):
            text = text.strip()
            if node[0] == "ref":
                n = node[1]
                inner = ty.t.get(n)
                if inner and inner[0] in ("enum", "record"):
                    text = re.sub(r"^const | const$", "", text)
                    if re.fullmatch(r"[\w:<>, *&$()]+", text) and text[-1] not in "*&" and (i, n) not in self.tags:
                        self.tags[i, n] = text
                    return
                if not inner or ty.name.get(n, ("", ""))[1] in stabs.PRIM:
                    return
                node = inner
            elif node[0] == "xref":
                text = re.sub(r"^const | const$", "", text)
                if text[-1] not in "*&)" and names.split_top(text, "::")[-1].replace(" ", "") == node[2].replace(" ", "") or "<" in node[2] and text[-1] not in "*&)":
                    self.tags.setdefault((i, node[2]), text)
                return
            elif node[0] in ("ptr", "reference"):
                if text.endswith(" const"):
                    text = text[:-6]
                if not text.endswith("*" if node[0] == "ptr" else "&"):
                    return
                node, text = node[1], text[:-1]
            elif node[0] in ("const", "volatile"):
                node = node[1]
                if text.endswith(" " + "const"):
                    text = text[:-6]
            else:
                return

    def name_enums(self):
        full = {}
        for i, u in enumerate(self.units):
            for k, n in u.types.t.items():
                if n[0] == "enum":
                    tag = u.types.name.get(k, ("", ""))[1]
                    if (i, k) in self.tags:
                        full.setdefault((tag, tuple(n[1])), self.tags[i, k])
        used = collections.defaultdict(set)                  # an enum without a scope in a mangled name -> the classes with a member of it
        for c in self.classes.values():
            u = self.units[c.unit]
            for f in c.record.fields:
                n = f.type
                while n[0] in ("ref", "array", "const") and not (n[0] == "ref" and u.types.t.get(n[1], ("",))[0] == "enum"):
                    n = u.types.t.get(n[1], ("void",)) if n[0] == "ref" else n[2] if n[0] == "array" else n[1]
                if n[0] == "ref":
                    used[u.types.name.get(n[1], ("", ""))[1], tuple(u.types.t[n[1]][1])].add(c.name)
        for i, u in enumerate(self.units):
            for k, n in u.types.t.items():
                if n[0] != "enum":
                    continue
                tag = u.types.name.get(k, ("", ""))[1]
                key = tag, tuple(n[1])
                if key not in full:
                    taken = {v for v in full.values()}
                    owner = sorted(used.get(key, ()))
                    name = tag
                    if tag and (len(owner) == 1 or tag in taken or sum(t == tag for t, _v in full)):
                        name = f"{owner[0]}::{tag}" if owner else tag
                    if name in taken and tag:
                        name = tag + "_" + str(len(taken))
                    full[key] = name
                    if tag and tag != "(none)":
                        self.unscoped.append(name)
                if full[key]:
                    self.tags[i, k] = full[key]
                    self.enums[full[key]] = n[1]

    def list_functions(self):
        """Constructors and destructors have several symbols, but one record of lines: they are one function of the source"""
        seen = {}
        size = {}
        addresses = collections.defaultdict(list)
        for a, z, n, func, _g in self.symbols:
            if func and z:
                addresses[n].append((a, z))
        for i, u in enumerate(self.units):
            for f in u.funcs:
                head = f.header
                where = stabs.game_source(head) if head else u.file
                start = u.start + f.start
                if f.once:
                    if not addresses[f.name]:
                        continue
                    a, z = addresses[f.name][0]
                else:
                    a, z = start, f.size
                text = self.text.get(f.name, f.name)
                scope, last, _p, _c = names.parts(text)
                std = scope.startswith(("std", "__gnu_cxx")) or f.name.startswith(("_ZSt", "_ZNSt", "_ZNKSt", "_ZN9__gnu"))
                line = f.lines[0][1] if f.lines else 0
                # A template of a .cpp file is written once per type, like the compiler's own functions. The game
                # wrote it if its records cover several lines of that file.
                template = f.once and not head and not std and scope.endswith(">") and len({l for _o, l, _f in f.lines}) > 1
                if f.name.startswith(("_GLOBAL__", "_Z41__static_init", "__tcf_")) or f.once and not head and not std and not template:
                    kind = "generated"
                elif head and not where or std:
                    kind = "library"
                elif head:
                    kind = "inline"
                elif scope and scope in self.classes:
                    kind = "method"
                else:
                    kind = "function"
                key = (where or head, line, scope, last.lstrip("~") if kind != "generated" else f.name, last[:1] == "~", None if re.search(r"[CD][0-3]E", f.name) else f.name,
                       re.sub(r"[CD][0-3]E", "", f.name), None if f.once or kind == "generated" else i)
                if key in seen:
                    row = seen[key]
                    if (a, z, f.name) not in row.symbols:
                        row.symbols.append((a, z, f.name))
                    continue
                end = max((l for _o, l, _f in f.lines), default=line)
                seen[key] = Function(f.name, where or head, kind, [(a, z, f.name)], f, i, line, end)
                self.functions.append(seen[key])
        order = ("C1E", "D1E")
        for k, f in enumerate(self.functions):               # the name of the complete object's constructor or destructor stands for all of them
            best = next((s for o in order for s in f.symbols if o in s[2]), f.symbols[0])
            self.functions[k] = f._replace(name=best[2])

    def spell(self, i, node, name=""):
        return spelled(self.units[i].types, node, name, self.tags, i)


def load():
    if os.path.exists(CACHE) and os.path.getmtime(CACHE) > max(os.path.getmtime(os.path.join(ROOT, "tools", x)) for x in ("world.py", "stabs.py", "names.py")):
        with open(CACHE, "rb") as f:
            return pickle.load(f)
    sys.setrecursionlimit(10000)
    w = World()
    with open(CACHE + ".new", "wb") as f:                    # another run may be reading the old one
        pickle.dump(w, f)
    os.replace(CACHE + ".new", CACHE)
    return w


if __name__ == "__main__":
    import world                                             # so that the kept file names its classes world.World
    w = world.load()
    c, b = collections.Counter(), collections.Counter()
    for f in w.functions:
        c[f.kind] += 1
        b[f.kind] += sum(z for _a, z, _n in f.symbols)
    for k in c:
        print(f"{k:10} {c[k]:5} functions {b[k]:8} bytes")
    print(len(w.classes), "classes", len(w.enums), "enums, without a scope:", w.unscoped)
