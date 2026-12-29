#!/usr/bin/env python3
"""Build a library chunk from the modules it includes.

  tools/lib_chunk.py SRC OUT LD

A PsyQ library chunk (lib/psyq/<target>/lib_NN.c) is a list of
`#include "<library>/<module>.c"` (or .s) lines, its modules in the
original's order (paths.module_includes). The modules are built with
another toolchain than the game's (Sony's GNU one, or the developers' pad
layer's GCC), each to its own object (the Makefile's module rules,
build/<target>/<module path>.o). This joins them in order with `LD -r`, so
the chunk is still one object, linked where the original has the
library's code.
"""
import subprocess
import sys
from pathlib import Path

import paths


def main():
    src, out, ld = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
    target = out.parts[1]  # build/<target>/...
    pieces = [Path("build") / target / mod.relative_to(paths.ROOT).with_suffix(".o")
              for _, mod in paths.module_includes(src)]
    # ld -r with its own script joins each section of the pieces in order
    # (the modules' .rdata is .rodata already, .mdebug gone: the Makefile's
    # module rule).
    subprocess.run([ld, "-r", "-EL", "-o", str(out)] + [str(p) for p in pieces], check=True)
    out.with_suffix(".d").write_text(f"{out}: {src}\n")


if __name__ == "__main__":
    main()
