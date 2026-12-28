"""Where a chunk's source and object live.

A chunk (a splat c/cpp segment) is written in src/<target>/<chunk>.c(pp),
unless it belongs to a library: then it is lib/<library>/<target>/<chunk>.c(pp)
(docs/libraries.md). The Makefile's <target>_OBJECTS names the object.
"""
import re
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
    """Every chunk source of target, src/ and lib/."""
    out = sorted((ROOT / "src" / target).glob("*.c*"))
    return out + list(library_sources(target).values())


# A source file a chunk includes: a PsyQ module written in C
# (lib/psyq/<target>/<library>/<module>.c, docs/libraries.md), or in
# hand-written assembly (<module>.s), in place of its functions' INCLUDE_ASMs.
MODULE_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+\.[cs])"', re.M)


def module_includes(src):
    """[(match, path)] of the modules (C or assembly) a chunk source includes."""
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
