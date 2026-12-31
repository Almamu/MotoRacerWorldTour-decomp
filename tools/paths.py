"""Where a chunk's source and object live, and what the build says of them.

A chunk is one object of an executable, one source file: the game's code in
src/<target>/<chunk>.c(pp) (or .s, hand-written assembly), its pad layer's
modules src/<target>/input/<module>.c (the chunk input/<module>; those both
executables build from one source in src/common/input/), and each
PsyQ module, lib/psyq/src/<library>/<module>.c (or .s), the chunk
<library>/<module> (docs/libraries.md). The Makefile's
<target>_OBJECTS lists the objects in link order. The build is the original
byte for byte, so its ELF and link map (build/<target>.elf, .map) give the
original's addresses.
"""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Where C and C++ live: what the formatter, the renamer and the checks scan.
SOURCE_DIRS = ("src", "include", "lib")


def chunk_source(target, chunk, ext=None):
    """The source file of a chunk: the library's copy if there is one."""
    exts = (ext,) if ext else ("cpp", "c")
    for e in exts:
        for p in sorted((ROOT / "lib").glob(f"*/{target}/{chunk}.{e}")):
            return p
    if "/" in chunk:
        # A PsyQ module (<library>/<module>): the executable's, or the shared one
        for e in (ext,) if ext else ("c", "s"):
            for p in [*sorted((ROOT / "lib").glob(f"*/{target}/{chunk}.{e}")),
                      ROOT / "lib" / "psyq" / "src" / f"{chunk}.{e}"]:
                if p.exists():
                    return p
    for e in exts:
        p = ROOT / "src" / target / f"{chunk}.{e}"
        if p.exists() or ext:
            return p
    return ROOT / "src" / target / f"{chunk}.{exts[0]}"


def library_sources(target):
    """{chunk: source} of the chunks of target that live in lib/."""
    return {p.stem: p for p in sorted((ROOT / "lib").glob(f"*/{target}/*.c*"))
            if p.suffix in (".c", ".cpp")}


def chunk_object(target, chunk):
    """The object a chunk builds to, as the Makefile's list names it."""
    src = chunk_source(target, chunk)
    return f"build/{target}/{src.relative_to(ROOT).with_suffix('.o').as_posix()}"


def chunk_sources(target):
    """Every chunk source of target, src/ and lib/ (the PsyQ modules of its
    own among them)."""
    out = sorted((ROOT / "src" / target).glob("*.c*"))
    out += sorted((ROOT / "src" / target).glob("input/*.c"))
    out += sorted((ROOT / "src" / "common").glob("input/*.c"))
    modules = sorted(p for p in (ROOT / "lib").glob(f"*/{target}/*/*") if p.suffix in (".c", ".s"))
    return out + list(library_sources(target).values()) + modules


def chunk_name(target, src):
    """A chunk's name: its source's stem, input/<module> for the pad layer's
    (src/<target>/input/<module>.c), or <library>/<module> for a PsyQ
    module (lib/psyq/src/<library>/<module>.c)."""
    for base in [ROOT / "lib" / p.name / target for p in (ROOT / "lib").iterdir()] + [ROOT / "lib" / "psyq" / "src", ROOT / "src" / target, ROOT / "src" / "common"]:
        if src.is_relative_to(base):
            return src.relative_to(base).with_suffix("").as_posix()
    return src.stem


# A source file a source includes: a PsyQ module's shared C
# (lib/psyq/src/<library>/<module>.c, docs/libraries.md), or hand-written
# assembly (<module>.s).
MODULE_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+\.[cs])"', re.M)


def module_includes(src):
    """[(match, path)] of the modules (C or assembly) a source includes."""
    return [(m, (src.parent / m.group(1)).resolve()) for m in
            MODULE_INCLUDE_RE.finditer(src.read_text())]


def source_text(src):
    """A chunk's source with the C files it includes in their places (an
    assembly module's include stays as it is)."""
    text = src.read_text()
    for m, path in reversed(module_includes(src)):
        if path.suffix != ".c":
            continue
        text = text[:m.start()] + source_text(path) + text[m.end():]
    return text


def make_var(name):
    """A variable the Makefile sets with `NAME := ...` (lines continued with
    a backslash), $(BUILD) as build; None if it sets none."""
    m = re.search(rf"^{re.escape(name)}\s*:=((?:.*\\\n)*.*)$", (ROOT / "Makefile").read_text(), re.M)
    if not m:
        return None
    return " ".join(m.group(1).replace("\\\n", " ").split()).replace("$(BUILD)", "build")


def link_objects(target):
    """The objects a target links, in link order, for a target linked without
    a linker script (the Makefile's <target>_OBJECTS, docs/decomp.md
    "Linking"); None if the Makefile has no list for it."""
    v = make_var(f"{target}_OBJECTS")
    return v.split() if v is not None else None


def cross(tool):
    """A binutils tool: $CROSS, else Nix's or Debian/Ubuntu's prefix."""
    prefix = os.environ.get("CROSS")
    if not prefix:
        prefix = "mipsel-unknown-linux-gnu-" if shutil.which("mipsel-unknown-linux-gnu-" + tool) else "mipsel-linux-gnu-"
    return prefix + tool


def built(target, ext):
    """build/<target>.<ext> (elf, map, bin), or exit if it isn't built."""
    p = ROOT / "build" / f"{target}.{ext}"
    if not p.exists():
        sys.exit(f"{p.relative_to(ROOT)} is missing: run make first")
    return p


MAP_SECTION_RE = re.compile(r"^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S+\.o)$", re.M)


def map_sections(target, section=".text"):
    """{object: (address, size)} of one output section's input sections, as
    ld's link map (build/<target>.map) lays them out."""
    out = {}
    for m in MAP_SECTION_RE.finditer(built(target, "map").read_text()):
        if m.group(1) == section:
            out.setdefault(m.group(4), (int(m.group(2), 16), int(m.group(3), 16)))
    return out


# Objects the build writes the source of: build/<target>/<name>.o from the
# objects, by this tool (the constructor lists, docs/decomp.md).
GENERATED = {"ctors": ROOT / "tools" / "ctors.py"}


def object_source(target, obj):
    """The source an object of target's link list is built from (for one
    the build generates, the tool that writes it)."""
    rel = Path(obj).relative_to(f"build/{target}")
    if rel.parent == Path(".") and rel.stem in GENERATED:
        return GENERATED[rel.stem]
    stem = ROOT / rel.with_suffix("")
    for ext in (".cpp", ".c", ".s"):
        if stem.with_suffix(ext).exists():
            return stem.with_suffix(ext)
    return None


# Each executable as a file: where it is in your copy of the game, and the
# file offset of address 0 (LANGIMG.DAT's 16-byte header, SCES_030.37's
# 2 KB PS-X EXE header).
ORIGINALS = {
    "langimg": ("extracted/mr3dat/data/LANGIMG.DAT", -0x800117F0),
    "sces": ("extracted/disc/SCES_030.37", 0x800 - 0x80133334),
}


def build_matches(target):
    """Whether build/<target>.bin is the original (config/checksums.sha1)."""
    import hashlib
    p = ROOT / "build" / f"{target}.bin"
    if not p.exists():
        return False
    want = {l.split()[1]: l.split()[0] for l in (ROOT / "config" / "checksums.sha1").read_text().splitlines()}
    return hashlib.sha1(p.read_bytes()).hexdigest() == want.get(f"build/{target}.bin")


def original(target, vram, size):
    """The original's bytes at [vram, vram + size): your copy of the game in
    extracted/, or else build/<target>.bin while it matches the original."""
    path, delta = ORIGINALS[target]
    if (ROOT / path).exists():
        data = (ROOT / path).read_bytes()
    elif build_matches(target):
        data = (ROOT / "build" / f"{target}.bin").read_bytes()
    else:
        sys.exit(f"neither {path} nor a matching build/{target}.bin (make, with every file matching)")
    return data[vram + delta:vram + delta + size]


def find_function(name, target=None):
    """(target, chunk, address, size) of a function of the build (the
    original's address while the build matches): the first executable that
    has it, langimg's for a library function both have, unless target is
    given."""
    for t in (target,) if target else ORIGINALS:
        if not (ROOT / "build" / f"{t}.elf").exists():
            continue
        for a, (n, size) in functions(t).items():
            if n == name:
                for obj, (lo, osize) in map_sections(t).items():
                    if lo <= a < lo + osize:
                        src = object_source(t, obj)
                        return t, chunk_name(t, src) if src else Path(obj).stem, a, size
    sys.exit(f"{name}: no such function in build/*.elf (run make first)")


def functions(target):
    """{address: (name, size)} of the functions build/<target>.elf defines
    (an alternate entry point, of size 0, left out)."""
    res = subprocess.run([cross("readelf"), "-sW", str(built(target, "elf"))], capture_output=True,
                         text=True, check=True, env={**os.environ, "LC_ALL": "C"}).stdout
    funcs = {}
    for line in res.splitlines():
        p = line.split()
        if len(p) >= 8 and p[3] == "FUNC" and int(p[2], 0):
            funcs[int(p[1], 16)] = (p[7], int(p[2], 0))
    return funcs
