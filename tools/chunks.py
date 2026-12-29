#!/usr/bin/env python3
"""Decompilation progress by chunk, from the build.

A chunk is one object of an executable, one source file (tools/paths.py):
the Makefile's <target>_OBJECTS in link order, each with its .text in ld's
link map (build/<target>.map) and its functions in the ELF
(build/<target>.elf), so build first (make). Every function is C (or the
game's hand-written assembly, src/<target>/*.s) and matches; one that a
verified make sdk links from Sony's own object counts as Sony's.

  tools/chunks.py status [--all]   progress per chunk (--all: every chunk)
  tools/chunks.py badges DIR       the README's progress badges, as SVG (CI publishes
                                   them to the badges branch)
  tools/chunks.py report FILE      the progress report, in objdiff's report.json format
                                   (CI uploads it as the `eu_report` artifact)
  tools/chunks.py check            the tree's bookkeeping (needs no build): the Makefile
                                   links every source, once; no INCLUDE_ASM is left; no
                                   chunk is in both src/ and lib/; no file has a path
                                   into this checkout
"""
import argparse
import json
import re
import sys
from pathlib import Path

import paths

ROOT = Path(__file__).resolve().parent.parent

TARGETS = {
    "langimg": "`LANGIMG.DAT`, the game",
    "sces": "`SCES_030.37`, the boot executable",
}

# Decompiled (or hand-written assembly source, src/<target>/*.s), or linked
# from Sony's own PsyQ object by make sdk.
DONE = ("done", "sdk")


def chunks(target):
    """[(name, ext, start, end, source)] of the objects with code, in link
    order: each object's .text as the link map has it."""
    text = paths.map_sections(target)
    out = []
    for obj in paths.link_objects(target):
        src = paths.object_source(target, obj)
        lo, size = text.get(obj, (0, 0))
        if src and size:
            out.append((src.stem, src.suffix[1:], lo, lo + size, src))
    return out


def sdk_functions(target):
    """Functions that a verified make sdk links from Sony's own objects."""
    p = ROOT / "build" / "sdk" / f"{target}.sdk_functions.txt"
    return set(p.read_text().split()) if p.exists() else set()


def survey(target):
    funcs = paths.functions(target)
    sdk = sdk_functions(target)
    out = []
    for name, ext, lo, hi, src in chunks(target):
        fs = [(a,) + funcs[a] for a in sorted(funcs) if lo <= a < hi]
        out.append({
            "target": target, "name": name, "ext": ext, "lo": lo, "hi": hi,
            "lib": src.is_relative_to(ROOT / "lib" / "psyq"), "src": src.relative_to(ROOT).as_posix(),
            "funcs": [{"addr": a, "name": n, "size": sz, "state": "sdk" if n in sdk else "done"}
                      for a, n, sz in fs],
        })
    return out


def cmd_status(args):
    total = {"f": 0, "fd": 0, "b": 0, "bd": 0}
    for target in TARGETS:
        rows = survey(target)
        tf = sum(len(c["funcs"]) for c in rows)
        td = sum(1 for c in rows for f in c["funcs"] if f["state"] in DONE)
        tb = sum(f["size"] for c in rows for f in c["funcs"])
        tbd = sum(f["size"] for c in rows for f in c["funcs"] if f["state"] in DONE)
        print(f"{target}: {td}/{tf} functions, {tbd:,}/{tb:,} bytes ({100 * tbd / tb:.2f}%)")
        for c in rows:
            done = [f for f in c["funcs"] if f["state"] in DONE]
            if args.all or done:
                b = sum(f["size"] for f in c["funcs"])
                bd = sum(f["size"] for f in done)
                print(f"  {c['name']:<9} {c['lo']:08X}-{c['hi']:08X} "
                      f"{len(done):>3}/{len(c['funcs']):<3} functions "
                      f"{100 * bd / b if b else 100:6.2f}%")
        total["f"] += tf; total["fd"] += td; total["b"] += tb; total["bd"] += tbd
    print(f"total: {total['fd']}/{total['f']} functions, "
          f"{100 * total['bd'] / total['b']:.2f}% of the code")


# Shields.io's flat style, drawn here so the badges need no external service
# (the repository is private). Widths are Verdana 11px, roughly.
BADGE_COLORS = ((90, "#4c1"), (60, "#97ca00"), (40, "#a4a61d"), (20, "#dfb317"),
                (10, "#fe7d37"), (0, "#e05d44"))


def text_width(text):
    narrow, wide = "fijlrt.:,;!|' ()", "mwMW%@"
    return sum(4 if ch in narrow else 10 if ch in wide else 7 for ch in text) + 10


def badge(label, value, pct):
    color = next(c for limit, c in BADGE_COLORS if pct >= limit)
    lw, vw = text_width(label), text_width(value)
    w = lw + vw
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="20" role="img" aria-label="{label}: {value}">
<title>{label}: {value}</title>
<linearGradient id="s" x2="0" y2="100%"><stop offset="0" stop-color="#bbb" stop-opacity=".1"/><stop offset="1" stop-opacity=".1"/></linearGradient>
<clipPath id="r"><rect width="{w}" height="20" rx="3" fill="#fff"/></clipPath>
<g clip-path="url(#r)"><rect width="{lw}" height="20" fill="#555"/><rect x="{lw}" width="{vw}" height="20" fill="{color}"/><rect width="{w}" height="20" fill="url(#s)"/></g>
<g fill="#fff" text-anchor="middle" font-family="Verdana,Geneva,DejaVu Sans,sans-serif" font-size="11">
<text x="{lw / 2}" y="15" fill="#010101" fill-opacity=".3">{label}</text><text x="{lw / 2}" y="14">{label}</text>
<text x="{lw + vw / 2}" y="15" fill="#010101" fill-opacity=".3">{value}</text><text x="{lw + vw / 2}" y="14">{value}</text>
</g>
</svg>
"""


def cmd_badges(args):
    """Matching: the code that rebuilds byte for byte from C (or is Sony's
    or hand-written asm), by bytes, both executables. The README's second
    badge, non-matching (C that builds but doesn't match yet), is the same
    now that every function matches."""
    funcs = [f for t in TARGETS for c in survey(t) for f in c["funcs"]]
    total = sum(f["size"] for f in funcs)
    matching = sum(f["size"] for f in funcs if f["state"] in DONE)
    out = Path(args.dir)
    out.mkdir(parents=True, exist_ok=True)
    for name, label in (("matching", "matching"), ("nonmatching", "non-matching")):
        pct = 100 * matching / total
        (out / f"{name}.svg").write_text(badge(label, f"{pct:.2f}%", pct))
        print(f"{label}: {pct:.2f}% ({matching:,}/{total:,} bytes)")


# objdiff's report format (objdiff-core/protos/report.proto, version 2), as
# objdiff writes it: snake_case names, 64-bit numbers as strings, addresses
# as hex strings, zero values left out.
REPORT_VERSION = 2


def pct(part, whole):
    return 100 * part / whole if whole else 0.0


def nonzero(d):
    return {k: v for k, v in d.items() if v not in (0, 0.0, "0", None, [], {})}


def fuzzy(f):
    """A function's match percent."""
    return 100.0 if f["state"] in DONE else 0.0


def report_measures(units):
    """objdiff's Measures for [(funcs, complete)]: matched as for the badges
    (C that matches, Sony's objects, hand-written asm), the fuzzy match
    weighted by size. A unit is complete when all its functions are."""
    funcs = [f for fs, _ in units for f in fs]
    total = sum(f["size"] for f in funcs)
    matched = sum(f["size"] for f in funcs if f["state"] in DONE)
    nfunc = len(funcs)
    nmatched = sum(1 for f in funcs if f["state"] in DONE)
    complete = sum(f["size"] for fs, done in units if done for f in fs)
    ncomplete = sum(1 for _, done in units if done)
    return nonzero({
        "fuzzy_match_percent": pct(sum(f["size"] * fuzzy(f) / 100 for f in funcs), total),
        "total_code": str(total),
        "matched_code": str(matched),
        "matched_code_percent": pct(matched, total),
        "total_functions": nfunc,
        "matched_functions": nmatched,
        "matched_functions_percent": pct(nmatched, nfunc),
        "complete_code": str(complete),
        "complete_code_percent": pct(complete, total),
        "total_units": len(units),
        "complete_units": ncomplete,
    })


def cmd_report(args):
    """The progress report, in objdiff's report.json format (docs/decomp.md,
    "Progress"). One unit per chunk with its functions, in the categories
    <target> and <target>_game or <target>_lib. CI uploads it as the
    `eu_report` artifact, where progress sites (decompilati.onl) read it."""
    units, cats = [], {}
    surveys = {t: survey(t) for t in TARGETS}
    for target, what in TARGETS.items():
        for c in surveys[target]:
            if not c["funcs"]:
                continue
            done = all(f["state"] in DONE for f in c["funcs"])
            kind = "lib" if c["lib"] else "game"
            ids = [target, f"{target}_{kind}"]
            for i, name in zip(ids, (re.sub(r"`", "", what),
                                     f"{target}: {'PsyQ libraries' if c['lib'] else 'own code'}")):
                cats.setdefault(i, {"name": name, "units": []})["units"].append((c["funcs"], done))
            size = sum(f["size"] for f in c["funcs"])
            units.append(nonzero({
                "name": f"{target}/{c['name']}",
                "measures": report_measures([(c["funcs"], done)]),
                "sections": [nonzero({
                    "name": ".text",
                    "size": str(size),
                    "fuzzy_match_percent": pct(sum(f["size"] * fuzzy(f) / 100 for f in c["funcs"]), size),
                    "metadata": {"virtual_address": hex(c["lo"])},
                })],
                "functions": [nonzero({
                    "name": f["name"],
                    "size": str(f["size"]),
                    "fuzzy_match_percent": fuzzy(f),
                    "address": hex(f["addr"] - c["lo"]),
                    "metadata": {"virtual_address": hex(f["addr"])},
                }) for f in c["funcs"]],
                "metadata": nonzero({
                    "complete": done,
                    "module_name": target,
                    "source_path": c["src"],
                    "progress_categories": ids,
                }),
            }))
    all_units = [(c["funcs"], all(f["state"] in DONE for f in c["funcs"]))
                 for t in TARGETS for c in surveys[t] if c["funcs"]]
    report = {
        "measures": report_measures(all_units),
        "units": units,
        "version": REPORT_VERSION,
        "categories": [{"id": i, "name": v["name"], "measures": report_measures(v["units"])}
                       for i, v in cats.items()],
    }
    out = Path(args.file)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=1) + "\n")
    m = report["measures"]
    print(f"{int(m['matched_code']):,}/{int(m['total_code']):,} bytes "
          f"({m['matched_code_percent']:.2f}%, fuzzy {m['fuzzy_match_percent']:.2f}%), "
          f"{m['matched_functions']}/{m['total_functions']} functions, "
          f"{m.get('complete_units', 0)}/{m['total_units']} chunks complete")


INCLUDE_ASM_RE = re.compile(r"^\s*INCLUDE_(?:ASM|RODATA)\(", re.M)
COMMENT_RE = re.compile(r"//.*?$|/\*.*?\*/", re.S | re.M)


def cmd_check(args):
    errors = []
    for target in TARGETS:
        objects = paths.link_objects(target) or []
        if not objects:
            errors.append(f"Makefile: no {target}_OBJECTS")
        for i, obj in enumerate(objects):
            if obj in objects[:i]:
                errors.append(f"Makefile: {target}_OBJECTS links {obj} twice")
            if paths.object_source(target, obj) is None:
                errors.append(f"Makefile: {target}_OBJECTS links {obj}, which has no source")
        linked = {paths.object_source(target, o) for o in objects}
        sources = paths.chunk_sources(target)
        texts = [paths.source_text(src) for src in sources]
        # Every source of the executable is linked: each chunk, and each
        # hand-written .s in src/ unless a C source assembles it in its place
        # (.include).
        for src in sources + sorted((ROOT / "src" / target).glob("*.s")):
            rel = src.relative_to(ROOT).as_posix()
            if src not in linked and not any(f'.include \\"{rel}\\"' in t for t in texts):
                errors.append(f"{rel}: not linked (the Makefile's {target}_OBJECTS)")
        for src, text in zip(sources, texts):
            if INCLUDE_ASM_RE.search(COMMENT_RE.sub("", text)):
                errors.append(f"{src.relative_to(ROOT)}: an INCLUDE_ASM, but there's no disassembly")
        for chunk, src in paths.library_sources(target).items():
            rel = src.relative_to(ROOT)
            for ext in ("c", "cpp"):
                dup = ROOT / "src" / target / f"{chunk}.{ext}"
                if dup.exists():
                    errors.append(f"{dup.relative_to(ROOT)}: {chunk} lives in {rel}")
    # Paths into one machine's checkout (a tool run with an absolute path
    # writes them) break the build everywhere else.
    for d in paths.SOURCE_DIRS + ("config",):
        for path in sorted((ROOT / d).rglob("*")):
            if path.is_file() and str(ROOT) in path.read_text(errors="ignore"):
                errors.append(f"{path.relative_to(ROOT)}: contains the path {ROOT}")
    for e in errors:
        print(e)
    if errors:
        sys.exit(f"{len(errors)} problem(s)")
    print("ok")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("status")
    p.add_argument("--all", action="store_true")
    sub.add_parser("check")
    p = sub.add_parser("badges")
    p.add_argument("dir")
    p = sub.add_parser("report")
    p.add_argument("file")
    args = ap.parse_args()
    {"status": cmd_status, "badges": cmd_badges, "report": cmd_report, "check": cmd_check}[args.cmd](args)


if __name__ == "__main__":
    main()
