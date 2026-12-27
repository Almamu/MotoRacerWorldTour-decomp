#!/usr/bin/env python3
"""A binary file as the body of a C array initialiser.

  tools/bin2c.py IN OUT

writes IN's bytes to OUT as `0x07, 0x01, ...` lines, 16 bytes a line, for a
source file to #include inside an array's braces (src/sces/resources.c,
docs/data_map.md).
"""

import sys


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    data = open(sys.argv[1], "rb").read()
    with open(sys.argv[2], "w") as out:
        for i in range(0, len(data), 16):
            out.write(" ".join(f"0x{b:02X}," for b in data[i:i + 16]) + "\n")


if __name__ == "__main__":
    main()
