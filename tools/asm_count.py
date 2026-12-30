#!/usr/bin/env python3
"""Counts the inline asm in the game's C/C++ (src/, include/, lib/psyq/include/), which may only go down.

usage: asm_count.py [--check | --update]

Every `__asm__` and `asm(` in src/, include/ and lib/psyq/include/ (the SDK's
inline_c.h) counts: statements, register
variables, asm labels (second names). config/asm_count.txt holds the count on
main; --check fails (exit 1) when the tree has more, and says to lower the file
when it has fewer. --update writes the current count (only ever downwards).
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIMIT = ROOT / "config" / "asm_count.txt"
PATTERN = re.compile(r"__asm__|\basm\s*\(")


def count():
    n = 0
    for d in ("src", "include", "lib/psyq/include"):
        for p in (ROOT / d).rglob("*"):
            if p.suffix in (".c", ".cpp", ".h"):
                n += len(PATTERN.findall(p.read_text(errors="replace")))
    return n


def main():
    n = count()
    limit = int(LIMIT.read_text().split()[0])
    if "--update" in sys.argv:
        if n > limit:
            sys.exit(f"asm: {n} > {limit}: the count may only go down")
        LIMIT.write_text(f"{n}\n")
        print(f"asm: {n}")
        return 0
    if n > limit:
        print(f"asm: {n}, more than {limit} (config/asm_count.txt): no new inline asm")
        return 1
    if n < limit:
        print(f"asm: {n} (lower than {limit}: run tools/asm_count.py --update)")
        return 0
    print(f"asm: {n}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
