"""Mangled names (Itanium C++ ABI) and the readable names behind them.

readable(names)       {mangled: "Frontend::MenuItem::SetPos(float, float)"}; c++filt of WSL does the work, build/readable.json keeps it
parts(text)           ("Frontend::MenuItem", "SetPos", ["float", "float"], is it const)
plain(text)           "Frontend::MenuItem::SetPos"
short(type)           a type as the source spells it: std::string, std::vector<int>, std::list<int>::iterator"""
import functools
import json
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, "build", "readable.json")


def readable(names):
    known = {}
    if os.path.exists(CACHE):
        with open(CACHE, encoding="utf-8") as f:
            known = json.load(f)
    todo = sorted({n for n in names if n.startswith("_Z")} - set(known))
    if todo:
        run = ["wsl.exe", "-e", "c++filt"] if os.name == "nt" else ["c++filt"]
        out = subprocess.run(run, input="\n".join(todo).encode(), stdout=subprocess.PIPE, check=True).stdout.decode().split("\n")
        known.update(zip(todo, out))
        os.makedirs(os.path.dirname(CACHE), exist_ok=True)
        with open(CACHE + ".new", "w", encoding="utf-8") as f:
            json.dump(known, f)
        os.replace(CACHE + ".new", CACHE)
    return known


def split_top(text, sep):
    """text cut at every `sep` that isn't inside brackets"""
    out, depth, start, i = [], 0, 0, 0
    while i < len(text):
        c = text[i]
        if text.startswith("operator", i):
            m = re.match(r"operator(?:\(\)|<<=?|>>=?|<=|>=|->\*?|<|>)?", text[i:])
            i += len(m[0])
            continue
        if c in "<([{":
            depth += 1
        elif c in ">)]}":
            depth -= 1
        elif not depth and text.startswith(sep, i):
            out.append(text[start:i])
            i += len(sep)
            start = i
            continue
        i += 1
    return out + [text[start:]]


@functools.lru_cache(None)
def parts(text):
    const = text.endswith(" const")
    if const:
        text = text[:-6]
    params = None
    if text.endswith(")"):
        depth = 0
        for i in range(len(text) - 1, -1, -1):
            depth += (text[i] == ")") - (text[i] == "(")
            if not depth:
                break
        if not text[:i].endswith("operator"):
            inside = text[i + 1:-1]
            params = [p.strip() for p in split_top(inside, ",")] if inside else []
            text = text[:i]
    names = split_top(text, "::")
    if not names[0].startswith("operator"):                  # the return type of a template function stands in front
        names[0] = split_top(names[0], " ")[-1]
    return "::".join(names[:-1]), names[-1], params, const


def plain(text):
    scope, name, _p, _c = parts(text)
    return scope + "::" + name if scope else name


def arguments(text):
    """'map<int, float>' -> ("map", ["int", "float"])"""
    i = text.find("<")
    if i < 0:
        return text, []
    return text[:i], [a.strip() for a in split_top(text[i + 1:text.rindex(">")], ",")]


def declare(t, name):
    """'void (*)(int)' and a name -> 'void (*name)(int)'"""
    t = short(t)
    m = re.search(r"\((?:[\w:]+::)?[*&]+\)", t)
    return t[:m.end() - 1] + name + t[m.end() - 1:] if m else t + " " + name


def inside(ns, line):
    """a line of source as it stands in `namespace ns`: without that name in front of others"""
    return re.sub(r"(?<![\w:\"])" + re.escape(ns) + r"::(?=[\w~])", "", line)


STRING = re.compile(r"(?:std::)?basic_string<char, ?std::char_traits<char>, ?std::allocator<char> ?>")


@functools.lru_cache(None)
def short(t):
    t = STRING.sub("std::string", t.strip())
    if "<" not in t:
        return t
    m = re.match(r"(.*?)(operator(?:<<=?|<=?|>>=?|>=?|->\*?).*)$", t)
    if m:
        return (short(m[1][:-2]) + "::" if m[1].endswith("::") else m[1]) + m[2]
    i = t.index("<")
    depth, j = 0, i
    while True:                                              # the end of the first argument list
        depth += (t[j] == "<") - (t[j] == ">")
        j += 1
        if not depth or j == len(t):
            break
    m = re.match(r"(.*?)([\w:]+)$", t[:i])
    if not m:                                                 # a class inside a template's instance
        return t
    before, name, rest = m[1], m[2], t[j:]
    args = [short(a) for a in arguments(t[i:j])[1]]
    base = name.split("::")[-1]
    std = name.startswith(("std::", "__gnu_cxx::")) or "::" not in name
    if std and base == "__normal_iterator":
        const = args[0].startswith("const ") or " const" in args[0]
        name = args[1] + ("::const_iterator" if const else "::iterator")
    elif std and base == "_List_iterator":
        name = f"std::list<{args[0]}{' ' if args[0].endswith('>') else ''}>" + ("::const_iterator" if "const" in args[1] else "::iterator")
    elif std and base == "_Rb_tree_iterator":
        inner = arguments(args[0])[1]
        key = re.sub(r" const$|^const ", "", inner[0])
        name = f"std::map<{key}, {inner[1]}{' ' if inner[1].endswith('>') else ''}>" + ("::const_iterator" if "const" in args[1].replace(inner[0], "") else "::iterator")
    else:
        if std and base in ("vector", "list", "map", "set", "deque", "multimap"):
            args = [a for a in args if not a.startswith(("std::allocator", "std::less"))]
            name = name if name.startswith("std::") else "std::" + name
        name += "<" + ", ".join(args) + (" >" if args and args[-1].endswith(">") else ">")
    return short(before) + name + short(rest) if rest and "<" in rest else before + name + rest
