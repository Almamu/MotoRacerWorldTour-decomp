#!/usr/bin/env python3
"""Build a library chunk that includes modules written in C.

  tools/lib_chunk.py SRC OUT LD 'PIPELINE'

A PsyQ library chunk (lib/psyq/<target>/lib_NN.c) is INCLUDE_ASMs, and
`#include "<library>/<module>.c"` lines for the modules decompiled in C
(paths.module_includes). The modules are built with another toolchain than
the asm (Sony's GNU one: its as filled the delay slots itself, and can't
assemble splat's asm), each to its own object (the Makefile's module rule,
build/<target>/<module path>.o). This compiles the asm between them with
PIPELINE (the chunk's own command, with {in}, {out} and {dep} for the
source, the object and the dependency file) and joins it all in order with
`LD -r`, so the chunk is still one object, as the linker script has it.
"""
import subprocess
import sys
from pathlib import Path

import paths


def main():
    src, out, ld, pipeline = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], sys.argv[4]
    target = out.parts[1]  # build/<target>/...
    text = src.read_text()
    work = out.with_suffix(".parts")
    work.mkdir(parents=True, exist_ok=True)
    # The lines before the first INCLUDE_ASM (the headers) go in every part.
    incs = paths.module_includes(src)
    first = min([text.find("INCLUDE_")] + [m.start() for m, _ in incs])
    head, pos = text[:first], first
    pieces = []  # objects, in order
    deps = set()
    for i, (m, mod) in enumerate(incs + [(None, None)]):
        body = text[pos:m.start() if m else len(text)]
        if "INCLUDE_" in body:
            part = work / f"part{i}.c"
            part.write_text(head + body)
            o, d = work / f"part{i}.o", work / f"part{i}.d"
            cmd = pipeline.format(**{"in": part, "out": o, "dep": d})
            subprocess.run(["bash", "-o", "pipefail", "-c", cmd], check=True)
            pieces.append(o)
            if d.exists():
                deps.add(d)
        if m:
            pieces.append(Path("build") / target / mod.relative_to(paths.ROOT).with_suffix(".o"))
            pos = m.end()
    script = work / "join.ld"
    rule = lambda secs: " ".join(f"{p}({' '.join(secs)})" for p in pieces)
    script.write_text("SECTIONS\n{\n"
                      f"    .text 0 : {{ {rule(['.text'])} }}\n"
                      f"    .rodata 0 : {{ {rule(['.rodata', '.rdata'])} }}\n"
                      f"    .data 0 : {{ {rule(['.data'])} }}\n"
                      f"    .bss 0 : {{ {rule(['.bss'])} }}\n"
                      "    /DISCARD/ : { *(.mdebug) *(.comment) }\n}\n")
    subprocess.run([ld, "-r", "-EL", "-T", str(script), "-o", str(out)] + [str(p) for p in pieces],
                   check=True)
    # One dependency file for the chunk: its parts' (headers, the asm
    # they include) and its source's, under the chunk's object.
    lines = [f"{out}: {src}"]
    for d in sorted(deps):
        lines.append(d.read_text().split(":", 1)[1].strip())
    out.with_suffix(".d").write_text(" \\\n ".join(lines) + "\n")


if __name__ == "__main__":
    main()
