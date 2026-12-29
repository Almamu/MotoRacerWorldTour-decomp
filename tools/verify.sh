#!/bin/sh
# The checks CONTRIBUTING.md asks for before a PR, from clean, one line each:
#
#   tools/verify.sh            (from the repository's root, in the devshell)
#
# `make` (both executables OK), `make shift` (the number of lines reporting
# something: 0), `make NON_MATCHING=1 build` (its errors: 0),
# `tools/chunks.py check`, `tools/format.py --check` and `tools/asm_count.py
# --check` (no new inline asm), then `make` again so
# build/ ends with the matching build.
J=${J:-16}
make clean >/dev/null 2>&1
make -j"$J" 2>&1 | grep -E "rror|OK" | grep -v -e "-Werror"
echo "shift reports: $(make shift 2>&1 | grep -E '^(langimg|sces),' | grep -vc 'nothing reported')"
echo "NON_MATCHING errors: $(make -j"$J" NON_MATCHING=1 build 2>&1 | grep -ci ' error')"
echo "chunks: $(tools/chunks.py check 2>&1 | tail -1)"
echo "format: $(tools/format.py --check 2>&1 | tail -1)"
echo "$(tools/asm_count.py --check)"
make -j"$J" 2>&1 | grep -E "rror|OK" | grep -v -e "-Werror"
