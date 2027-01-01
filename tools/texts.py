"""texts.py NAME...: the texts and float constants that a function of the original uses, by address"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import code as program
import compare
import show
import world

if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    orig, w = compare.load(), world.load()
    for name in sys.argv[1:]:
        for r in show.find(orig, w, name):
            a, size = int(r["address"], 16), int(r["size"])
            words = orig.words(a, size)
            seen = set()
            for k, (p, width) in sorted(program.references(orig, a, words).items()):
                if p in seen or words[k] >> 26 in (2, 3, 15) or not orig.name(p).startswith("0x"):
                    continue
                seen.add(p)
                if width == 4 and words[k] >> 26 == 49:
                    print(f"0x{p:08X}  {struct.unpack('<f', orig.read(p, 4))[0]!r}f")
                elif not width and orig.string(p) is not None:
                    print(f"0x{p:08X}  \"{orig.string(p).decode('latin-1').encode('unicode_escape').decode()}\"")
