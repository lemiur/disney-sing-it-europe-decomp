"""emitted.py [--write] [-q]: compare the unoptimised code that compare.py and named.py don't count

config/emitted.csv lists the functions with a frame pointer that are in neither config/functions.csv (the game's and the engine's, which
compare.py checks) nor matched in config/named.csv: what the
compiler writes along with other code (templates, copies of constructors, inline functions of headers), and single library functions. Each is compared
with the symbol of the same name (a callback `__tcf_N`: with every such one) in every object of ours that has it, as strictly as compare.py compares (also `static` against the executable).
`match` if one object has it right; else the first difference of the first object, the unit that the list names coming first. The objects of src/ and
named/ are built first.
A function of a library that was built with optimisation has a frame pointer only because of alloca: it is `optimised`, and not counted among the
unoptimised ones. Its prologue says so: at -O0 the first instruction behind `move fp, sp` stores the first argument.
The functions that the compiler wrote into the game's files (`generated` in config/functions.csv) are compared too and have a line of their own:
compare.py leaves out those that the records put under a library header, and doesn't report a missing one.
--write brings object, state and difference in config/emitted.csv up to date. Exit code 1 while functions are open."""
import collections
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import code
import compare
import named

LIST = os.path.join(code.ROOT, "config", "emitted.csv")
FIELDS = ["address", "size", "name", "library", "unit", "state", "object", "difference"]
FRAME = (0x03A0F02D, 0x03A0F021)                                # move fp, sp

LIBRARIES = ("FMOD", "Vorbis", "libstdc++", "newlib", "libgcc", "TinyXML")
plain_same_place = code.same_place


def same_place(orig, obj, sym, addend, address, width, depth=0, function=None):
    """The assembler names a function of its own file that is static by its section: look up which one starts there."""
    why = plain_same_place(orig, obj, sym, addend, address, width, depth, function)
    if why and sym[3] == 3 and obj.names[sym[4]].startswith(".text"):
        want = orig.at.get(address, ())
        if any(value == sym[1] + addend and name in want for value, name, _size in obj.inside[sym[4]]):
            return None
    return why


code.same_place = same_place


def missing_from_list(orig, rows):
    """functions of the executable with a frame pointer that are in no list"""
    known = {int(r["address"], 16) for r in rows}
    known |= {int(r["address"], 16) for r in code.table("named.csv") if r["state"] == "match"}
    known |= {int(r["address"], 16) for r in orig.engine}
    return [r for r in code.table("left_out.csv") if int(r["address"], 16) not in known
            and any(w in FRAME for w in orig.words(int(r["address"], 16), int(r["size"])))]


def binding(orig):
    """the addresses that the executable has as static functions"""
    r = orig.elf.sections[".symtab"]
    strings = orig.elf.list[r[6]][1][4]
    out = {}
    for n, value, _size, info, _o, _section in struct.iter_unpack("<IIIBBH", orig.elf.data[r[4]:r[4] + r[5]]):
        if info & 15 == 2:
            out[value] = info >> 4 == 0 and out.get(value, True)
    return out


def objects():
    """{unit: path}, those of src/ first"""
    out = {}
    for unit, (path, log) in sorted(build.build().items()):
        if path:
            out[unit] = path
        else:
            print(f"{unit}: does not compile\n{log}", end="")
    got, messages = named.compile_all(named.files_below("named", named.SOURCES))
    print(*messages, sep="\n", end="\n" * bool(messages))
    out.update({unit: os.path.join(code.ROOT, "build", unit + ".o") for unit in sorted(got)})
    return out


def optimised(words):
    k = next((k for k, x in enumerate(words) if x in FRAME), None)
    if k is None:
        return False
    x = words[k + 1]                                            # sw, sd or swc1 of $a0 or $f12 at 0($fp)
    return not (x >> 26 in (43, 63, 57) and x >> 21 & 31 == 30 and x & 0xFFFF == 0 and x >> 16 & 31 in (4, 12))


def generated(orig, loaded, having):
    """[(name, size, does one of our objects have it right?)] of the functions that the compiler wrote into the game's files"""
    out = []
    unit_of = {a: unit for unit, a in orig.initialisers.items()}
    for r in {r["address"]: r for r in orig.rows if r["kind"] == "generated"}.values():
        name, a = r["name"], int(r["address"], 16)
        if name == code.INITIALISER:
            tries = [(unit_of.get(a), name)]
        elif name.startswith("__tcf_"):
            tries = [(u, n) for n in sorted(having) if re.fullmatch(r"__tcf_\d+", n) for u in having[n]]
        else:
            tries = [(u, name) for u in having[name]]
        good = False
        for unit, ours in tries:
            if unit in loaded:
                if unit in orig.initialisers:
                    loaded[unit].own = {code.INITIALISER: orig.initialisers[unit]}
                good = good or code.compare(orig, loaded[unit], ours, a, orig.size[a]) == []
        out.append((name, int(r["size"]), good))
    return out


def words(orig, obj, name, address, differences):
    i, text = differences[0]
    if i < 0:
        return text
    if text:
        return f"+0x{4 * i:X}: {text}"
    _n, start, _length, _kind, section = obj.where[name]
    ours, = struct.unpack("<I", obj.bytes(section, start + 4 * i, 4))
    return f"+0x{4 * i:X}: {ours:08X} instead of {orig.words(address + 4 * i, 4)[0]:08X}"


def main():
    quiet = "-q" in sys.argv
    orig = compare.load()
    with open(LIST, encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
    lost = missing_from_list(orig, rows)
    for r in lost:
        print(f"NOT LISTED  {r['address']} {r['size']} {r['name']}")
    static = binding(orig)
    for r in rows:
        a = int(r["address"], 16)
        orig.linkage.setdefault(a, static.get(a, False))
    loaded, having = {}, collections.defaultdict(list)
    for unit, path in objects().items():
        loaded[unit] = code.Object(path)
        for name, s in loaded[unit].where.items():
            if s[3] == 2:
                having[name].append(unit)
    for r in rows:
        name, a, size = r["name"], int(r["address"], 16), int(r["size"])
        first = re.sub(r"^.*src/main/", "", r["unit"])
        state, where, why = "missing", "", ""
        if name.startswith("__tcf_"):
            tries = [(u, n) for n in sorted(having) if re.fullmatch(r"__tcf_\d+", n) for u in having[n]]
        else:
            tries = [(u, name) for u in having[name]]
        for unit, ours in sorted(tries, key=lambda t: (t[0] != first, t[1] != name)):
            d = code.compare(orig, loaded[unit], ours, a, code.extent(orig, a, size, loaded[unit].where[ours][2]))
            if d == []:
                state, where, why = "match", unit, ""
                break
            if not where:
                state, where, why = "differs", unit, words(orig, loaded[unit], ours, a, d)
        if state != "match" and r["library"] in LIBRARIES and optimised(orig.words(a, size)):
            state, where, why = "optimised", "", ""
        r["state"], r["object"], r["difference"] = state, where, why
    total = collections.defaultdict(lambda: collections.Counter())
    unoptimised = [r for r in rows if r["state"] != "optimised"]
    for r in unoptimised:
        for key in (r["library"], "all"):
            total[key][r["state"]] += 1
            total[key][r["state"] + " bytes"] += int(r["size"])
    if not quiet:
        for r in rows:
            if r["state"] == "differs":
                print(f"  DIFFERS  {r['name']} ({r['object']}): {r['difference']}")
    print(f"{'library':14} {'match':>15} {'differs':>15} {'missing':>15}")
    for key in sorted(total, key=lambda k: (k == "all", k)):
        t = total[key]
        print(f"{key:14} " + " ".join(f"{t[s]:5} {t[s + ' bytes']:9,}" for s in ("match", "differs", "missing")))
    t = total["all"]
    other = [int(r["size"]) for r in rows if r["state"] == "optimised"]
    print(f"{len(other)} functions ({sum(other):,} bytes) of optimised libraries have a frame pointer through alloca and are not counted")
    written = generated(orig, loaded, having)
    for name, _size, good in written:
        if not good:
            print(f"  GENERATED  {name}: differs or is missing")
    right = [size for _name, size, good in written if good]
    print(f"{len(right)} of {len(written)} functions that the compiler wrote into the game's files match, {sum(right):,} of {sum(x[1] for x in written):,} bytes")
    print(f"{t['match']} of {len(unoptimised)} functions match, {t['match bytes']:,} of {sum(int(r['size']) for r in unoptimised):,} bytes")
    if "--write" in sys.argv:
        with open(LIST, "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, FIELDS, lineterminator="\n")
            w.writeheader()
            w.writerows(rows)
    return 0 if t["match"] == len(unoptimised) and len(right) == len(written) and not lost else 1


if __name__ == "__main__":
    sys.exit(main())
