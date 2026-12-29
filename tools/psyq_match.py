#!/usr/bin/env python3
"""Find which PsyQ SDK objects are linked into the executables, exactly.

  tools/psyq_match.py [--json OUT]

Reads the libraries fetched by tools/fetch_psyq.sh (tools/psyq/<version>/,
including Sony's patches/ directories), converts every module with
psyq-obj-parser (tools/psyq_obj.py where it can't; cached under
tools/psyq/elf/), and looks for each object's whole .text in the library
part of each executable: every byte must be equal except the fields its
relocations fill in (an object's code also without the nop that pads it
to 8 bytes). Then, for the objects not found whole, each of their
functions alone (function_matches). Prints, for each executable, every
object and run of functions found, its address and the library versions
whose object is identical there, and how much of the library code that
covers.
"""
import json
import re
import struct
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import paths  # noqa: E402
import psyq_lib  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PSYQ = ROOT / "tools" / "psyq"
PARSER = PSYQ / "psyq-obj-parser"
# target: (file, file offset of vram 0, library code start, end)

def image(target, path):
    """The original executable's bytes: extracted/, or the build, which is
    byte-identical once `make` says OK (CI has no copy of the game)."""
    for p in (ROOT / path, ROOT / "build" / f"{target}.bin"):
        if p.exists():
            return p.read_bytes()
    sys.exit(f"neither {path} nor build/{target}.bin is there: run make first")

TARGETS = {
    "langimg": ("extracted/mr3dat/data/LANGIMG.DAT", -0x800117F0, 0x800A7084, 0x800B716C),
    "sces": ("extracted/disc/SCES_030.37", 0x800 - 0x80133334, 0x80136B4C, 0x8014C224),
}
# Libraries that carry copies of other libraries' code under other names
# (libds's DsMix is libcd's CdMix, ...). Both executables use libcd (its
# strings are there), so these copies aren't taken.
COPIES = {"LIBDS", "LIBGS", "LIBHMD", "LIBMCX", "LIBCOMB"}
# Relocation types and the bits of the instruction word they fill in.
MASKS = {2: 0xFFFFFFFF, 4: 0x03FFFFFF, 5: 0xFFFF, 6: 0xFFFF, 7: 0xFFFF}


def sources():
    """[(version, library path)] of every fetched library, patches included."""
    out = []
    for d in sorted(p for p in PSYQ.iterdir() if p.is_dir() and p.name[0].isdigit()):
        for lib in sorted(d.rglob("*")):
            if lib.suffix.upper() == ".LIB":
                rel = lib.relative_to(d).as_posix()
                version = d.name + ("p" if rel.lower().startswith("patches/") else "")
                out.append((version, lib))
    return out


def elf_text(path):
    """(.text bytes, [(offset, mask)]) of an ELF32 little-endian object."""
    d = path.read_bytes()
    shoff, = struct.unpack_from("<I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    strtab = secs[shstrndx]
    name = lambda s: d[strtab[4] + s[0]:d.index(b"\0", strtab[4] + s[0])].decode()
    text = relocs = None
    tidx = None
    for i, s in enumerate(secs):
        if name(s) == ".text":
            text, tidx = d[s[4]:s[4] + s[5]], i
    if text is None:
        return b"", []
    masks = []
    for s in secs:
        if s[1] == 9 and s[7] == tidx:  # SHT_REL for .text
            for off in range(s[4], s[4] + s[5], 8):
                r_off, info = struct.unpack_from("<II", d, off)
                masks.append((r_off, MASKS.get(info & 0xFF, 0xFFFFFFFF)))
    return text, masks


def objects():
    """[(version, LIB, module, text, masks, path)], converting what isn't cached."""
    out = []
    for version, lib in sources():
        cache = PSYQ / "elf" / version / lib.stem.upper()
        mods = psyq_lib.modules(lib)
        if not cache.exists():
            psyq_lib.cmd_elf(str(lib), str(cache), str(PARSER))
        elif any(not (cache / f"{name}.o").exists() for name, _, _ in mods):
            # A cache from before tools/psyq_obj.py converted what
            # psyq-obj-parser can't
            psyq_lib.cmd_elf(str(lib), str(cache), str(PARSER), missing=True)
        for name, _, _ in mods:
            o = cache / f"{name}.o"
            if o.exists():
                text, masks = elf_text(o)
                if len(text) >= 8:
                    out.append((version, lib.stem.upper(), name, text, masks, o))
    return out


def known_symbols(target):
    """{name: address} of the symbols build/<target>.elf defines (the
    original's addresses: the build is byte-identical), a global one where
    a static of the same name is there too."""
    elf = ROOT / "build" / f"{target}.elf"
    if not elf.exists():
        sys.exit(f"{elf.relative_to(ROOT)} is missing: run make first")
    nm = subprocess.run([paths.cross("nm"), "-n", "--defined-only", str(elf)], capture_output=True,
                        text=True, check=True).stdout
    out, local = {}, {}
    for line in nm.splitlines():
        p = line.split()
        if len(p) != 3 or p[1] in "aAN":
            continue
        (out if p[1].isupper() else local).setdefault(p[2], int(p[0], 16))
    return {**local, **out}


def externals_agree(obj, base, data, delta, known, window=None):
    """False if one of the object's calls or address loads of a named
    symbol lands somewhere else than that symbol in the original (of those
    in window, [lo, hi) of its .text, if given)."""
    import psyq_link  # noqa: E402
    for name, vals in psyq_link.resolve_externals(obj, base, data, delta,
                                                  window=window).items():
        if name in known and vals != {known[name]}:
            return False
    return True


def sizes(text, masks):
    """The sizes of the text to look for: all of it, and without the nop
    that pads it to 8 bytes in the object, which the executable can lack
    (libsnd's UT_REV in the boot executable)."""
    out = [len(text)]
    if (len(text) % 8 == 0 and len(text) > 8 and text[-4:] == bytes(4)
            and all(off != len(text) - 4 for off, _ in masks)):
        out.append(len(text) - 4)
    return out


def pattern(text, masks):
    """A regex for the text with the relocated bits free."""
    free = bytearray(len(text))  # 1 where a byte is relocated
    for off, mask in masks:
        for i in range(4):
            if (mask >> (8 * i)) & 0xFF:
                free[off + i] = 1
    return re.compile(b"".join(b"." if free[i] else re.escape(text[i:i + 1])
                               for i in range(len(text))), re.S)


def functions(obj, base):
    """[(name, address)] of the global functions an object defines."""
    import psyq_link  # noqa: E402
    _, sections, symbols, _ = psyq_link.elf(obj)
    text = sections[".text"][2]
    return sorted(((n, base + v) for n, v, shndx, bind in symbols
                   if shndx == text and bind == 1 and n), key=lambda f: f[1])


def boundaries(obj, size):
    """{offset: name} of where an object's functions start (each symbol of
    its .text, its section and file symbols aside; a global's name before
    a local's), and its end (named "")."""
    import psyq_link  # noqa: E402
    d, sections, _, _ = psyq_link.elf(obj)
    tidx = sections[".text"][2]
    out = {size: ""}
    for name, val, _, shndx, bind, _, typ in sorted(psyq_link.symtab(d), key=lambda e: -e[4]):
        if shndx == tidx and name and typ not in (3, 4) and val < size:
            out.setdefault(val, name)
    return dict(sorted(out.items()))


def function_matches(objs, blob, lo, data, delta, known, taken):
    """Functions of the objects not found whole that are, each alone: its
    bytes from its symbol to the next, every byte equal but what its
    relocations fill in, in one place only, its calls and address loads of
    named symbols landing on them (or, found in several places, in the one
    that has its name), and outside the objects found whole (taken,
    [(lo, hi)]). Runs of them from one object, next to each other
    in both, are put together. [{address, lib, module, size, versions,
    functions, slice: [lo, hi] of its .text}]"""
    found = defaultdict(set)  # (address, LIB, module, lo, size) -> versions
    paths = {}
    seen = {}  # (bytes, masks) -> matches: the same function in several releases
    fname = {}  # (LIB, module, lo) -> the function's name
    for version, lib, name, text, masks, obj in objs:
        if lib in COPIES:
            continue
        names = boundaries(obj, len(text))
        cuts = list(names)
        for flo, fhi in zip(cuts, cuts[1:]):
            ends = [fhi]
            if fhi == len(text) and len(text) - 4 in sizes(text, masks) and fhi - 4 > flo:
                ends.append(fhi - 4)
            for end in ends:
                if end - flo < 8:
                    continue
                sub = [(o - flo, m) for o, m in masks if flo <= o < end]
                key = (text[flo:end], tuple(sub))
                if key not in seen:
                    seen[key] = [lo + m.start() for m in pattern(*key).finditer(blob)
                                 if m.start() % 4 == 0]
                spots = [a for a in seen[key]
                         if externals_agree(obj, a - flo, data, delta, known, (flo, end))]
                for a in spots:
                    found[(a, lib, name, flo, end - flo)].add(version)
                    paths.setdefault((a, lib, name, flo, end - flo), obj)
                    fname[(lib, name, flo)] = names[flo]
    places = defaultdict(set)
    for a, lib, name, flo, size in found:
        places[(lib, name, flo, size)].add(a)

    def named(k):  # where the executable has the function's name
        return known.get(fname[k[1:4]]) == k[0]

    found = {k: v for k, v in found.items()
             if (len(places[k[1:]]) == 1 or named(k))
             and not any(t0 < k[0] + k[4] and k[0] < t1 for t0, t1 in taken)}
    # The largest at each place (the one with its name there first), none
    # inside another
    kept, end = [], 0
    for k in sorted(found, key=lambda k: (k[0], -k[4], not named(k))):
        if k[0] >= end:
            kept.append(k)
            end = k[0] + k[4]
    runs = []
    for k in kept:
        a, lib, name, flo, size = k
        r = runs[-1] if runs else None
        if (r and (r["lib"], r["module"]) == (lib, name) and r["address"] + r["size"] == a
                and r["slice"][1] == flo and r["versions"] & found[k]):
            r["size"] += size
            r["slice"][1] += size
            r["versions"] &= found[k]
            continue
        runs.append({"address": a, "lib": lib, "module": name, "size": size,
                     "versions": set(found[k]), "slice": [flo, flo + size], "path": paths[k]})
    for r in runs:
        base = r["address"] - r["slice"][0]
        r["functions"] = [(n, f) for n, f in functions(r.pop("path"), base)
                          if r["address"] <= f < r["address"] + r["size"]]
        r["versions"] = sorted(r["versions"])
    return runs


def main():
    out_json = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    if not PARSER.exists():
        sys.exit("tools/psyq is missing: run tools/fetch_psyq.sh first")
    objs = objects()
    result = {}
    for target, (path, delta, lo, hi) in TARGETS.items():
        data = image(target, path)
        blob = data[lo + delta:hi + delta]
        known = known_symbols(target)
        found = defaultdict(set)  # (address, LIB, module, size) -> versions
        paths = {}
        for version, lib, name, text, masks, obj in objs:
            for size in sizes(text, masks):
                for m in pattern(text[:size], masks).finditer(blob):
                    a = lo + m.start()
                    # Same bytes, but its calls go to other functions: other code.
                    if a % 4 == 0 and externals_agree(obj, a, data, delta, known):
                        found[(a, lib, name, size)].add(version)
                        paths.setdefault((a, lib, name, size), obj)
        # An object is linked once: one found in several places is other code
        # that looks the same (a 32-byte call wrapper, say).
        places = defaultdict(set)
        for a, lib, name, size in found:
            places[(lib, name, size)].add(a)
        found = {k: v for k, v in found.items() if len(places[k[1:]]) == 1}
        found = {k: v for k, v in found.items() if k[1] not in COPIES}
        # Keep the largest object at each place; drop ones inside another.
        keys = sorted(found, key=lambda k: (k[0], -k[3]))
        kept, end = [], 0
        for k in keys:
            if k[0] >= end or k[0] + k[3] > end:
                if k[0] < end:  # overlaps the previous one: keep the longer
                    continue
                kept.append(k)
                end = k[0] + k[3]
        covered = sum(k[3] for k in kept)
        print(f"== {target}: {len(kept)} objects, {covered:,} of {hi - lo:,} bytes")
        for a, lib, name, size in kept:
            print(f"{a:08X} {size:>6} {lib:<9} {name:<9} {' '.join(sorted(found[(a, lib, name, size)]))}")
        result[target] = [{"address": a, "lib": lib, "module": name, "size": size,
                           "versions": sorted(found[(a, lib, name, size)]),
                           "functions": functions(paths[(a, lib, name, size)], a)}
                          for a, lib, name, size in kept]
        parts = function_matches(objs, blob, lo, data, delta, known,
                                 [(k[0], k[0] + k[3]) for k in kept])
        nbytes = sum(p["size"] for p in parts)
        nfuncs = sum(len(p["functions"]) for p in parts)
        print(f"== {target}: functions of objects not found whole: {nfuncs} in {len(parts)} runs, "
              f"{nbytes:,} bytes")
        for p in parts:
            print(f"{p['address']:08X} {p['size']:>6} {p['lib']:<9} {p['module']:<9} "
                  f"+{p['slice'][0]:X} {' '.join(n for n, _ in p['functions'])}: "
                  f"{' '.join(p['versions'])}")
        result[target] += parts
    if out_json:
        Path(out_json).write_text(json.dumps(result, indent=1) + "\n")


if __name__ == "__main__":
    main()
