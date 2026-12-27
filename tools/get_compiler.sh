#!/bin/sh
# Fetch one of the compilers:
# - GCC 2.95.2, 2.91.66 or 2.8.1 built for the PlayStation by decompals/old-gcc
#   (static Linux binaries cpp, cc1, cc1plus, gcc, g++);
# - psyq-gnu: the GNU toolchain Sony built the PsyQ libraries of the time
#   with (cygnus-2.7.2-970404's cpp and cc1, binutils 2.8's as), built from
#   the GNU sources by sozud/psy-q-compilers (static Linux binaries, x86_64
#   or arm64). docs/libraries.md, "psyq".
# Usage: tools/get_compiler.sh <version> <dest dir>
set -eu
version=$1
dest=$2
if [ "$version" = psyq-gnu ]; then
    case "$(uname -m)" in
    x86_64|amd64) arch=x86_64 ;;
    arm64|aarch64) arch=arm64 ;;
    *) echo "get_compiler.sh: psyq-gnu has no build for $(uname -m)" >&2; exit 1 ;;
    esac
    file=psy-q-gnu-linux-$arch.tar.gz
    url=https://github.com/sozud/psy-q-compilers/releases/download/v1.1.0/$file
else
    file=gcc-$version.tar.gz
    url=https://github.com/decompals/old-gcc/releases/download/0.17/$file
fi
sha256=$(grep " $file\$" "$(dirname "$0")/compilers.sha256" | cut -d' ' -f1)
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
curl -sSfL "$url" -o "$tmp"
echo "$sha256  $tmp" | sha256sum -c --quiet
mkdir -p "$dest"
tar xzf "$tmp" -C "$dest"
