"""rules FILE|NAME...: check the source rules of AGENTS.md in src/ (or HH_SRC), engine/, engine/include/ and named/fmod/. A line with [match] must go; [note] is advice.

It reads the text with simple patterns, not with a parser of C++: it can miss a broken rule. What it can't judge is whether a name or a comment is right.
named/fmod/ has no records of the original, so no local is judged there (R21); its headers may have macros and declarations.
config/accepted.csv has the odd forms that the original's instructions call for, with the evidence. Each of its lines takes away one finding of that rule in that
function; a second one in the same function is reported."""
import csv
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build
import named
import names
import world

FORBIDDEN = [
    (r"\bgoto\b", "R1", "goto"),
    (r"\bvolatile\b", "R2", "volatile, which no record shows"),
    (r"\basm\b|__asm__", "R3", "assembly"),
    (r"while \(0\)|while \(false\)|if \((0|1|true|false)\)", "R4", "a condition that is always the same"),
    (r"^\s*(\w[\w.\->\[\]]*) = \1;", "R5", "a value assigned to itself"),
    (r"\*\(\w[\w: ]*\*\) ?\(\(?(char|unsigned char) \*\)|\+ 0x[0-9A-F]+\)\)", "R6", "an address worked out by hand: use the member"),
    (r"^\s*#\s*(define|undef|pragma|if|ifdef|ifndef)", "R7", "a preprocessor line; macros belong into include/"),
    (r"^\s*extern\b", "R8", "extern in a source file: the declaration belongs into include/"),
    (r"\(\s*\w+\s*\*\s*\)\s*0x[0-9A-Fa-f]+", "R9", "a pointer made of a number"),
    (r"[+-] 0(\.0*f?|[uUlL]+)?(?![.\w])|\* 1(\.0*f?|[uUlL]+)?(?![.\w])", "R10", "arithmetic without an effect"),
    (r"!\(!", "R11", "a double negation: write the plain condition"),
    (r"\bif \(!\([^()]* (==|!=) [^()]*\)\)", "R11", "a negated comparison: write the opposite one"),
    (r"\bif \((.+) (==|!=) (true|false)\)", "R12", "a bool compared with true or false"),
    (r"\bif \(-?\d+ [=!<>]=? -?\d+\)", "R4", "a comparison of two numbers"),
    (r"\?\?", "R13", "`??` is left"),
    (r"\t", "R14", "a tab"),
]
DECLARATION = re.compile(r"^\s*(?:static )?(?:const )?((?:unsigned |signed )?[A-Za-z_][\w:]*(?:<.*>)?(?:::\w+)*)(?: const)?[ *&]+(?:const )?(\w+)(?:\[[^\]]*\])*(?: = .*|\(.*\))?;")
WORDS = {"return", "delete", "else", "case", "break", "continue", "throw", "new", "goto", "using", "typedef", "class", "struct"}


def locals_of(w):
    out = {}
    for f in w.functions:
        found, stack = {p.name for p in f.record.params}, [f.record.block]
        while stack:
            b = stack.pop()
            found |= {v.name for v in b.vars}
            stack += b.blocks
        for s in f.symbols:
            out.setdefault(names.plain(w.text.get(s[2], s[2])), set()).update(found)
    for s in w.symbols:                                       # a static of a function can be in the symbol table alone: _ZZ<function>E<length><name>
        m = re.match(r"_ZZ(.+)E(\d+)(\w+)$", s[2])
        if m and len(m[3]) >= int(m[2]):
            full = "_Z" + m[1]
            if full in w.text:
                out.setdefault(names.plain(w.text[full]), set()).add(m[3][:int(m[2])])
    return out


def accepted():
    """{(file, function, rule): how many findings config/accepted.csv takes away there}"""
    path = os.path.join(names.ROOT, "config", "accepted.csv")
    out = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8", newline="") as f:
            for r in csv.DictReader(f):
                key = r["file"], r["function"], r["rule"]
                out[key] = out.get(key, 0) + 1
    return out


def check(path, text, recorded, only=None, excused=None):
    out, lines, spans = [], text.split("\n"), []

    def say(n, rule, why, kind="match"):
        out.append((n, f"{path}:{n}: [{kind}] {rule} {why}"))
    if not re.match(r"// \S+ -- \S", lines[0]):
        say(1, "R15", "the first line is `// NAME.cpp -- what the file is about`")
    for n, line in enumerate(lines, 1):
        bare = re.sub(r'"(\\.|[^"\\])*"', '""', line)
        code = re.sub(r"//.*", "", bare)
        for pattern, rule, why in FORBIDDEN:
            # engine/include/ is an include folder, as include/ is: its include guards, macros and declarations belong there
            # engine/include/ and named/'s headers are headers: their include guards, macros and declarations belong there
            header = path.startswith("engine/include/") or path.startswith("named/") and path.endswith((".h", ".hpp"))
            c_interface = path.startswith("named/") and re.match(r'extern "C" .*\)$', line)  # a definition, not a declaration
            if rule and not (rule in ("R7", "R8") and header) and not (rule == "R8" and c_interface) and re.search(pattern, bare if rule == "R13" else code):
                say(n, rule, why)
        if len(line) > 160:
            say(n, "R16", f"{len(line)} columns: 160 at most")
        if re.search(r"^\s*(if|for|while) \(.*\)\s*[^{]*;\s*$", code) and not re.search(r"^\s*}? ?while \(.*\);", code) or re.match(r"^\s*else\s+(?!if)[^{]", code):
            say(n, "R17", "a body without braces")
        if re.search(r"= (operator new|new unsigned char)\(", code):
            say(n, "R18", "raw memory for an object: write `new Class`", "note")
    # functions: a banner above each, and only recorded locals
    ns, k = [], 0
    while k < len(lines):
        line = lines[k]
        m = re.match(r"namespace (\w+)", line)
        if m:
            ns.append(m[1])
        elif line == "}" and ns and (k + 1 >= len(lines) or not any(x.startswith("}") for x in lines[k + 1:k + 2])) and not started(lines, k):
            ns.pop()
        m = re.match(r"(?!namespace|#|//|/\*|\*/|static const|const \w+ \w+ =|typedef|class|struct|enum|extern|using)[\w~].*\)( const)?$", line)
        if m and k + 1 < len(lines) and (lines[k + 1] == "{" or lines[k + 1].startswith("    : ")):
            name = re.search(r"((?:[\w~]+(?:<[^()]*>)?::)*(?:operator\s*(?:\(\)|[^\s(]+|new\[?\]?|delete\[?\]?)|~?\w+))\(", line)
            q = k - 1
            while q >= 0 and not lines[q]:
                q -= 1
            if q < 0 or lines[q] != "*/":
                say(k + 1, "R19", f"no banner above {name[1] if name else line}")
            else:
                top = max(i for i in range(q) if lines[i] == "/*")
                inside = [x for x in lines[top + 1:q] if x and not x.startswith("====")]
                if len(inside) < 2 and name and not simple(lines, k):
                    say(k + 1, "R20", f"no description in the banner of {name[1]}")
            full = "::".join(ns + [name[1]]) if name else ""
            known = next((recorded[x] for x in (full, name[1] if name else "") if x in recorded), None)
            e = k + 1
            while e < len(lines) and lines[e] != "}":
                d = DECLARATION.match(lines[e])
                if d and known is not None and d[2] not in known and d[1] not in WORDS and "// our name" not in lines[e]:
                    say(e + 1, "R21", f"{d[2]} is no recorded local of {full}: do without it, or mark it with `// our name`")
                e += 1
            q = k
            while q > 0 and lines[q - 1] not in ("", "{", "}"):
                q -= 1
            if lines[q:q + 1] != ["/*"]:                      # the banner has empty lines in it
                q = next((i for i in range(k - 1, -1, -1) if lines[i] in ("/*", "}")), k)
            spans.append((full, q + 1, e + 1))
            k = e
        k += 1
    left, kept = dict(excused or {}), []
    for n, x in sorted(out, key=lambda x: x[0]):
        key = path, next((name for name, a, b in spans if a <= n <= b), ""), x.split("] ", 1)[1].split()[0]
        if left.get(key):
            left[key] -= 1
        else:
            kept.append((n, x))
    out = kept
    if only is not None:                                      # findings in other functions are left out, those between functions stay
        other = [(a, b) for name, a, b in spans if name not in only]
        out = [(n, x) for n, x in out if not any(a <= n <= b for a, b in other)]
    return [x for _n, x in out]


def started(lines, k):
    """is the brace at line k the end of a function?"""
    depth = 0
    for i in range(k, -1, -1):
        depth += lines[i].count("}") - lines[i].count("{") if not lines[i].startswith("namespace") else 0
        if i < k and lines[i] == "{" and depth == 0:
            return not lines[i - 1].startswith("namespace")
    return False


def simple(lines, k):
    """a function of one statement or none needs no description when its name says it all"""
    e = k
    while e < len(lines) and lines[e] != "}":
        e += 1
    return e - k <= 3


def main():
    w = world.load()
    recorded, excused = locals_of(w), accepted()
    args, only = sys.argv[1:], None
    if args[:1] == ["--only"]:                               # NAME,NAME: only what stands in these functions or between functions
        only = {names.plain(w.text.get(n, n)) for n in args[1].split(",")}
        args = args[2:]
    files = args or build.sources() + ["engine/include/" + f for f in build.walk(os.path.join(build.ENGINE, "include"), (".h",))] + named.files_below("named/fmod", (".cpp", ".h", ".hpp"))
    must = notes = 0
    for a in files:
        a = a.replace("\\", "/")
        if not a.endswith((".cpp", ".c", ".h", ".hpp")):
            with open(os.path.join(names.ROOT, "config", "functions.csv"), encoding="utf-8", newline="") as f:
                a = next((r["header"] or r["file"] for r in csv.DictReader(f) if a in (r["name"], names.plain(w.text.get(r["name"], r["name"])))), a)
        ours = a.startswith("named/")
        path = os.path.join(names.ROOT, a) if ours else build.path(a)
        if not os.path.exists(path):
            print(f"{a} is not in {build.SRC}")
            must += 1
            continue
        with open(path, encoding="utf-8") as f:
            found = check(a, f.read(), {} if ours else recorded, only, excused)
        for x in found:
            print(x)
        must += sum("[match]" in x for x in found)
        notes += sum("[note]" in x for x in found)
    print(f"rules: {must} [match] findings, {notes} notes")
    return 1 if must else 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace", newline="\n")
    sys.exit(main())
