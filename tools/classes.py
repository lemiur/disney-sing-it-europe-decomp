"""classes.py NAME...: the declarations that somebody needs who writes these functions: their classes with the bases, and the classes, structures and enumerations of
their parameters, locals and members in use; out of include/types.h and engine.h"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import names
import world


def blocks():
    """{full name: text} of every declaration at the outer level of the two headers"""
    out = {}
    for header in ("types.h", "engine.h"):
        with open(os.path.join(names.ROOT, "include", header), encoding="utf-8") as f:
            lines = f.read().split("\n")
        ns, k = [], 0
        while k < len(lines):
            m = re.match(r"namespace (\w+)$", lines[k])
            if m:
                ns.append(m[1])
            elif lines[k] == "}" and ns:
                ns.pop()
            m = re.match(r"(?:class|struct|union|enum) (\w+)(?! *;)(?!.*;$)|enum (\w+) \{.*\};$", lines[k])
            if m:
                e = k
                while not lines[e].startswith("}") and not lines[e].endswith("};"):
                    e += 1
                out["::".join(ns + [m[1] or m[2]])] = "\n".join(lines[k:e + 1])
                k = e
            k += 1
    return out


def main():
    w, known = world.load(), blocks()
    by_symbol = {s[2]: f for f in w.functions for s in f.symbols}
    first, second = [], []

    def find(text, scope, to):
        for x in re.findall(r"[A-Za-z_][\w:]*", re.sub(r"//.*", "", text)):
            parts = x.split("::")
            for k in range(len(parts), 0, -1):
                name = "::".join(parts[:k])
                hit = next((n for n in (name, f"{scope}::{name}") if n in known), None)
                if hit:
                    if hit not in first + second:
                        to.append(hit)
                    break
    for n in sys.argv[1:]:
        f = by_symbol.get(n)
        if f is None:
            continue
        scope = names.parts(w.text.get(f.name, f.name))[0]
        ns = scope.split("::")[0]
        find(scope, ns, first)
        for v in f.record.params + [v for v in locals_of(f.record.block)]:
            find(w.spell(f.unit, v.type, ""), ns, first)
    for n in list(first):
        head = known[n].split("\n")[0]
        find(head, "::".join(n.split("::")[:-1]), second)     # the bases
        find("\n".join(x for x in known[n].split("\n") if re.search(r"// 0x", x)), "::".join(n.split("::")[:-1]), second)
    size = 0
    for n in first + second:
        size += len(known[n])
        if n in second and size > 40000:
            print(f"// {n}: see include/")
            continue
        print(f"// {n}\n{known[n]}\n")


def locals_of(b):
    out = list(b.vars)
    for c in b.blocks:
        out += locals_of(c)
    return out


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    main()
