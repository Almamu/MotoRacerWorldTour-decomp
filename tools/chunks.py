#!/usr/bin/env python3
"""Decompilation progress by chunk, and the GitHub issues that track it.

The code of each executable is split into chunks, splat's c/cpp segments
(config/<target>.yaml; docs/decomp.md, "Chunks"), one source file each:
src/<target>/<name>.cpp (or .c) for the game's own code, each named after
the original file it holds (docs/source_files.md), and
lib/<library>/<target>/<chunk>.c(pp) for the libraries (docs/libraries.md).
A function is still to do while its source file has an INCLUDE_ASM for it;
one under `#else` of `#ifdef NON_MATCHING` has C that doesn't match yet.
The game's hand-written assembly (splat's hasm segments) is source too,
src/<target>/<name>.s, and its functions count as done.

The function list comes from build/<target>.elf, so build first (make).

  tools/chunks.py status [--all]          progress per chunk (--all: every chunk)
  tools/chunks.py badges DIR              the README's progress badges, as SVG (CI publishes
                                          them to the badges branch)
  tools/chunks.py report FILE             the progress report, in objdiff's report.json format
                                          (CI uploads it as the `eu_report` artifact)
  tools/chunks.py issues DIR              write each chunk's issue (title + body) to DIR
  tools/chunks.py issues DIR --create     ...and open them on GitHub (gh)
  tools/chunks.py sync [--dry-run]        tick done functions in the open chunk issues
  tools/chunks.py stamp TARGET            record the config splat's tracked outputs came from
                                          (make does it after splitting)
  tools/chunks.py check                   the tree's bookkeeping (needs no build): every
                                          INCLUDE_ASM/INCLUDE_RODATA has its .s, every .s under
                                          asm/*/nonmatchings/ is included, handwritten.txt agrees,
                                          every .s under src/ is a hasm segment's or included,
                                          no file has a path into this checkout, asm/ is
                                          up to date with config/, the Makefile links every chunk
  tools/chunks.py cleanup-issues DIR --naming N --headers N [--create]
                                          a blocked cleanup follow-up per game chunk
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import yaml

import paths

ROOT = Path(__file__).resolve().parent.parent


def cross(tool):
    """A binutils tool: $CROSS, else Nix's or Debian/Ubuntu's prefix."""
    prefix = os.environ.get("CROSS")
    if not prefix:
        prefix = "mipsel-unknown-linux-gnu-" if shutil.which("mipsel-unknown-linux-gnu-" + tool) else "mipsel-linux-gnu-"
    return prefix + tool


REPO = "Almamu/MotoRacerWorldTour-decomp"
URL = f"https://github.com/{REPO}"
LABEL = "decomp-chunk"

TARGETS = {
    "langimg": {
        "what": "`LANGIMG.DAT`, the game",
        "game": "the game's C++, GCC 2.95.2",
    },
    "sces": {
        "what": "`SCES_030.37`, the boot executable",
        "game": "the boot executable's C++, GCC 2.91.66",
    },
}
LIB_NOTE = (
    "PsyQ library code (libc, libcd, libgpu, ...), from the startup code on. "
    "**Don't decompile it by hand yet:** #97 is about naming it from the PsyQ "
    "signatures and linking the SDK's own objects or existing decompiled "
    "source instead."
)

# Decompiled (or hand-written assembly source, src/<target>/*.s), linked from
# Sony's own PsyQ object by make sdk, or Sony's disassembly of code written
# in assembly in the original (config/<target>/handwritten.txt).
DONE = ("done", "sdk", "asm")
INCLUDE_ASM_RE = re.compile(r'^\s*INCLUDE_ASM\(\s*"[^"]*"\s*,\s*([^\s)]+)\s*\)')
COMMENT_RE = re.compile(r"//.*?$|/\*.*?\*/", re.S | re.M)


# A code subsegment's type: its source's extension (hasm: hand-written assembly).
SOURCE_EXT = {"c": "c", "cpp": "cpp", "hasm": "s"}


def chunks(target):
    """[(name, ext, start vram, end vram)] of the code subsegments, in order:
    the C and C++ chunks and the hand-written assembly (ext "s")."""
    cfg = yaml.safe_load((ROOT / "config" / f"{target}.yaml").read_text())
    for seg in cfg["segments"]:
        if isinstance(seg, dict) and seg.get("type") == "code" and seg.get("name") == "main":  # not the header
            break
    base = seg["vram"] - seg["start"]
    subs = []
    for s in seg["subsegments"]:
        start, kind, name = (s["start"], s["type"], s["name"]) if isinstance(s, dict) else s[:3]
        subs.append((start + base, kind, name))
    out = []
    for i, (start, kind, name) in enumerate(subs):
        if kind in SOURCE_EXT:
            out.append((name, SOURCE_EXT[kind], start, subs[i + 1][0]))
    return out


def segment_names(target):
    """The names of the code segment's subsegments (code and data)."""
    cfg = yaml.safe_load((ROOT / "config" / f"{target}.yaml").read_text())
    seg = next(s for s in cfg["segments"]
               if isinstance(s, dict) and s.get("type") == "code" and s.get("name") == "main")
    return {s["name"] if isinstance(s, dict) else s[2] for s in seg["subsegments"]}


def functions(target):
    """{vram: (name, size)} of the functions in build/<target>.elf."""
    elf = ROOT / "build" / f"{target}.elf"
    if not elf.exists():
        sys.exit(f"{elf} is missing: run make first")
    res = subprocess.run(
        [cross("readelf"), "-sW", str(elf)],
        capture_output=True, text=True, check=True, env={**os.environ, "LC_ALL": "C"},
    ).stdout
    funcs = {}
    for line in res.splitlines():
        p = line.split()
        # Size 0: an alternate entry point inside another function.
        if len(p) >= 8 and p[3] == "FUNC" and int(p[2], 0):
            funcs[int(p[1], 16)] = (p[7], int(p[2], 0))
    return funcs


def remaining(path):
    """(todo, parked): names still INCLUDE_ASM'd in a source file; parked
    ones have non-matching C under #ifdef NON_MATCHING."""
    todo, parked = set(), set()
    stack = []  # one entry per #if: True while in the #else of NON_MATCHING
    text = COMMENT_RE.sub("", paths.source_text(path))
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("#if"):
            stack.append(s in ("#ifdef NON_MATCHING", "#if NON_MATCHING") and "nm")
        elif s.startswith("#else") and stack:
            stack[-1] = "else" if stack[-1] == "nm" else stack[-1]
        elif s.startswith("#endif") and stack:
            stack.pop()
        m = INCLUDE_ASM_RE.match(line)
        if m:
            (parked if "else" in stack else todo).add(m.group(1))
    return todo, parked


def handwritten(target):
    """Functions of the disassembly (asm/) written in assembly in the
    original (config/<target>/handwritten.txt, Sony's): they stay asm and
    count as done."""
    p = ROOT / "config" / target / "handwritten.txt"
    if not p.exists():
        return set()
    return {l.split("#")[0].strip() for l in p.read_text().splitlines()} - {""}


def sdk_functions(target):
    """Functions that a verified make sdk links from Sony's own objects."""
    p = ROOT / "build" / "sdk" / f"{target}.sdk_functions.txt"
    return set(p.read_text().split()) if p.exists() else set()


def survey(target):
    funcs = functions(target)
    sdk = sdk_functions(target)
    hand = handwritten(target)
    out = []
    for name, ext, lo, hi in chunks(target):
        src = paths.chunk_source(target, name, ext)
        todo, parked = remaining(src)
        fs = [(a,) + funcs[a] for a in sorted(funcs) if lo <= a < hi]
        out.append({
            "target": target, "name": name, "ext": ext, "lo": lo, "hi": hi,
            "lib": name.startswith("lib_"), "src": src.relative_to(ROOT).as_posix(),
            "funcs": [
                {"addr": a, "name": n, "size": sz,
                 "state": "parked" if n in parked else "sdk" if n in sdk
                          else "asm" if n in hand else "todo" if n in todo else "done"}
                for a, n, sz in fs
            ],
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
            parked = [f for f in c["funcs"] if f["state"] == "parked"]
            if args.all or done or parked:
                b = sum(f["size"] for f in c["funcs"])
                bd = sum(f["size"] for f in done)
                extra = f", {len(parked)} parked" if parked else ""
                print(f"  {c['name']:<9} {c['lo']:08X}-{c['hi']:08X} "
                      f"{len(done):>3}/{len(c['funcs']):<3} functions "
                      f"{100 * bd / b:6.2f}%{extra}")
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
    or hand-written asm). Non-matching: that plus the parked functions,
    whose C builds with NON_MATCHING=1. Both by bytes, both executables."""
    funcs = [f for t in TARGETS for c in survey(t) for f in c["funcs"]]
    total = sum(f["size"] for f in funcs)
    matching = sum(f["size"] for f in funcs if f["state"] in DONE)
    parked = sum(f["size"] for f in funcs if f["state"] == "parked")
    out = Path(args.dir)
    out.mkdir(parents=True, exist_ok=True)
    for name, label, done in (("matching", "matching", matching),
                              ("nonmatching", "non-matching", matching + parked)):
        pct = 100 * done / total
        (out / f"{name}.svg").write_text(badge(label, f"{pct:.2f}%", pct))
        print(f"{label}: {pct:.2f}% ({done:,}/{total:,} bytes)")


# objdiff's report format (objdiff-core/protos/report.proto, version 2), as
# objdiff writes it: snake_case names, 64-bit numbers as strings, addresses
# as hex strings, zero values left out.
REPORT_VERSION = 2


def pct(part, whole):
    return 100 * part / whole if whole else 0.0


def nonzero(d):
    return {k: v for k, v in d.items() if v not in (0, 0.0, "0", None, [], {})}


def similarity(have, want):
    """How much of a function's compiled code is the original's, in percent:
    the instructions in common once the two are aligned (difflib), over the
    longer of the two, so an extra or missing instruction costs one, not
    everything after it. Where a side has a relocation, only the opcode and
    registers count, as in tools/try_func.py."""
    import difflib

    import rabbitizer

    def key(word, reloc):
        if not reloc:
            return word
        return word & (0xFC000000 if rabbitizer.Instruction(word).isJType() else 0xFFFF0000)

    a = [key(w, r) for w, r in have]
    b = [key(w, r) for w, r, _ in want]
    if not a or not b:
        return 0.0
    common = sum(m.size for m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks())
    return 100 * common / max(len(a), len(b))


def measure_parked(rows):
    """{name: similarity} of the parked functions of a target's chunks: each
    chunk with any is compiled with -DNON_MATCHING into a scratch object (the
    Makefile's own command, as tools/try_func.py does) and each parked
    function compared with its .s file. One that doesn't build counts 0."""
    import tempfile

    import try_func

    out = {}
    for c in rows:
        parked = [f for f in c["funcs"] if f["state"] == "parked"]
        if not parked:
            continue
        with tempfile.TemporaryDirectory() as d:
            obj = Path(d) / "out.o"
            cmd = try_func.compile_cmd(c["target"], ROOT / c["src"], obj, ["NON_MATCHING"])
            r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], cwd=ROOT, capture_output=True, text=True)
            for f in parked:
                asm = ROOT / "asm" / c["target"] / "nonmatchings" / c["name"] / f"{f['name']}.s"
                try:
                    have = try_func.object_words(obj, f["name"]) if r.returncode == 0 and obj.exists() else []
                except SystemExit:
                    have = []
                out[f["name"]] = similarity(have, try_func.target_words(asm)) if asm.exists() else 0.0
    return out


def fuzzy(f):
    """A function's match percent: 100 matched, its measured similarity
    parked (cmd_report sets f["fuzzy"]), 0 still asm."""
    return 100.0 if f["state"] in DONE else f.get("fuzzy", 0.0)


def report_measures(units):
    """objdiff's Measures for [(funcs, complete)]: matched as for the badges
    (C that matches, Sony's objects, hand-written asm), the fuzzy match
    weighted by size with the parked functions at their similarity. A unit is
    complete when all its functions are."""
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
    <target> and <target>_game or <target>_lib, the parked functions at their
    measured similarity (measure_parked). CI uploads it as the
    `eu_report` artifact, where progress sites (decompilati.onl) read it."""
    units, cats = [], {}
    surveys = {t: survey(t) for t in TARGETS}
    for target, info in TARGETS.items():
        scores = measure_parked(surveys[target])
        for c in surveys[target]:
            for f in c["funcs"]:
                if f["name"] in scores:
                    f["fuzzy"] = scores[f["name"]]
    for target, info in TARGETS.items():
        for c in surveys[target]:
            if not c["funcs"]:
                continue
            done = all(f["state"] in DONE for f in c["funcs"])
            kind = "lib" if c["lib"] else "game"
            ids = [target, f"{target}_{kind}"]
            for i, name in zip(ids, (re.sub(r"`", "", info["what"]),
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


def issue_title(c):
    kind = "library code, " if c["lib"] else ""
    return (f"Decompile {c['target']} {c['name']} "
            f"({kind}{c['lo']:#010x}-{c['hi']:#010x}, {len(c['funcs'])} functions)")


def issue_body(c):
    t = TARGETS[c["target"]]
    size = (c["hi"] - c["lo"]) / 1024
    lines = [
        f"Chunk `{c['name']}` of {t['what']}: {size:.1f} KB of code at "
        f"`{c['lo']:#010x}`-`{c['hi']:#010x}`.",
        "",
        f"- **Source:** [`{c['src']}`]({URL}/blob/main/{c['src']})",
        f"- **Asm:** `asm/{c['target']}/nonmatchings/{c['name']}/`",
        f"- **Code:** {LIB_NOTE if c['lib'] else t['game'] + ' (docs/decomp.md)'}",
        "",
        f"**Claiming:** comment saying you're taking the whole chunk, or which "
        f"functions. Taking the whole chunk is preferred; a few functions is "
        f"fine too. See [CONTRIBUTING.md]({URL}/blob/main/CONTRIBUTING.md#claiming-work). "
        f"A box is ticked once its function matches (`tools/chunks.py sync`).",
        "",
        f"**Functions ({len(c['funcs'])}):**",
        "",
    ]
    for f in c["funcs"]:
        box = "x" if f["state"] in DONE else " "
        note = {"parked": " (parked: C doesn't match yet)",
                "sdk": " (Sony's object, `make sdk`)",
                "asm": " (hand-written assembly, stays asm)"}.get(f["state"], "")
        lines.append(f"- [{box}] `{f['name']}` `{f['addr']:08X}` {f['size']:#x} bytes{note}")
    lines += [
        "",
        "---",
        "*Generated by `tools/chunks.py` from the source tree. Close the issue "
        "when every box is ticked.*",
        "",
    ]
    return "\n".join(lines)


def labels_for(c):
    return [LABEL, c["target"]] + (["library"] if c["lib"] else [])


def gh(*args, **kw):
    return subprocess.run(["gh", *args, "--repo", REPO], check=True, text=True,
                          capture_output=True, **kw).stdout


def cmd_issues(args):
    out = Path(args.dir)
    out.mkdir(parents=True, exist_ok=True)
    existing = set()
    if args.create:
        existing = {i["title"].split(" (")[0] for i in json.loads(
            gh("issue", "list", "--label", LABEL, "--state", "all",
               "--limit", "1000", "--json", "title"))}
    for target in TARGETS:
        for c in survey(target):
            if all(f["state"] in DONE for f in c["funcs"]):
                continue
            title, body = issue_title(c), issue_body(c)
            stem = f"{c['target']}_{c['name']}"
            (out / f"{stem}.title").write_text(title + "\n")
            (out / f"{stem}.md").write_text(body)
            if args.create:
                if title.split(" (")[0] in existing:
                    print(f"exists: {title}")
                    continue
                labels = ",".join(labels_for(c))
                url = gh("issue", "create", "--title", title,
                         "--body-file", str(out / f"{stem}.md"), "--label", labels).strip()
                print(f"{url} {title}")


def cmd_sync(args):
    issues = json.loads(gh("issue", "list", "--label", LABEL, "--state", "open",
                           "--limit", "1000", "--json", "number,title,body"))
    by_title = {i["title"].split(" (")[0]: i for i in issues}
    for target in TARGETS:
        for c in survey(target):
            i = by_title.get(issue_title(c).split(" (")[0])
            if not i:
                continue
            title, body = issue_title(c), issue_body(c)
            if body.strip() == i["body"].strip() and title == i["title"]:
                continue
            print(f"#{i['number']} {c['target']} {c['name']}: updated")
            if not args.dry_run:
                gh("issue", "edit", str(i["number"]), "--title", title,
                   "--body-file", "-", input=body)


CLEANUP_LABELS = ["cleanup", "blocked"]


def cleanup_title(c, n):
    return f"Cleanup follow-up for #{n}: {c['target']} {c['name']}"


def cleanup_body(c, n, naming, headers):
    lines = [
        f"**Blocked by #{n}: don't start until every function there is "
        f"decompiled or parked.** This is a placeholder created alongside #{n} "
        f"so the cleanup of `{c['src']}` isn't forgotten; there's nothing to "
        f"clean until its C exists. Remove the `blocked` label when #{n} closes.",
        "",
        "Then go through the chunk's code, keeping both executables "
        "byte-identical (`make` from clean, both `OK`):",
        "",
        f"- **Names** (#{naming}): replace placeholders whose meaning is now "
        "clear: `func_XXXXXXXX` functions (C++ ones become methods of their "
        "class, under their GCC 2.95 mangled name in `symbol_addrs.txt`), "
        "`D_XXXXXXXX` globals, `m_XX` fields, placeholder class names. An "
        "honest placeholder is better than a guess.",
        f"- **Classes and headers** (#{headers}): classes and declarations "
        "go in `include/<target>/` headers, one per class or subsystem; the "
        "chunk file declares nothing itself.",
        "- **Raw offsets**: `*(s32 *)((u8 *)p + 0x10)`-style accesses become "
        "fields of the right struct or class, reusing one that exists.",
        "- **Matching workarounds** are often load-bearing: change one only "
        "if the rebuild shows the same bytes; otherwise leave it with a "
        "one-line comment saying why.",
        "",
        f"**Functions from #{n} to check ({len(c['funcs'])}):**",
        "",
    ]
    lines += [f"- [ ] `{f['name']}`" for f in c["funcs"]]
    lines += [
        "",
        "---",
        "*Generated by `tools/chunks.py cleanup-issues`. The names above are "
        "a snapshot; renamed functions keep their address order.*",
        "",
    ]
    return "\n".join(lines)


def cmd_cleanup_issues(args):
    """One blocked cleanup follow-up per chunk of the executables' own code
    (the libraries are handled by their own issue)."""
    chunk_issues = {i["title"].split(" (")[0]: i["number"] for i in json.loads(
        gh("issue", "list", "--label", LABEL, "--state", "all",
           "--limit", "1000", "--json", "number,title"))}
    existing = {i["title"] for i in json.loads(
        gh("issue", "list", "--label", "cleanup", "--state", "all",
           "--limit", "1000", "--json", "title"))}
    out = Path(args.dir)
    out.mkdir(parents=True, exist_ok=True)
    for target in TARGETS:
        for c in survey(target):
            if c["lib"]:
                continue
            n = chunk_issues.get(issue_title(c).split(" (")[0])
            if n is None:
                print(f"no chunk issue for {target} {c['name']}", file=sys.stderr)
                continue
            title = cleanup_title(c, n)
            stem = f"cleanup_{target}_{c['name']}"
            (out / f"{stem}.md").write_text(cleanup_body(c, n, args.naming, args.headers))
            if not args.create:
                continue
            if title in existing:
                print(f"exists: {title}")
                continue
            url = gh("issue", "create", "--title", title, "--body-file",
                     str(out / f"{stem}.md"), "--label",
                     ",".join(CLEANUP_LABELS + [target])).strip()
            print(f"{url} {title}")


INCLUDE_RE = re.compile(r'^\s*INCLUDE_(?:ASM|RODATA)\(\s*"([^"]*)"\s*,\s*([^\s)]+)\s*\)', re.M)


def config_hash(target):
    """What splat's outputs depend on: the target's config and symbols."""
    h = hashlib.sha256()
    for p in (ROOT / "config" / f"{target}.yaml", ROOT / "config" / target / "symbol_addrs.txt"):
        h.update(p.read_bytes())
    return h.hexdigest()


def stamp_path(target):
    return ROOT / "asm" / f"{target}.stamp"


def cmd_stamp(args):
    stamp_path(args.target).write_text(config_hash(args.target) + "\n")


def cmd_check(args):
    errors = []
    for target in TARGETS:
        included = set()
        for src in paths.chunk_sources(target):
            for m in INCLUDE_RE.finditer(COMMENT_RE.sub("", paths.source_text(src))):
                path = ROOT / m.group(1) / f"{m.group(2)}.s"
                included.add(path)
                if not path.exists():
                    errors.append(f"{src.relative_to(ROOT)}: {m.group(2)}: "
                                  f"{path.relative_to(ROOT)} is missing")
        for path in sorted((ROOT / "asm" / target / "nonmatchings").rglob("*.s")):
            if path not in included:
                errors.append(f"{path.relative_to(ROOT)}: no INCLUDE_ASM includes it "
                              "(delete it once its function is decompiled)")
        names = {p.stem for p in included}
        for name in sorted(handwritten(target)):
            if name not in names:
                errors.append(f"config/{target}/handwritten.txt: {name} has no INCLUDE_ASM")
        # The hand-written assembly: each hasm segment's source, and every .s
        # in src/ one, a segment's data alone (the constructor lists' .rodata)
        # or assembled in a C source's place (.include).
        hasm = {paths.chunk_source(target, c[0], "s") for c in chunks(target) if c[1] == "s"}
        for path in sorted(hasm):
            if not path.exists():
                errors.append(f"config/{target}.yaml: {path.relative_to(ROOT)} is missing")
        names = segment_names(target)
        texts = [paths.source_text(src) for src in paths.chunk_sources(target)]
        for path in sorted((ROOT / "src" / target).glob("*.s")):
            rel = path.relative_to(ROOT).as_posix()
            if (path not in hasm and path.stem not in names
                    and not any(f'.include \\"{rel}\\"' in t for t in texts)):
                errors.append(f"{rel}: neither a segment of config/{target}.yaml "
                              "nor included by a source")
    for target in TARGETS:
        # The Makefile's list (<target>_OBJECTS) has every chunk's object, in
        # the config's order.
        objects = paths.link_objects(target) or []
        at = [objects.index(o) if o in objects else None
              for o in (paths.chunk_object(target, c[0]) for c in chunks(target))]
        for (chunk, *_), i in zip(chunks(target), at):
            if i is None:
                errors.append(f"Makefile: {target}_OBJECTS doesn't link {chunk} "
                              f"({paths.chunk_object(target, chunk)})")
        found = [i for i in at if i is not None]
        if found != sorted(found):
            errors.append(f"Makefile: {target}_OBJECTS doesn't list the chunks in "
                          f"config/{target}.yaml's order")
        for chunk, src in paths.library_sources(target).items():
            rel = src.relative_to(ROOT)
            for ext in ("c", "cpp"):
                dup = ROOT / "src" / target / f"{chunk}.{ext}"
                if dup.exists():
                    errors.append(f"{dup.relative_to(ROOT)}: {chunk} lives in {rel}")
    for target in TARGETS:
        st = stamp_path(target)
        if not st.exists() or st.read_text().strip() != config_hash(target):
            errors.append(f"{st.relative_to(ROOT)}: config/{target}.yaml or its symbol_addrs.txt "
                          "changed since the last split: run `make split` with the game in "
                          "extracted/ and commit asm/")
    # Paths into one machine's checkout (a tool run with an absolute path
    # writes them) break the build everywhere else.
    for d in paths.SOURCE_DIRS + ("config", "asm"):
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
    p = sub.add_parser("issues")
    p.add_argument("dir")
    p.add_argument("--create", action="store_true")
    p = sub.add_parser("sync")
    p.add_argument("--dry-run", action="store_true")
    sub.add_parser("check")
    p = sub.add_parser("badges")
    p.add_argument("dir")
    p = sub.add_parser("report")
    p.add_argument("file")
    p = sub.add_parser("stamp")
    p.add_argument("target", choices=sorted(TARGETS))
    p = sub.add_parser("cleanup-issues")
    p.add_argument("dir")
    p.add_argument("--naming", type=int, required=True, help="the naming tracking issue")
    p.add_argument("--headers", type=int, required=True, help="the headers issue")
    p.add_argument("--create", action="store_true")
    args = ap.parse_args()
    {"status": cmd_status, "badges": cmd_badges, "report": cmd_report, "issues": cmd_issues, "sync": cmd_sync, "check": cmd_check,
     "stamp": cmd_stamp,
     "cleanup-issues": cmd_cleanup_issues}[args.cmd](args)


if __name__ == "__main__":
    main()
