"""drafts.py [-j JOBS] [FILE|NAME...]: machine drafts of all functions, each compiled by itself and compared

  build/drafts/FILE/NAME.cpp   the draft, with its first line saying what is known about it
  build/drafts/results.csv     name, file, size, state (match, differs, compiler, open), detail
Several ways to write the same thing are tried until one matches. unit(row, lines) is the file that a function is compiled in."""
import collections
import csv
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import code as program
import draft
import names
import show

ROOT = names.ROOT
WAYS = [(), ("plain",), ("swap",), ("noswap",), ("while",), ("wrap",), ("mask",), ("body",)]


def prelude(w, file, own=None):
    """the statics of a file, which a function by itself needs: [(namespace, line)]. Two of them come from the C++ library's headers."""
    out, seen = [], set()
    for i, u in enumerate(w.units):
        if u.file != file:
            continue
        for v in u.variables:
            scope, plain = names.parts(names.plain(w.text.get(v.name, v.name)))[:2]
            if v.where == "file" and v.name not in seen and not v.name.startswith(("_ZT", "_ZGV", "_ZZ", "__ti")) and v.name not in ("__ioinit", "interupt_was_enabled") and "<" not in scope \
                    and scope not in w.classes and names.plain(w.text.get(v.name, v.name)) not in draft.common():
                seen.add(v.name)
                orig, _w, env = draft.ready()
                kind = env.node(i, v.type)
                value = draft.first_value(orig, env, kind, v.place) if env.size(kind) < 2000 else None
                t = w.spell(i, v.type, plain)
                t = t.replace("const ", "", 1) if value is None else t
                out.append((scope, f"static {t}{f' = {value}' if value else ''};"))
        for f in w.functions:
            if f.unit == i and f.record.static and f.kind == "function" and f.name != own and not (f.record.params and f.record.params[0].name == "this"):
                scope, last, p, _c = names.parts(w.text.get(f.name, f.name))
                inside = ", ".join(w.spell(i, x.type, x.name) for x in f.record.params)
                out.append((scope, w.spell(i, f.record.ret, f"{last}({inside})") + ";"))
    return out


def within(ns, lines):
    for part in reversed(ns.split("::")) if ns else []:
        lines = [f"namespace {part}", "{"] + lines + ["}"]
    return lines


def unit(w, f, ns, lines):
    file = w.units[f.unit].file if f.kind != "inline" else f.file
    text = ['#include "game.h"' if not file.endswith(".c") else '#include "base.h"', f'#line 1 "../../../src/main/{file}"']
    for scope, line in prelude(w, file, f.name) if f.kind != "inline" else ():
        text += within(scope, [names.inside(scope, line)] if scope else [line])
    lines = [x.replace("inline ", "", 1) if k == 0 else x for k, x in enumerate(lines)]
    return "\n".join(text + within(ns, lines)) + "\n"


def judge(orig, f, obj):
    """'' when all copies match, else what differs"""
    if obj is None:
        return "does not compile"
    bad, seen = [], 0
    for a, z, n in f.symbols:
        d = program.compare(orig, obj, n, a, z)
        if d is None:
            if n == f.name:
                bad.append("the compiler didn't write it")
            continue
        seen += 1
        if d:
            why = next((t for _i, t in d if t), "")
            bad.append(f"{len(d)} places" + (f": {why}" if why else ""))
            break
    return "; ".join(bad) if bad else "" if seen else "nothing to compare"


def main():
    orig, w, env = draft.ready()
    args = sys.argv[1:]
    rows = [r for r in orig.rows if r["kind"] != "generated"]
    if args:
        rows = [r for r in rows if r["file"] in args or r["name"] in args]
    functions = {r["name"]: show.record(w, r["name"]) for r in rows}
    best = {}
    todo = list(functions)
    for turn, way in enumerate(WAYS):
        texts, unit_of = {}, {}
        for n in todo:
            ns, lines, why = draft.draft(functions[n], way)
            if n in best and lines in [b[1] for b in best[n][3]]:
                continue
            u = f"t{turn}/{len(texts)}" + (".c" if functions[n].file.endswith(".c") else ".cpp")
            unit_of[n] = u, ns, lines, why
            texts[u] = unit(w, functions[n], ns, lines).encode("utf-8")
        got = {}
        keys = list(texts)
        for k in range(0, len(keys), 300):
            got.update(build.compile_all({x: texts[x] for x in keys[k:k + 300]}))
        with tempfile.TemporaryDirectory() as tmp:
            for n, (u, ns, lines, why) in unit_of.items():
                data, log = got[u]
                obj = None
                if data:
                    path = os.path.join(tmp, "x.o")
                    with open(path, "wb") as g:
                        g.write(data)
                    obj = program.Object(path)
                verdict = judge(orig, functions[n], obj)
                state = "match" if not verdict and not why else "compiler" if obj is None else "open" if why else "differs"
                detail = verdict if obj is not None else next((x for x in log.split("\n") if re.search(r":\d+: ", x) and "In " not in x), log[:200])
                rank = {"match": 0, "differs": 1, "open": 2, "compiler": 3}[state], int(re.match(r"\d+", detail)[0]) if re.match(r"\d+ places", detail) else 999
                entry = [rank, state, f"{detail}" + (f" [{why}]" if why else ""), (best[n][3] if n in best else []) + [(ns, lines)], ns, lines]
                if n not in best or rank < best[n][0]:
                    best[n] = entry
                else:
                    best[n][3] = entry[3]
        todo = [n for n in todo if best[n][1] != "match"]
        print(f"way {turn} {' '.join(way)}: {len(best) - len(todo)} of {len(best)} match", flush=True)
        if not todo:
            break
    out = []
    for r in rows:
        b = best[r["name"]]
        folder = os.path.join(ROOT, "build", "drafts", r["file"] if r["kind"] != "inline" else r["header"])
        os.makedirs(folder, exist_ok=True)
        with open(os.path.join(folder, r["name"][:150] + ".cpp"), "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join([f"// {b[1]}{': ' + b[2] if b[2] else ''}"] + within(b[4], b[5])) + "\n")
        out.append([r["name"], r["file"], r["size"], b[1], b[2]])
    if not args:
        with open(os.path.join(ROOT, "build", "drafts", "results.csv"), "w", encoding="utf-8", newline="") as f:
            c = csv.writer(f, lineterminator="\n")
            c.writerow(["name", "file", "size", "state", "detail"])
            c.writerows(out)
    c, b = collections.Counter(), collections.Counter()
    for o in out:
        c[o[3]] += 1
        b[o[3]] += int(o[2])
    print(", ".join(f"{k} {c[k]} ({b[k]} bytes)" for k in c))
    if args:
        for o in out:
            if o[3] != "match":
                print(o[0], o[3], o[4][:200])


if __name__ == "__main__":
    main()
