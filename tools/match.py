"""match [-s FOLDER] FILE|NAME...: compile what is in src/ (or FOLDER) and compare it with the original

FILE   (also engine/FILE) one line for each function of the original's file: MATCH, DIFFERS or MISSING; then wrong values of variables and messages of the compiler
NAME   mangled or readable: the instructions side by side, the original on the left. `|` marks a line that differs, `<` one that only the original has, `>` one that
       only ours has. An address that means something else differs, too
--draft NAME   the same for the machine draft in build/drafts
Exit code 1 when something differs."""
import difflib
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


def folder(args):
    if args[:1] == ["-s"]:
        os.environ["HH_SRC"] = args[1]
        return args[2:]
    return args


ARGS = folder(sys.argv[1:])
import build
import code as program
import compare
import names
import show
import world


def side(orig, w, obj, row, symbol, limit=400):
    """the two listings of a function next to each other"""
    f = show.record(w, row["name"])
    if f is None or row["kind"] == "engine":              # no records: the address and size of the list
        f, a = None, int(row["address"], 16)
        size = program.extent(orig, a, int(row["size"]), obj.where[symbol][2])
    else:
        a, size = next((x, z) for x, z, n in f.symbols if n == symbol)
    words = orig.words(a, size)
    refs = program.references(orig, a, words)
    lines = {o // 4: line for o, line, _file in f.record.lines} if f else {}

    def spell(x, k, start, note):
        t = show.instruction(x, start + 4 * k)
        m = re.search(r"(-?0x[0-9a-f]+|-?\d+)$", t)
        op = x >> 26
        if op in (1, 4, 5, 6, 7, 20, 21, 22, 23) or op == 17 and x >> 21 & 31 == 8:
            return t[:m.start()] + f"{program.signed(x & 0xFFFF):+d}"
        if op == 3:
            return "jal " + (note or "")
        if note is not None:
            t = re.sub(r"-?(0x)?[0-9a-f]+(?=\(\$)|(-?0x[0-9a-f]+|-?\d+)$", "", t)
            return t + " " + note
        return t
    left = [spell(x, k, a, show.meaning(orig, w, *refs[k], x) if k in refs else None) for k, x in enumerate(words)]
    s = obj.where[symbol]
    section, start, length = s[4], s[1], s[2]
    ours = [int.from_bytes(obj.bytes(section, start + 4 * k, 4), "little") for k in range(length // 4)]
    rel, right, high = obj.relocs.get(section, {}), [], {}
    for k, x in enumerate(ours):
        r = rel.get(start + 4 * k)
        note = None
        if r:
            kind, sym = r
            add = program.signed(x & 0xFFFF)
            if kind == program.R_HI:
                high[x >> 16 & 31] = (x & 0xFFFF) << 16
                add = 0
                low = next((ours[q] for q in range(k + 1, min(k + 6, len(ours))) if rel.get(start + 4 * q, (0,))[0] == program.R_LO), 0)
                add = ((x & 0xFFFF) << 16) + program.signed(low & 0xFFFF)
            elif kind == program.R_LO:
                add += high.get(x >> 21 & 31, 0)
            elif kind == program.R_26:
                add = 0
            elif sym[3] == 3:
                add += program.gp_of(obj)
            if sym[3] == 3 and kind != program.R_26:
                off = sym[1] + add
                own = obj.owner(sym[4], off)
                sec = obj.sections[sym[4]]
                if own:
                    note = own[0] + (f"+{own[1]}" if own[1] else "")
                elif x >> 26 == 49:
                    note = repr(__import__("struct").unpack("<f", obj.bytes(sym[4], off, 4))[0])
                else:
                    raw = obj.data[sec[4] + off:sec[4] + sec[5]].split(b"\0")[0] if sec[1] != 8 else b""
                    note = '"' + raw.decode("latin-1").replace("\n", "\\n") + '"' if all(c >= 32 or c in (9, 10, 13) for c in raw) else "0x" + obj.bytes(sym[4], off, 4).hex()
            else:
                text = w.text.get(sym[0], sym[0])
                note = names.plain(text) if kind == program.R_26 else text + (f"+{add}" if add else "")
        right.append(spell(x, k, 0, note))
    out = [f"{row['prototype']}   {len(left)} instructions, ours {len(right)}"]
    marks = {}
    for k, why in program.compare(orig, obj, symbol, a, size) or ():
        if k >= 0 and why:
            marks[k] = why
    rows, near = [], set()
    n = [0]
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, left, right, autojunk=False).get_opcodes():
        for d in range(max(i2 - i1, j2 - j1)):
            l = left[i1 + d] if i1 + d < i2 else None
            r = right[j1 + d] if j1 + d < j2 else None
            k = i1 + d if l is not None else None
            mark = " " if l == r and (k not in marks or len(left) != len(right)) else "|" if l is not None and r is not None else "<" if l is not None else ">"
            if mark != " ":
                near |= set(range(len(rows) - 3, len(rows) + 4))
            line = f"line {lines[k]}" if k in lines else ""
            rows.append(f"{line:10}{f'+0x{4 * k:X}' if k is not None else '':7} {(l or '')[:58]:58} {mark} {(r or '')[:70] if mark != ' ' else ''}".rstrip())
    last = -1
    for k, r in enumerate(rows):
        if k in near:
            if last >= 0 and k != last + 1:
                out.append("          ...")
            out.append(r)
            last = k
    return "\n".join(out[:limit] + ([f"... {len(out) - limit} more lines"] if len(out) > limit else []))


def engine(orig, w, text):
    """an engine unit or an engine function: compare every row that belongs to it with all objects"""
    unit = text if text.startswith("engine/") else ""
    rows = [r for r in orig.engine if unit and r["file"] == unit or not unit and text in (r["name"], names.plain(w.text.get(r["name"], r["name"])))]
    if not rows and not unit:
        return None
    objects = {u: program.Object(p) for u, (p, _log) in build.build().items() if p}
    bad = 0
    if unit:
        if unit not in objects:
            print(f"{unit} is not there or does not compile")
            return 1
        print(unit)
        known = {s for r in orig.rows + orig.engine for s in r["symbols"].split()}
        bad += compare.engine_data(orig, unit, objects[unit], known)
    kept, orig.engine = orig.engine, rows
    found = compare.engine(orig, objects)
    orig.engine = kept
    shown = False
    for r, got in found:
        state = "MISSING" if not got else "DIFFERS" if got[0][1] else "MATCH"
        bad += state != "MATCH"
        print(f"  {state:7} {r['name']} at {r['address']}" + (f" ({got[0][0]})" if got else ""))
        if state == "DIFFERS" and not unit and not shown:
            shown = True
            print(side(orig, w, objects[got[0][0]], r, r["name"] if r["name"] in objects[got[0][0]].where else got[0][0]))
    return 1 if bad else 0


def main():
    args, draft = [a for a in ARGS if a != "--draft"], "--draft" in ARGS
    orig, w = compare.load(), world.load()
    bad = 0
    files = {r["file"] for r in orig.rows if r["kind"] != "inline"} | {r["header"] for r in orig.rows if r["header"]}
    for a in args:
        got = None if draft else engine(orig, w, a)
        if got is not None:
            bad += got
            continue
        if a in files and not draft:
            if not os.path.exists(os.path.join(build.SRC, a)):
                print(f"{a} is not in {build.SRC}")
                bad += 1
                continue
            path, log = build.build([a])[a]
            print(a + ("" if path else "  does not compile"))
            for line in [x for x in log.split("\n") if x][:40]:
                print("  " + re.sub(r"^src/main/", "", line))
            if not path:
                bad += 1
                continue
            obj = program.Object(path)
            got = compare.check(orig, a, obj)
            for r in orig.rows:
                if r["name"] not in got or r["kind"] == "generated" and got[r["name"]] in (None, []):
                    continue
                d = got[r["name"]]
                plain = names.plain(w.text.get(r["name"], r["name"]))
                if d is None:
                    print(f"  MISSING  {r['name']}  {plain}")
                elif not d:
                    print(f"  MATCH    {r['name']}  {plain}")
                else:
                    s, x = d[0]
                    print(f"  DIFFERS  {r['name']}  {plain}  {len(x)} places" + next((f": {t}" for _i, t in x if t), ""))
                    bad += 1
            for n, why in program.variables(orig, obj):
                print(f"  VALUE    {n}: {why}")
                bad += 1
            known = {s for r in orig.rows for s in r["symbols"].split()}
            for s in obj.symbols if not a.endswith(".h") else ():
                if not s[0].startswith("_GLOBAL__") and s[3] == 2 and s[4] and s[0] not in known and s[0] not in orig.address:
                    print(f"  EXTRA    {names.plain(w.text.get(s[0], s[0]))}: the original has no such function")
                    bad += 1
            continue
        rows = show.find(orig, w, a)
        if len(rows) != 1:
            print(f"{a}: " + ("no function of the game" if not rows else "several functions, take one of these names: " + ", ".join(r["name"] for r in rows)))
            bad += 1
            continue
        r = rows[0]
        if draft:
            import drafts
            with open(os.path.join(names.ROOT, "build", "drafts", r["header"] or r["file"], r["name"][:150] + ".cpp"), encoding="utf-8") as f:
                text = f.read()
            print(text)
            f = show.record(w, r["name"])
            body = re.sub(r"^((?:static )?)inline ", r"\1", text, flags=re.M)
            data, log = build.compile_all({"x.cpp": drafts.unit(w, f, "", body.split("\n")).encode()})["x.cpp"]
            print(log, end="")
            if not data:
                bad += 1
                continue
            path = os.path.join(tempfile.mkdtemp(), "x.o")
            with open(path, "wb") as g:
                g.write(data)
        else:
            unit = r["header"] or r["file"]
            if not os.path.exists(os.path.join(build.SRC, unit)):
                print(f"{unit} is not in {build.SRC}")
                bad += 1
                continue
            path, log = build.build([unit])[unit]
            if not path:
                print(f"{unit} does not compile\n{log}", end="")
                bad += 1
                continue
        obj = program.Object(path)
        there = [s for s in r["symbols"].split() if s in obj.where]
        if not there:
            print(f"MISSING  {r['name']}")
            bad += 1
            continue
        f = show.record(w, r["name"])
        for x, z, s in f.symbols:
            d = program.compare(orig, obj, s, x, z) if s in there else []
            if d:
                print(f"DIFFERS  {s}: {len(d)} places" + "".join(f"\n  +0x{4 * k:X}: {t}" for k, t in d if t and k >= 0))
                print(side(orig, w, obj, r, s))
                bad += 1
                break
        else:
            print(f"MATCH    {r['name']}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    sys.exit(main())
