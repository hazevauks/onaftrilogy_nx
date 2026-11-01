#!/usr/bin/env python3
"""imports_union.py -- tools/imports_needed.txt for the three games at once.

runtime/tools/gen_imports.py --libs scans one game's libraries; the trilogy
loads one of three builds of the GameMaker runner, so the table must serve
the union of their imports. Each argument is one game's armeabi-v7a library
folder; the modules scanned are those of imports.cfg's MODULES that the
folder holds (liboboe.so is ONAF 3's only). A symbol is weak only when it is
weak everywhere it is imported. Symbol names only: no game content.

  python3 tools/imports_union.py <onaf1>/lib/armeabi-v7a <onaf2>/lib/armeabi-v7a <onaf3>/lib/armeabi-v7a
  python3 runtime/tools/gen_imports.py
MIT.
"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "runtime", "tools"))
import gen_imports  # noqa: E402


def main(dirs):
    modules = gen_imports.read_cfg(os.path.join(HERE, "imports.cfg"))[0]
    need = {}
    for d in dirs:
        present = [m for m in modules if os.path.isfile(os.path.join(d, m))]
        if not present:
            sys.exit(f"imports_union: no module of {modules} in {d}")
        for n, weak in gen_imports.needed_from_libs(d, present).items():
            need[n] = need.get(n, True) and weak
        print(f"{d}: {' '.join(present)}", file=sys.stderr)
    with open(os.path.join(HERE, "imports_needed.txt"), "w", newline="\n") as f:
        f.write("# symbol weak(0/1) -- the union of the three games' (tools/imports_union.py)\n")
        for n in sorted(need):
            f.write(f"{n} {int(need[n])}\n")
    print(f"{len(need)} imports", file=sys.stderr)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1:])
