#!/usr/bin/env bash
# make sdk: build both executables with Sony's PsyQ objects linked in place
# of the library asm they match (tools/psyq_match.py, tools/psyq_link.py),
# and check they're still byte-identical. Needs tools/fetch_psyq.sh first,
# and a normal build (make) for the linker scripts and the other objects.
# A target the Makefile links without a linker script (<target>_OBJECTS) is
# linked the same way, from the object order psyq_link.py writes.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -z "${CROSS:-}" ]; then
    command -v mipsel-unknown-linux-gnu-as >/dev/null && CROSS=mipsel-unknown-linux-gnu- || CROSS=mipsel-linux-gnu-
fi
AS=${CROSS}as
LD=${CROSS}ld
OBJCOPY=${CROSS}objcopy
ASFLAGS="-EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -O1 -G0 -I include"
OUT=build/sdk
# A variable the Makefile sets (tools/paths.py)
mkvar() { python3 -c 'import sys; sys.path.insert(0, "tools"); import paths; print(paths.make_var(sys.argv[1]))' "$1"; }
[ -x tools/psyq/psyq-obj-parser ] || { echo "tools/psyq is missing: run tools/fetch_psyq.sh" >&2; exit 1; }
mkdir -p "$OUT"
python3 tools/psyq_match.py --json "$OUT/match.json" > "$OUT/match.txt"
for t in langimg sces; do
    d="$OUT/$t"
    rm -rf "$d"
    python3 tools/psyq_link.py "$t" "$OUT/match.json" "$d"
    while read -r src obj; do
        mkdir -p "$(dirname "$obj")"
        $AS $ASFLAGS -o "$obj" "$src"
        # 4-byte sections, as in the Makefile (ALIGN4)
        $OBJCOPY --set-section-alignment .text=4 --set-section-alignment .data=4 \
            --set-section-alignment .bss=4 --set-section-alignment .rodata=4 "$obj"
    done < "$d/objects.txt"
    if [ -f "$d/$t.objects" ]; then
        # As the Makefile links it: the objects in order, ld's own script.
        # The SDK objects' .rdata is .rodata to it, and the addresses
        # psyq_link.py read back are --defsym's.
        find "$d/sdk" -name '*.o' -exec $OBJCOPY --rename-section .rdata=.rodata {} \;
        mapfile -t objects < "$d/$t.objects"
        mapfile -t syms < <(sed -n 's/^\([^ ]*\) = \(0x[0-9A-Fa-f]*\);$/--defsym=\1=\2/p' "$d/${t}_syms.ld")
        $LD -EL -N -Ttext="$(mkvar ${t}_LOAD)" -e "$(mkvar ${t}_ENTRY)" --no-warn-rwx-segments -Map "$d/$t.map" \
            "${syms[@]}" -o "$d/$t.elf" "${objects[@]}"
        $OBJCOPY -O binary -j .text -j .rodata -j .data "$d/$t.elf" "$d/$t.img"
        python3 tools/exe_header.py psx-exe "$d/$t.elf" "$d/$t.img" "$OUT/$t.bin" \
            --stack "$(mkvar ${t}_STACK)" --marker "$(mkvar ${t}_MARKER)"
        continue
    fi
    # The hand-written second names, as in the Makefile, where there are any
    manual=()
    if [ -f "linker/$t/undefined_syms_manual.txt" ]; then
        manual=(-T "linker/$t/undefined_syms_manual.txt")
    fi
    $LD -EL --no-check-sections --no-warn-rwx-segments -Map "$d/$t.map" \
        -T "$d/${t}_syms.ld" -T "$d/$t.ld" \
        "${manual[@]}" -o "$d/$t.elf"
    $OBJCOPY -O binary "$d/$t.elf" "$OUT/$t.bin"
done
python3 -c "import sys; p=sys.argv[1]; d=open(p,'rb').read(); n=-(len(d)-16)%2048; open(p,'ab').write(bytes(n))" "$OUT/langimg.bin"
if ! sed "s| build/| $OUT/|" config/checksums.sha1 | sha1sum -c; then
    # Where they differ (file offsets, from 1), against the normal build
    for t in langimg sces; do cmp -l "build/$t.bin" "$OUT/$t.bin" | head -20 | sed "s|^|$t: |"; done
    exit 1
fi
# Both matched: record which functions Sony's objects provide, for
# tools/chunks.py.
for t in langimg sces; do cp "$OUT/$t/replaced.txt" "$OUT/$t.sdk_functions.txt"; done
