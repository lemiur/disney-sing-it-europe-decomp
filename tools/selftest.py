"""selftest.py [N]: plant mistakes in machine drafts that match, one at a time, and see whether the comparison notices each (N drafts for each kind, default 40)

The drafts are those of `python tools/drafts.py`, which has to run first. --objects needs none: the engine (instructions, data, virtual tables, static copies), cleanup callbacks, linkage, computed initialisers, line
records, scopes and what emitted.py allows.

Exit code 1 if a mistake isn't noticed, except the one of UNSEEN.

Kinds: a number, a float, a text, another method of the same class, another variable or member, a condition turned round, an ASSERT line. A change that doesn't compile doesn't count."""
import collections
import csv
import os
import random
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blocks
import build
import code as program
import draft
import drafts
import names
import show


def swap(text, pattern, rnd):
    found = sorted(set(re.findall(pattern, text)))
    if len(found) < 2:
        return None
    a, b = rnd.sample(found, 2)
    k = text.rindex(a)
    return text[:k] + b + text[k + len(a):]


# The one mistake that no comparison of instructions can notice: (kind, function, the changed line). The draft declares the local constant
# ONE_SIXTHIETH_SAMPLES, which nothing uses, and the mistake gives it another name.
UNSEEN = ("global", "_ZN5Audio12PlaybackBink6UpdateEv", "    const unsigned int g_vol = 800;\n")

KINDS = {
    "number": lambda t, r: re.sub(r"(?<![\w.\"])([1-9]\d*)(?=[;,)\]])(?![^\n]*\")", lambda m: str(int(m[1]) + 1), t, count=1),
    "float": lambda t, r: re.sub(r"(?<![\w.])(\d+\.\d+)f", lambda m: f"{float(m[1]) * 2 + 0.5}f", t, count=1),
    "text": lambda t, r: re.sub(r"\"([^\"\\]{3,})\"", lambda m: '"' + m[1][:-1] + "~\"", t, count=1),
    "method": lambda t, r: swap(t, r"(?:->|\.)([A-Z]\w+)\(\)", r),
    "member": lambda t, r: swap(t, r"\b(m_\w+)\b(?!\()", r),
    "global": lambda t, r: swap(t, r"\b(g_\w+|[A-Z_]{5,})\b", r),
    "condition": lambda t, r: t.replace(" == ", " != ", 1) if " == " in t else t.replace(" < ", " <= ", 1),
    "line": lambda t, r: re.sub(r"ASSERT\((\d+)", lambda m: f"ASSERT({int(m[1]) + 1}", t, count=1),
}


def object_tests():
    """Plant mistakes in memory, keeping the compiler's cached objects intact."""
    import compare
    import struct

    orig = compare.load()
    header = "audio/Singleton.h"
    scores = "frontend/screens/menus/personal/HighScores.cpp"
    helper = "frontend/screens/ScreenWorldHelper.cpp"
    paths = build.build([header, scores, helper, "utils/FontUtils.cpp"])

    def clean(unit):
        path, log = paths[unit]
        if not path:
            raise RuntimeError(log)
        obj = program.Object(path)
        if any(compare.check(orig, unit, obj).values()):
            raise RuntimeError(f"{unit} must match before planting mistakes")
        return obj

    def flip(obj, symbol, offset, bits):
        _, start, _, _, section = obj.where[symbol]
        pos = obj.sections[section][4] + start + offset
        word, = struct.unpack_from("<I", obj.data, pos)
        obj.data = obj.data[:pos] + struct.pack("<I", word ^ bits) + obj.data[pos + 4:]

    def detected(label, found):
        if not found:
            raise AssertionError(f"missed {label}")
        print("noticed", label)

    for callback in ("__tcf_0", "__tcf_1"):
        obj = clean(header)
        flip(obj, callback, 0, 4)
        got = compare.check(orig, header, obj)
        detected(callback, any(d for n, d in got.items() if "Instance" in n))

    for offset in (52, 56):                                 # RED_MASK and ALPHA_MASK loads
        obj = clean(scores)
        flip(obj, program.INITIALISER, offset, 4)
        detected(f"wrong mask at +{offset}", compare.check(orig, scores, obj)[program.INITIALISER])

    for static, unit in ((True, helper), (False, "utils/FontUtils.cpp")):
        obj = clean(unit)
        name = next(r["name"] for r in orig.rows if r["file"] == unit and r["kind"] == "function"
                    and bool(r["static"]) == static and r["name"] in obj.where)
        obj.local.symmetric_difference_update({name})
        detected("linkage of " + name, compare.check(orig, unit, obj)[name])

    theirs = blocks.originals(orig)                         # two locals in the other order, and a scope that isn't there
    ours = blocks.records(paths[scores][0])
    found = lambda tree: list(blocks.differences(orig, theirs, scores, {name: tree}))
    name, tree = next((n, t) for n, t in sorted(ours.items()) if n in theirs and t in theirs[n] and any(len(b[3]) > 1 for b in t)
                      and any(r["file"] == scores and n in r["symbols"].split() for r in orig.rows))
    k = next(k for k, b in enumerate(tree) if len(b[3]) > 1)
    depth, start, end, locals_ = tree[k]
    if found(tree):
        raise AssertionError("the scopes must match before planting mistakes")
    detected("order of locals in " + name, found(tree[:k] + [(depth, start, end, locals_[::-1])] + tree[k + 1:]))
    detected("scope missing in " + name, found(tree[:k] + tree[k + 1:]))

    first, second = [n for n in clean(header).where if "Instance" in n and n in orig.lines][:2]
    for symbol in (first, second):
        lines = orig.lines[symbol]
        detected("line of " + symbol, compare.missing_lines(lines, lines[1:]) == [lines[0][:2]])
    engine_tests(orig, detected)
    emitted_tests(orig, detected)
    return 0


def engine_tests(orig, detected):
    """The engine's comparison: instructions, a table's values, a virtual table, the constants of a sound file and a surplus copy of a static function."""
    import compare
    import contextlib
    import io
    import struct

    built = build.build()
    objects = {u: program.Object(p) for u, (p, log) in built.items() if p}
    known = {s for r in orig.rows + orig.engine for s in r["symbols"].split()}

    def data(unit):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            compare.engine_data(orig, unit, objects[unit], known)
        return out.getvalue()

    def change(unit, symbol, offset):
        obj = program.Object(built[unit][0])
        _, value, _, _, section = obj.where[symbol]
        pos = obj.sections[section][4] + value + offset
        obj.data = obj.data[:pos] + bytes([obj.data[pos] ^ 4]) + obj.data[pos + 1:]
        objects[unit] = obj

    def right():
        return sum(1 for _r, found in compare.engine(orig, objects) if found and not found[0][1])

    for unit, symbol, offset, label in (
            ("engine/CRC32.cpp", "_ZN5zoeMC10g_CRCTableE", 400, "a changed value of the CRC table"),
            ("engine/ZoeSoundState.cpp", "_ZN8ZoeSound10kStringMaxE", 0, "a changed constant of a sound file"),
            ("engine/fmod/ZoeSoundSystemMaster.cpp", "_ZN8ZoeSound21kSoundSystemBufferNumE", 0, "a changed constant of a header of a sound file")):
        clean = objects[unit]
        if data(unit):
            raise AssertionError(unit + " must be clean before planting a mistake")
        change(unit, symbol, offset)
        detected(label, data(unit))
        objects[unit] = clean

    unit, table = next((u, s[0]) for u, o in sorted(objects.items()) if u.startswith("engine/") for s in o.symbols
                       if s[0].startswith("_ZTVN8ZoeSound") and s[3] == 1 and s[4])
    clean = objects[unit]
    obj = program.Object(built[unit][0])
    _, value, size, _, section = obj.where[table]
    slots = [o for o in sorted(obj.relocs[section]) if value <= o < value + size]
    obj.relocs[section][slots[-1]] = obj.relocs[section][slots[-2]]
    objects[unit] = obj
    detected("two slots alike in " + table, data(unit))
    objects[unit] = clean

    before = right()
    unit, name = "engine/MemCard_ps2.cpp", "_ZN5zoeMC6UpdateEf"
    clean = objects[unit]
    change(unit, name, 0)
    detected("a changed instruction of " + name, right() == before - 1)
    objects[unit] = clean

    row = next(r for r in orig.engine if r["static"] and r["file"] and not r["name"].startswith("__tcf_"))
    if compare.surplus(orig, objects):
        raise AssertionError("no surplus copy may be there before planting a mistake")
    orig.engine.remove(row)
    detected("a static function in a file that had none: " + row["file"], compare.surplus(orig, objects))
    orig.engine.append(row)


def emitted_tests(orig, detected):
    """What emitted.py allows beyond compare.py: a symbol with the size of a shorter copy, and a call to a static function by its section."""
    import emitted                                        # noqa: F401  it lets a static call be named by its section
    import struct

    unit = "anim/Actor.cpp"
    path, log = build.build([unit])[unit]
    if not path:
        raise RuntimeError(log)
    name = "_ZSt20_Rb_tree_rotate_leftPSt18_Rb_tree_node_baseRS0_"
    address = orig.address[name]
    obj = program.Object(path)
    _, start, length, _, section = obj.where[name]
    full = program.extent(orig, address, orig.size[address], length)
    if full <= orig.size[address] or program.compare(orig, obj, name, address, full):
        raise AssertionError("the whole of " + name + " must match before planting a mistake")
    pos = obj.sections[section][4] + start + orig.size[address]    # the first instruction behind the symbol's size
    obj.data = obj.data[:pos] + bytes([obj.data[pos] ^ 4]) + obj.data[pos + 1:]
    detected("a mistake behind the size of " + name, program.compare(orig, obj, name, address, full))
    obj = program.Object(path)
    detected("a length that the code behind it doesn't allow", program.extent(orig, address, orig.size[address], length + 400) == orig.size[address])

    name = "_ZNSt15_STL_mutex_lock15_M_acquire_lockEv"          # it calls the static __gthread_mutex_lock
    address = orig.address[name]
    _, start, length, _, section = obj.where[name]
    if program.compare(orig, obj, name, address, length):
        raise AssertionError(name + " must match before planting a mistake")
    call = next(offset for offset, (kind, _symbol) in obj.relocs[section].items() if kind == program.R_26)
    pos = obj.sections[section][4] + call
    word, = struct.unpack_from("<I", obj.data, pos)
    for label, target in (("another static function", "_Z22__gthread_mutex_unlockPi"), ("the middle of the static function", "_Z20__gthread_mutex_lockPi")):
        offset = obj.where[target][1] + (8 if "middle" in label else 0)
        obj.data = obj.data[:pos] + struct.pack("<I", word & 0xFC000000 | offset >> 2) + obj.data[pos + 4:]
        detected("a call to " + label, program.compare(orig, obj, name, address, length))


def main():
    if sys.argv[1:] == ["--objects"]:
        return object_tests()
    count, rnd = int(sys.argv[1]) if len(sys.argv) > 1 else 40, random.Random(7)
    if not os.path.exists(os.path.join(names.ROOT, "build", "drafts", "results.csv")):
        print("build/drafts/results.csv is missing: run `python tools/drafts.py` first, or use --objects")
        return 2
    orig, w, env = draft.ready()
    rows = {r["name"]: r for r in orig.rows}
    with open(os.path.join(names.ROOT, "build", "drafts", "results.csv"), encoding="utf-8", newline="") as f:
        good = [r["name"] for r in csv.DictReader(f) if r["state"] == "match"]
    texts, planted = {}, {}
    for kind, change in KINDS.items():
        rnd.shuffle(good)
        n = 0
        for name in good:
            r = rows[name]
            with open(os.path.join(names.ROOT, "build", "drafts", r["header"] or r["file"], name[:150] + ".cpp"), encoding="utf-8") as f:
                text = f.read().split("\n", 1)[1]
            k = text.index("{\n", text.index(")")) if ")" in text and "{\n" in text[text.index(")"):] else 0
            new = change(text[k:], rnd)
            if not new or text[k:] == new:
                continue
            f = show.record(w, name)
            unit = f"{kind}/{n}.cpp"
            texts[unit] = drafts.unit(w, f, "", re.sub(r"^((?:static )?)inline ", r"\1", text[:k] + new, flags=re.M).split("\n")).encode()
            planted[unit] = kind, name, f
            n += 1
            if n == count:
                break
    got = build.compile_all(texts)
    seen, missed = collections.Counter(), []
    with tempfile.TemporaryDirectory() as tmp:
        for unit, (kind, name, f) in planted.items():
            data, _log = got[unit]
            if not data:
                continue
            with open(os.path.join(tmp, "x.o"), "wb") as g:
                g.write(data)
            obj = program.Object(os.path.join(tmp, "x.o"))
            verdict = drafts.judge(orig, f, obj) or program.variables(orig, obj)
            seen[kind] += 1
            if not verdict:
                missed.append((kind, name, unit))
    print(", ".join(f"{k}: {n}" for k, n in seen.items()), "mistakes compiled;", len(missed), "not noticed")
    for kind, name, unit in missed:
        before = [x for x in texts[unit].decode().split("\n")]
        print(f"  {kind} {name}")
        if "-v" in sys.argv:
            with open(os.path.join(names.ROOT, "build", "drafts", rows[name]["header"] or rows[name]["file"], name[:150] + ".cpp"), encoding="utf-8") as g:
                kept = set(g.read().split("\n"))
            print("\n".join(x for x in before if x not in kept and not x.startswith(("#", "static "))))
    return 1 if any((kind, name) != UNSEEN[:2] or UNSEEN[2] not in texts[unit].decode() for kind, name, unit in missed) else 0


if __name__ == "__main__":
    sys.exit(main())
