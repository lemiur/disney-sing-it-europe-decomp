"""fmod_banners.py: give every file under named/fmod/ the first line and every function there the banner that AGENTS.md asks for

It only adds: "NAME -- " in front of a file's first comment, or a first line, and a banner with the function's name above a function that has none.
Descriptions are written by hand into the banners; tools/rules.py reports where one is still missing."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import named
import names

FUNCTION = re.compile(r"(?!namespace|#|//|/\*|\*/|static const|const \w+ \w+ =|typedef|class|struct|enum|extern|using)[\w~].*\)( const)?$")
NAME = re.compile(r"((?:[\w~]+(?:<[^()]*>)?::)*(?:operator\s*(?:\(\)|[^\s(]+|new\[?\]?|delete\[?\]?)|~?\w+))\(")

added = 0
for unit in named.files_below("named/fmod", (".cpp", ".h", ".hpp")):
    path = os.path.join(names.ROOT, unit)
    with open(path, encoding="utf-8", newline="") as f:
        text = f.read()
    end = "\r\n" if "\r\n" in text else "\n"
    lines = text.split(end)
    if not re.match(r"// \S+ -- \S", lines[0]):
        head = os.path.basename(unit) + " -- "
        if lines[0].startswith("// "):
            lines[0] = "// " + head + lines[0][3:]
        else:
            lines.insert(0, "// " + head + "FMOD")
    out = []
    for k, line in enumerate(lines):
        if FUNCTION.match(line) and k + 1 < len(lines) and (lines[k + 1] == "{" or lines[k + 1].startswith("    : ")):
            name = NAME.search(line)
            above = next((x for x in reversed(out) if x), "")
            if name and above != "*/":
                if out and out[-1] and out[-1] != "{":
                    out.append("")
                out += ["/*", "================", name[1], "================", "*/"]
                added += 1
        out.append(line)
    if end.join(out) != text:
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(end.join(out))
print(added, "banners added")
