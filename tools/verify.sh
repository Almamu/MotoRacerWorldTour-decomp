#!/bin/sh
# The checks CONTRIBUTING.md asks for before a PR, from clean, one line each:
#
#   tools/verify.sh            (from the repository's root, in the devshell)
#
# `make` and `make sdk` (both executables OK), `make shift` (the number of
# lines reporting something: 0), `make NON_MATCHING=1 build` (its errors: 0),
# `tools/chunks.py check` and `tools/format.py --check`, then `make` again so
# build/ ends with the matching build. `make sdk` needs Sony's libraries
# (tools/fetch_psyq.sh); `make split` needs the game in extracted/.
J=${J:-16}
make clean >/dev/null 2>&1
make -j"$J" 2>&1 | grep -E "rror|OK" | grep -v -e "-Werror"
make -j"$J" sdk 2>&1 | grep -E "rror|OK" | grep -v -e "-Werror"
echo "shift reports: $(make shift 2>&1 | grep -E '^(langimg|sces),' | grep -vc 'nothing reported')"
echo "NON_MATCHING errors: $(make -j"$J" NON_MATCHING=1 build 2>&1 | grep -ci ' error')"
echo "chunks: $(tools/chunks.py check 2>&1 | tail -1)"
echo "format: $(tools/format.py --check 2>&1 | tail -1)"
make -j"$J" 2>&1 | grep -E "rror|OK" | grep -v -e "-Werror"
