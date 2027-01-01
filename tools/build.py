"""Compile source files with the original compiler: build.py [FILE...]      (default: all of src/ and engine/)
                                                  build.py --types          (every class must have its original size)

HH_SRC and HH_BUILD name another source and output folder than src and build. HH_JOBS is the number of files compiled at once (default 4).
A unit is a file below src/ (the original's src/main/) or `engine/FILE` (the rest of the original's src/). The engine's headers are in engine/include/.
"folders" in config/toolchain.json gives other options to the units that match its pattern.
An object is used again while its source, the headers and the settings are the same. tools/cc.sh has the compile steps."""
import fnmatch
import hashlib
import io
import json
import os
import re
import shlex
import subprocess
import sys
import tarfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, os.environ.get("HH_SRC") or "src")
BUILD = os.path.join(ROOT, os.environ.get("HH_BUILD") or "build")
JOBS = os.environ.get("HH_JOBS") or "4"


ENGINE = os.path.join(ROOT, "engine")


def walk(folder, suffixes=(".cpp", ".c", ".h")):
    """the paths of the sources below a folder, from that folder"""
    out = []
    for top, dirs, files in os.walk(folder):
        dirs.sort()
        out += [os.path.relpath(os.path.join(top, f), folder).replace("\\", "/") for f in files if f.lower().endswith(suffixes)]
    return sorted(out)


def sources(folder=None):
    if folder:
        return walk(folder)
    return walk(SRC) + ["engine/" + f for f in walk(ENGINE, (".cpp", ".c")) if not f.startswith("include/")]


def path(unit):
    """where a unit's file is"""
    return os.path.join(ROOT, unit) if unit.startswith("engine/") else os.path.join(SRC, unit)


def headers():
    shared = {}
    for top in (os.path.join(ROOT, "include"), os.path.join(ENGINE, "include")):
        for f in walk(top, (".h",)):
            if f in shared:
                raise SystemExit(f"two headers have the name {f}")
            with open(os.path.join(top, f), "rb") as g:
                shared[f] = g.read()

    # SongSelect calls a file-local function defined in Song.h. Make the
    # same body available to partial source trees and hash it with game.h.
    with open(os.path.join(ROOT, "src", "data", "Song.h"), "rb") as f:
        shared["data/Song.h"] = f.read()
    return shared


LIBRARY = ("named/libstdcpp/include", "named/gcc32/include", "named/newlib/include")


def library():
    """{path from the project's folder: content} of the headers of the libraries that include/stl.h reaches"""
    out = {}
    for folder in LIBRARY:
        for top, dirs, files in os.walk(os.path.join(ROOT, folder)):
            dirs.sort()
            for f in sorted(files):
                if f.endswith((".h", ".inl", ".def")):
                    with open(os.path.join(top, f), "rb") as g:
                        out[os.path.relpath(os.path.join(top, f), ROOT).replace("\\", "/")] = g.read()
    return out


def settings():
    with open(os.path.join(ROOT, "config", "toolchain.json"), encoding="utf-8") as f:
        t = json.load(f)
    if os.environ.get("HH_CFLAGS"):
        t["cflags"] = os.environ["HH_CFLAGS"]
    return t


def compile_all(texts, extra=None):
    """{unit: (object or None, messages)} for {unit: source text}; nothing is kept"""
    if not texts:
        return {}
    t = settings()
    data = io.BytesIO()
    with tarfile.open(fileobj=data, mode="w") as tar:
        def put(name, content):
            info = tarfile.TarInfo(name)
            info.size = len(content)
            tar.addfile(info, io.BytesIO(content))
        for name, content in headers().items():
            put("include/" + name, content)
        for name, content in library().items():
            put(name, content.replace(b"\r\n", b"\n"))
        for name, content in {**(extra or {}), **texts}.items():
            put("src/" + name[7:] if name.startswith("engine/") else "src/main/" + name, content.replace(b"\r\n", b"\n"))
        # units with options of their own: unit, compiler flags, assembler flags
        own = [f"{u}\t{o['cflags']}\t{o['asflags']}" for u in texts for o in t.get("folders", []) if fnmatch.fnmatchcase(u, o["units"])]
        put("options", ("\n".join(own) + "\n").encode())
        put("units", "\n".join(texts).encode())
        with open(os.path.join(ROOT, "tools", "cc.sh"), "rb") as f:
            put("cc.sh", f.read().replace(b"\r\n", b"\n"))
    top = f"{t['compilers']}/{t['folder']}/"
    names = "".join(f"{k}={top}{t[k]}\n" for k in ("cc", "cc_c", "cpp", "as")) + "".join(f"{k}={shlex.quote(t[k])}\n" for k in ("cflags", "asflags"))
    script = (f"{names}export cc cc_c cpp as cflags asflags; d=$(mktemp -d /tmp/singit.XXXXXX) && trap 'rm -rf \"$d\"' EXIT && tar -xf - -C \"$d\" && "
              f"bash \"$d/cc.sh\" \"$d\" {int(JOBS)} && cd \"$d/out\" && find . -name '*.o' -o -name '*.log' | tar -cf - -T -")
    run = ["wsl.exe", "-e", "bash", "-c", script] if os.name == "nt" else ["bash", "-c", script]
    r = subprocess.run(run, input=data.getvalue(), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if r.returncode:
        raise SystemExit("the compiler couldn't be run:\n" + r.stderr.decode("utf-8", "replace")[-2000:])
    got = {}
    with tarfile.open(fileobj=io.BytesIO(r.stdout)) as tar:
        for m in tar:
            if m.isfile():
                got[m.name.lstrip("./")] = tar.extractfile(m).read()
    return {u: (got.get(u + ".o"), got.get(u + ".log", b"").decode("utf-8", "replace")) for u in texts}


def build(units=None):
    """{unit: (path of the object or None, messages)}"""
    units = sources() if units is None else units
    shared = hashlib.sha1(json.dumps(settings(), sort_keys=True).encode())
    for name, content in {**headers(), **library()}.items():
        shared.update(name.encode() + content)
    with open(os.path.join(ROOT, "tools", "cc.sh"), "rb") as f:
        shared.update(f.read())
    own = {}
    for f in sources():
        if f.endswith(".h"):
            with open(os.path.join(SRC, f), "rb") as g:
                own[f] = g.read()
            shared.update(f.encode() + own[f])
    out, todo, marks = {}, {}, {}
    for u in units:
        with open(path(u), "rb") as f:
            text = f.read()
        mark = hashlib.sha1(shared.digest() + text).hexdigest()
        stem = os.path.join(BUILD, "obj", u)
        marks[u] = mark, stem
        if os.path.exists(stem + ".mark") and open(stem + ".mark").read() == mark:
            with open(stem + ".log", encoding="utf-8") as f:
                out[u] = (stem + ".o" if os.path.exists(stem + ".o") else None, f.read())
        else:
            todo[u] = text
    for u, (obj, log) in compile_all(todo, own).items():
        mark, stem = marks[u]
        os.makedirs(os.path.dirname(stem), exist_ok=True)
        if obj:
            with open(stem + ".o", "wb") as f:
                f.write(obj)
        elif os.path.exists(stem + ".o"):
            os.remove(stem + ".o")
        with open(stem + ".log", "w", encoding="utf-8") as f:
            f.write(log)
        with open(stem + ".mark", "w") as f:
            f.write(mark)
        out[u] = (stem + ".o" if obj else None, log)
    return out


if __name__ == "__main__":
    if sys.argv[1:] == ["--types"]:
        with open(os.path.join(ROOT, "build", "check_types.cpp"), "rb") as f:
            obj, log = compile_all({"check_types.cpp": b'#include "game.h"\n' + f.read()})["check_types.cpp"]
        print(log or "every class has its original size", end="" if log else "\n")
        sys.exit(0 if obj else 1)
    bad = 0
    for u, (obj, log) in build(sys.argv[1:] or None).items():
        if not obj:
            bad += 1
            print(f"{u} does not compile")
        print(log, end="")
    sys.exit(1 if bad else 0)
