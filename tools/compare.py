"""Compare all functions in src/ and engine/ with the original: compare.py [-q] [--lines] [FILE...]

Prints one line for each file, the functions that differ and extra, missing or incorrectly initialised variables; then the sums. Exit code 1 on any difference.
A function counts as matching when every instruction is the same, and every address in it means the same function, variable, text, constant or virtual table.
The engine's functions (kind `engine` in config/functions.csv) are counted apart. Most of them are inline functions of headers, and the compiler writes a
copy into every file that uses one: a function matches when an object has it right, that of the file the original names first. A `static` function has its
own copy in every file, so it is looked for in that file alone, and a file that has a copy which the original's didn't have is a difference.
The engine's total is only printed when no FILE is given.
Not compared: the tables for exceptions (.gcc_except_table, .eh_frame), and the order of functions and variables in a file."""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import code as program


def missing_lines(original, compiled):
    """Count duplicate offsets too. A disabled statement can share the next instruction."""
    have = collections.Counter(offset for offset, *_ in compiled)
    missing = []
    for offset, line, *_ in reversed(original):
        if have[offset]:
            have[offset] -= 1
        else:
            missing.append((offset, line))
    return missing[::-1]


def line_report(orig, unit, obj):
    records = {}
    for src, address, entries in program.stabs.mdebug_files(obj.elf):
        for f in program.stabs.read_unit(src, src, address, entries).funcs:
            records.setdefault(f.name, f.lines)
    for r in orig.rows:
        if (r["header"] or r["file"]).lower() != unit.lower() or r["kind"] == "generated":
            continue
        for symbol in r["symbols"].split():
            if symbol in records and symbol in orig.lines:
                for offset, line in missing_lines(orig.lines[symbol], records[symbol]):
                    yield f"{unit}: {symbol} +0x{offset:X} original line {line}"


def check(orig, unit, obj):
    """{row name: [(symbol, differences)] or None when it isn't there}"""
    out = {}
    obj.own = {n: int(r["address"], 16) for r in orig.rows if r["file"] == unit and r["kind"] == "generated" and r["static"] for n in r["symbols"].split()}
    # GCC often attributes this routine to a header. The compilation unit
    # still records its address, even when several files use the same header.
    init = program.INITIALISER
    if unit in orig.initialisers:
        a = obj.own[init] = orig.initialisers[unit]
        d = program.compare(orig, obj, init, a, orig.size[a])
        if d is None:
            d = [(-1, "missing computed initialiser")]
        out[init] = [(init, d)] if d else []
    elif init in obj.where and not unit.endswith(".h"):
        out[init] = [(init, [(-1, "unexpected computed initialiser")])]
    for r in orig.rows:
        if r["name"] == init:
            continue
        # The original was built where case doesn't count: one folder is "Conversions" to an include, "conversions" to a .cpp file.
        if unit.lower() not in (r["file"].lower(), r["header"].lower()):
            continue
        if (r["kind"] == "inline") != unit.endswith(".h"):
            continue
        found, there = [], False
        for n in r["symbols"].split():
            # a static function can have the name of another file's: take the one of this row
            a = int(r["address"], 16) if r["static"] and r["kind"] in ("function", "generated") else orig.address[n]
            d = program.compare(orig, obj, n, a, orig.size[a])
            if d is None:
                continue
            there = True
            if d:
                found.append((n, d))
        missing = [n for n in r["symbols"].split() if n not in obj.where]
        out[r["name"]] = None if not there else found + [(n, [(-1, "the compiler didn't write this copy")]) for n in missing]
    return out


def variable_names(orig):
    """Names per translation unit. A function static has a plain name in stabs and a mangled name in the object."""
    expected = collections.defaultdict(collections.Counter)
    local = collections.defaultdict(set)
    for name, addresses in orig.statics.items():
        for a in addresses:
            local[a].add(name)
    for r in program.table("variables.csv"):
        a = int(r["address"], 16)
        if not a:                                           # unresolved debug declaration, no storage located
            continue
        name = r["name"]
        if r["scope"] == "function" and local[a]:
            name = min(local[a])
        expected[r["file"]][name] += 1

    # Some function statics (CreatedBuffers) have only an ELF symbol.
    owners = {"_ZZ" + n[2:] + "E": r["header"] or r["file"]
              for r in orig.rows for n in r["symbols"].split() if n.startswith("_Z")}
    for name in orig.address:
        if name.startswith("_ZZ") and not program.static_key(orig, name):
            for i, ch in enumerate(name):
                if ch == "E" and name[:i + 1] in owners and name[i + 1:i + 2].isdigit():
                    expected[owners[name[:i + 1]]].setdefault(name, 1)
                    break
    return expected


def plain(name):
    """The last name inside of a mangled one: _ZN8Frontend5BLACKE -> BLACK"""
    m = re.match(r"_ZNK?(.*)E", name)
    last, rest = name, m[1] if m else ""
    while (m := re.match(r"(\d+)", rest)):
        last, rest = rest[m.end():m.end() + int(m[1])], rest[m.end() + int(m[1]):]
    return last


def inventory(orig, unit, obj):
    """Include untyped .bss/.sbss definitions. RTTI, vtables and guards are compiler output."""
    have = collections.Counter()
    for name, value, size, kind, section in obj.symbols:
        if not section or not name or name.startswith(("_ZTI", "_ZTS", "_ZTV", "_ZTT", "_ZTC", "_ZGV", "$", ".")):
            continue
        if kind != 1 and not (kind == 0 and (section == 0xFFF2 or section < 0xFF00 and obj.sections[section][1] == 8)):
            continue
        key = program.base_name(name)
        have[program.static_key(orig, key) or key] += 1
    want = orig.expected[unit]
    if unit.endswith(".h"):
        # Headers had no object of their own. Only unknown definitions can be diagnosed here.
        want = collections.Counter({n: count for n, count in have.items() if n in orig.recorded})
    more = have - want
    if not unit.endswith(".h"):
        # Our headers are divided otherwise than the original's: a file can get constants of a header that it did not include.
        # Such a name is recorded in other files, and the file itself does not define it.
        with open(build.path(unit), encoding="utf-8") as f:
            text = f.read()
        # Stop before the initializer: HEADING_COLOR = NICE_CREME defines only HEADING_COLOR.
        more = collections.Counter({n: c for n, c in more.items() if n not in orig.recorded or re.search(r"^\s*(?:static\s+|const\s+)[^;=(]*\b" + re.escape(plain(n)) + r"\s*(?:\[[^\]]*\]\s*)*[=;]", text, re.M)})
    return sorted(more.elements()), sorted((want - have).elements())


def engine(orig, objects):
    """[(row, [(unit, differences)])] for the engine's functions: an empty difference list when one of the objects has the function right, [] when none has it"""
    having = collections.defaultdict(list)
    for unit, obj in objects.items():
        for name, s in obj.where.items():
            if s[3] == 2:
                having[name].append(unit)
    units = {u.lower(): u for u in objects}
    out = []
    for r in orig.engine:
        name, a = r["name"], int(r["address"], 16)
        unit = units.get(r["file"].lower(), "")
        if name.startswith("__tcf_"):                   # the number of a callback depends on the rest of the file
            tries = [(u, n) for n in sorted(having) if re.fullmatch(r"__tcf_\d+", n) for u in having[n]]
        else:
            tries = [(u, name) for u in having[name]]
        if r["static"] and r["file"] and not name.startswith("__tcf_"):
            tries = [t for t in tries if t[0] == unit]
        found = []
        for u, n in sorted(tries, key=lambda t: (t[0] != unit, t[1] != name)):
            obj = objects[u]
            orig.linkage[a] = bool(r["static"])
            d = program.compare(orig, obj, n, a, program.extent(orig, a, int(r["size"]), obj.where[n][2]))
            if not d:
                found = [(u, [])]
                break
            found = found or [(u, d)]
        out.append((r, found))
    return out


def surplus(orig, objects):
    """[(unit, name)]: static functions of the engine's headers in a file whose original had none of its own"""
    wanted = collections.defaultdict(set)
    for r in orig.engine:
        if r["static"] and not r["name"].startswith("__tcf_"):
            wanted[r["name"]].add(r["file"].lower())
    return [(u, n) for u, obj in sorted(objects.items()) for n in sorted(wanted) if n in obj.where and obj.where[n][3] == 2 and u.lower() not in wanted[n]]


def local_statics(orig):
    """{unit: {name: address}} of the variables that the executable's own symbol table (.mdebug) has for an engine file. The sound files have no records,
    and a constant of one of their headers is a variable of its own in every file: only this table says which is whose. The table has a part for each
    source file, and the parts of the headers that it includes stand behind it."""
    out, mine = {}, None
    for source, _address, entries in program.stabs.mdebug_files(orig.elf):
        if re.search(r"\.(cpp|c|s|S)$", source):
            mine = None
            if source.startswith("../../../src/") and not source.startswith("../../../src/main/") and source.endswith(".cpp"):
                mine = out["engine/" + source[13:]] = {}
        if mine is not None:
            mine.update({name: value for code, value, name, _i, kind, _c in entries if code is None and kind == 2 and name.startswith("_Z")})
    return out


def statics_report(orig, unit, obj, statics):
    """[(name, what is different)] of an engine file's static variables"""
    out, have = [], set()
    for name, value, size, kind, section in obj.symbols:
        if kind != 1 or not 0 < section < 0xFF00 or not size:
            continue
        if name in statics:
            have.add(name)
            why = program.same_data(orig, obj, section, value, statics[name], size)
            if why:
                out.append((name, why))
        elif name.startswith("_ZN8ZoeSound") and name not in {n for a in orig.starts for n in orig.at[a]}:
            out.append((name, "the original has no such variable"))
    # a variable without a size is one without an initial value: it has no bytes to compare
    there = {s[0] for s in obj.symbols if s[4]}
    return out + [(name, "variable absent from our object") for name in sorted(set(statics) - there - have)]


def engine_data(orig, unit, obj, known):
    """how many differences the variables, tables and the function names of an engine unit have; prints them"""
    if not hasattr(orig, "local_statics"):
        orig.local_statics = local_statics(orig)
    data = program.variables(orig, obj) + statics_report(orig, unit, obj, orig.local_statics.get(unit, {}))
    extra = [s[0] for s in obj.symbols if s[3] == 2 and s[4] and s[0] not in known and s[0] not in orig.address and not s[0].startswith("_GLOBAL__")]
    added, missing = inventory(orig, unit, obj) if unit in orig.expected else ([], [])
    for n, why in data:
        print(f"  VALUE    {n}: {why}")
    for n in added:
        print(f"  EXTRA    {n}: the original has no such variable")
    for n in missing:
        print(f"  MISSING  {n}: variable absent from our object")
    for n in extra:
        print(f"  EXTRA    {n}: the original has no such function")
    return len(data) + len(extra) + len(added) + len(missing)


def load():
    orig = program.Original()
    orig.address = {}
    for a in orig.starts:
        for n in orig.at[a]:
            orig.address.setdefault(n, a)
    orig.expected = variable_names(orig)
    orig.recorded = set().union(*orig.expected.values())
    return orig


def main():
    args = [a for a in sys.argv[1:] if a not in ("-q", "--lines")]
    quiet = "-q" in sys.argv
    orig = load()
    total = sum(1 for r in orig.rows if r["kind"] != "generated"), sum(int(r["size"]) for r in orig.rows if r["kind"] != "generated")
    good = size = bad = 0
    extra_files = collections.defaultdict(list)
    lines = []
    objects = {}
    known = {s for r in orig.rows + orig.engine for s in r["symbols"].split()}
    results = build.build(args or None)
    if not results:
        print("src/ is empty")
    for unit, (path, log) in sorted(results.items()):
        if not path:
            bad += 1
            print(f"{unit}: does not compile\n{log}", end="")
            continue
        obj = objects[unit] = program.Object(path)
        if unit.startswith("engine/"):
            if not quiet:
                print(f"{unit}:")
            bad += engine_data(orig, unit, obj, known)
            continue
        got = check(orig, unit, obj)
        if "--lines" in sys.argv:
            lines.extend(line_report(orig, unit, obj))
        ok = [n for n, d in got.items() if d == []]
        rows = {r["name"]: r for r in orig.rows}
        good += sum(rows[n]["kind"] != "generated" for n in ok)
        size += sum(int(rows[n]["size"]) for n in ok if rows[n]["kind"] != "generated")
        wrong = {n: d for n, d in got.items() if d}
        data = program.variables(orig, obj)
        extra = [] if unit.endswith(".h") else [s[0] for s in obj.symbols if s[3] == 2 and s[4] and s[0] not in known and s[0] not in orig.address and not s[0].startswith("_GLOBAL__")]
        added, missing = inventory(orig, unit, obj)
        bad += len(added) + len(missing) + len(wrong) + len(data) + len(extra)
        if not quiet or wrong or data or extra or added or missing:
            print(f"{unit}: {len(ok)} of {len(got)} match" + (f", {len(wrong)} differ" if wrong else ""))
        for n, d in wrong.items():
            for s, x in d:
                print(f"  DIFFERS  {n}{'' if s == n else ' (' + s + ')'}  {len(x)} places" + next((f": {w}" for _i, w in x if w), ""))
        for n, why in data:
            print(f"  VALUE    {n}: {why}")
        for n in added:
            extra_files[n].append(unit)
        for n in missing:
            print(f"  MISSING  {n}: variable absent from our object")
        for n in extra:
            print(f"  EXTRA    {n}: the original has no such function")
    # The same shared header can add dozens of definitions to many files.
    groups = collections.defaultdict(list)
    for name, units in sorted(extra_files.items()):
        groups[tuple(units)].append(name)
    for units, names in groups.items():
        print("EXTRA variables in " + ", ".join(units))
        for name in names:
            print(f"  EXTRA    {name}")
    for u, n in surplus(orig, objects):
        bad += 1
        print(f"  EXTRA    {n} in {u}: the original's file had no copy of this static function")
    if not args:
        ok, right, size_right = [], 0, 0
        for r, found in engine(orig, objects):
            if found and not found[0][1]:
                right += 1
                size_right += int(r["size"])
            else:
                bad += 1
                where = r["file"] or r["header"]
                print(f"  {'DIFFERS' if found else 'MISSING'}  {r['name']} at {r['address']} ({found[0][0] if found else where})" + (f"  {len(found[0][1])} places" if found else ""))
        print(f"engine: {right} of {len(orig.engine)} functions built without optimisation match, {size_right} of {sum(int(r['size']) for r in orig.engine)} bytes")
    if "--lines" in sys.argv:
        print(f"Original-only line records (informational): {len(lines)}")
        for line in lines:
            print(line)
    print(f"{good} of {total[0]} functions match, {size} of {total[1]} bytes; {bad} differences")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
