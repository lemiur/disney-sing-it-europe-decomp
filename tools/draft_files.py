"""draft_files.py: the machine drafts of all files put together, into build/drafts/src; then `HH_SRC=build/drafts/src HH_BUILD=build/drafts/out python tools/compare.py -q`"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draft
import names

orig, w, env = draft.ready()
files = sorted({r["header"] or r["file"] for r in orig.rows if r["kind"] != "generated"} | {u.file for u in w.units})
for f in files:
    path = os.path.join(names.ROOT, "build", "drafts", "src", f)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as o:
        o.write(draft.whole_file(f))
print(len(files), "files")
