"""show.py NAME: the original's instructions of a function, with source lines, names, texts, constants, its parameters, locals and blocks

NAME is the mangled name or the readable one (Frontend::MenuItem::SetPos); one that fits several functions lists them."""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone
import code as program
import names
import world

MD = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS64 | capstone.CS_MODE_LITTLE_ENDIAN)
REG = "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split()


def instruction(x, a):
    op = x >> 26
    if op == 28 or op in (30, 31) or op in (18, 54, 62):      # the EE's own instructions
        rs, rt, rd, sa, fn = x >> 21 & 31, x >> 16 & 31, x >> 11 & 31, x >> 6 & 31, x & 63
        if op in (30, 31):
            return f"{'lq' if op == 30 else 'sq'} ${REG[rt]}, {program.signed(x & 0xFFFF)}(${REG[rs]})"
        if op in (54, 62):
            return f"{'lqc2' if op == 54 else 'sqc2'} $vf{rt}, {program.signed(x & 0xFFFF)}(${REG[rs]})"
        if op == 28 and fn in (24, 25):
            return f"mult1 ${REG[rd]}, ${REG[rs]}, ${REG[rt]}"
        return f"{'mmi' if op == 28 else 'cop2'} 0x{x:08X}"
    if op == 0 and x & 63 == 24 and x >> 11 & 31:
        return f"mult ${REG[x >> 11 & 31]}, ${REG[x >> 21 & 31]}, ${REG[x >> 16 & 31]}"
    if op == 17 and x >> 21 & 31 == 16 and x & 63 in (24, 26, 28, 30, 31, 22, 40, 41):
        fd, fs, ft = x >> 6 & 31, x >> 11 & 31, x >> 16 & 31
        n = {24: "adda.s", 26: "mula.s", 28: "madd.s", 30: "madda.s", 31: "msuba.s", 22: "rsqrt.s", 40: "max.s", 41: "min.s"}[x & 63]
        return f"{n} $f{fd}, $f{fs}, $f{ft}"
    if op == 17 and x >> 21 & 31 == 16 and x & 63 == 4:
        return f"sqrt.s $f{x >> 6 & 31}, $f{x >> 16 & 31}"
    i = next(MD.disasm(struct.pack("<I", x), a, 1), None)
    if op == 17 and x >> 21 & 31 == 16 and x & 63 == 54:
        return f"c.le.s $f{x >> 11 & 31}, $f{x >> 16 & 31}"
    if op == 17 and x >> 21 & 31 == 16 and x & 63 == 52:
        return f"c.lt.s $f{x >> 11 & 31}, $f{x >> 16 & 31}"
    return f"{i.mnemonic} {i.op_str}".strip() if i else f".word 0x{x:08X}"


def meaning(orig, w, a, width, x):
    n = orig.name(a)
    if x >> 26 in (2, 3):
        return names.plain(w.text.get(n, n)) if x >> 26 == 3 else ""
    if n.startswith("0x"):
        if width == 4 and x >> 26 == 49:
            return f"{struct.unpack('<f', orig.read(a, 4) or bytes(4))[0]!r}"
        s = orig.string(a) if not width else None
        return '"' + s.decode("latin-1").replace("\n", "\\n") + '"' if s is not None else n
    base, _p, off = n.partition("+")
    return w.text.get(base, base) + (f"+{off}" if off else "")


def find(orig, w, text):
    rows = [r for r in orig.rows if r["name"] == text or text in r["symbols"].split()]
    if not rows:
        rows = [r for r in orig.rows if names.plain(w.text.get(r["name"], r["name"])) == text]
    if not rows:
        rows = [r for r in orig.rows if ("::" + names.plain(w.text.get(r["name"], r["name"]))).endswith("::" + text)]
    return rows


def record(w, name):
    return next((f for f in w.functions if f.name == name or any(s[2] == name for s in f.symbols)), None)


def listing(orig, w, row, symbol=None):
    f = record(w, row["name"])
    symbol = symbol or row["name"]
    a, size = next((a, z) for a, z, n in f.symbols if n == symbol)
    words = orig.words(a, size)
    refs = program.references(orig, a, words)
    out = [f"{row['prototype'] or w.text.get(row['name'], row['name'])}", f"{row['name']}  {row['file']} lines {row['line']}-{row['end']}  0x{a:X}, {size} bytes"]
    if len(f.symbols) > 1:
        out.append("copies of the same source: " + ", ".join(s[2] for s in f.symbols))
    frame = -program.signed(words[0] & 0xFFFF) if words[0] >> 16 == 0x27BD else 0
    for v in f.record.params:
        out.append(f"  parameter {w.spell(f.unit, v.type, v.name)}   {v.place + frame}($fp)" if v.where == "stack" else f"  parameter {w.spell(f.unit, v.type, v.name)}   register {v.place}")

    def block(b, depth):
        for v in b.vars:
            place = f"{v.place + frame}($fp)" if v.where == "stack" else f"register {v.place}" if v.where == "register" else f"static at 0x{v.place:X}"
            out.append(f"  {'  ' * depth}local {w.spell(f.unit, v.type, v.name)}   {place}")
        for c in b.blocks:
            out.append(f"  {'  ' * depth}block +0x{c.start:X} to +0x{c.end:X}")
            block(c, depth + 1)
    block(f.record.block, 0)
    lines = {}
    for o, line, _file in f.record.lines:
        lines.setdefault(o, []).append(line)
    targets = {i + 1 + program.signed(x & 0xFFFF) for i, x in enumerate(words) if x >> 26 in (1, 4, 5, 6, 7, 20, 21, 22, 23) or x >> 26 == 17 and x >> 21 & 31 == 8}
    for i, x in enumerate(words):
        for line in lines.get(4 * i, []):
            out.append(f"line {line}")
        text = instruction(x, a + 4 * i)
        m = re.search(r"0x([0-9a-f]+)$", text)
        if m and (x >> 26 in (1, 4, 5, 6, 7, 20, 21, 22, 23) or x >> 26 == 17 and x >> 21 & 31 == 8):
            text = text[:m.start()] + f"+0x{4 * (i + 1 + program.signed(x & 0xFFFF)):X}"
        note = meaning(orig, w, *refs[i], x) if i in refs else ""
        if x >> 26 == 3:
            text = "jal"
        out.append(f"{'>' if i in targets else ' '} +0x{4 * i:<4X} {text:32}{'  ' + note if note else ''}".rstrip())
    return "\n".join(out)


def main():
    import compare
    orig, w = compare.load(), world.load()
    code = 0
    for text in sys.argv[1:]:
        rows = find(orig, w, text)
        if len(rows) == 1:
            print(listing(orig, w, rows[0], text if text != rows[0]["name"] and text in rows[0]["symbols"].split() else None))
        elif rows:
            print(f"{text} is the name of {len(rows)} functions:")
            for r in rows:
                print(f"  {r['name']}  {r['file']}  {r['prototype']}")
        else:
            print(f"no function {text}")
            code = 1
    return code


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    sys.exit(main())
