"""Scopes and order of locals, compared with the debug records: blocks.py [FILE...]   (default: all of src/ and engine/)

The instructions don't tell where a local was declared. The records do: every block of a function with its start, its end and the locals
declared in it, in their order. Static variables are left out, compare.py looks at them.
"""
import sys

import build
import compare
import stabs
import world


def tree(func):
    """[(depth, start, end, names of the locals)] of every block of a function, in order"""
    out = []

    def walk(block, depth):
        out.append((depth, block.start, block.end, tuple(v.name for v in block.vars if v.where in ("stack", "register"))))
        for inner in block.blocks:
            walk(inner, depth + 1)
    walk(func.block, 0)
    return out


def records(path):
    """{symbol: tree} of one of our objects"""
    out = {}
    elf = stabs.Elf(path)
    for src, address, entries in stabs.mdebug_files(elf):
        for f in stabs.read_unit(src, src, address, entries).funcs:
            out.setdefault(f.name, tree(f))
    return out


def originals(orig):
    out = {}
    # the engine's files that have records with types: the memory card's
    engine = [world.stabs.read_unit(None, source, address, entries) for source, address, entries in world.stabs.mdebug_files(orig.elf)
              if source.startswith("../../../src/") and not source.startswith("../../../src/main/") and source.endswith(".cpp")]
    for unit in world.load().units + engine:
        for f in unit.funcs:
            out.setdefault(f.name, []).append(tree(f))
    return out


def differences(orig, theirs, unit, ours):
    """[(symbol, blocks only the original has, blocks only we have)]"""
    for r in orig.rows + orig.engine:
        if (r["header"] if r["kind"] != "engine" and r["header"] else r["file"]).lower() != unit.lower() or r["kind"] == "generated":
            continue
        for symbol in r["symbols"].split():
            if symbol in ours and symbol in theirs and ours[symbol] not in theirs[symbol]:
                a, b = theirs[symbol][0], ours[symbol]
                yield symbol, [x for x in a if x not in b], [x for x in b if x not in a]


def show(block):
    depth, start, end, names = block
    return f"depth {depth}, 0x{start:X} to 0x{end:X}: {', '.join(names) or '-'}"


def main():
    orig = compare.load()
    theirs = originals(orig)
    bad = 0
    for unit, (path, log) in sorted(build.build(sys.argv[1:] or None).items()):
        if not path:
            bad += 1
            print(f"{unit}: does not compile\n{log}", end="")
            continue
        for symbol, missing, extra in differences(orig, theirs, unit, records(path)):
            bad += 1
            print(f"{unit}: {symbol}")
            for x in missing:
                print(f"  original  {show(x)}")
            for x in extra:
                print(f"  ours      {show(x)}")
    print(f"blocks: {bad} functions differ")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
