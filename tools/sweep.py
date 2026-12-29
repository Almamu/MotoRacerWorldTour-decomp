#!/usr/bin/env python3
"""Try many small rewrites of one function and list those that bring it
closer to the original (each compiled and compared as tools/try_func.py
does).

  tools/sweep.py swap NAME [FILE]       swap each two adjacent one-line statements
  tools/sweep.py dowhile NAME [FILE]    wrap each one-line statement in do { } while (0)
  tools/sweep.py split NAME [FILE]      x = a OP b;  ->  x = a; x OP= b;  (at the operator
                                        C applies last: x = y - 1 - w;  ->  x = y - 1; x -= w;)
  tools/sweep.py ret NAME [FILE]        call each callee as returning int if it's declared
                                        void, void if not (an asm-labelled alias)
  tools/sweep.py greedy NAME [FILE] --keep DIR
                                        dowhile, swap, split and ret in turn, each
                                        round keeping the best (in DIR/<file name>)
                                        until none is better [--rounds N]
  tools/sweep.py edits NAME [FILE] --spec SPEC.py
                                        the variants SPEC.py lists:
                                        VARIANTS = {"name": [("old text", "new text"), ...]}
      [-j N] [--all] [--rank aligned|position] [--keep DIR] [-D DEFINE] [--gcc VERSION] [--cflags FLAGS]

NAME is parked (its C under #ifdef NON_MATCHING, compiled with it defined)
or in FILE, a scratch copy of its chunk named as the chunk. Each variant
is a copy of the file with one rewrite of NAME's definition; the ones
closer to the original than the file as it is are listed, best first
(--all: every one that compiles). Closer means fewer instructions differing
once the two are aligned (try_func.py --aligned: an extra or missing
instruction costs one, not everything after it), then fewer by position;
--rank position ranks by position alone, as before. --keep DIR writes the best to
DIR/<file name>, to compare with tools/try_func.py NAME DIR/<file name>.

Greedy keeps every kept rewrite blind: read each one it prints against the
original before keeping the result. A swap only moves code: check that the result means the same before
keeping it. Its dependency check is textual only: statements in a swap
that name what the other assigns aren't tried, but two that touch the same
memory through different names (a pointer and a global, two pointers, a
call's side effects) are, so a swap can change what the function does.
"""
import argparse
import os
import re
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import paths
import try_func
from permuter_setup import find_definition, strip_comments

SKIP = re.compile(r"(?:return|break|continue|goto|case|default|else|if|for|while|do|switch)\b|#|//|/\*|\}")


def body_lines(text, start, end):
    """(offset, line) of each line between start and end."""
    out = []
    pos = start
    for line in text[start:end].split("\n"):
        out.append((pos, line))
        pos += len(line) + 1
    return out


def simple(line):
    """Whether line is one whole statement ending in ;."""
    s = line.strip()
    return (s.endswith(";") and not SKIP.match(s) and "{" not in s and "}" not in s
            and s.count("(") == s.count(")"))


def written(line):
    """What a statement assigns, as text: the left of its =, or what it
    increments; for a declaration, its name."""
    s = line.strip().rstrip(";")
    m = re.match(r"(.+?)\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)", s)
    if m:
        lhs = m.group(1).strip()
    else:
        m = re.match(r"(?:\+\+|--)?\s*(.+?)\s*(?:\+\+|--)?$", s)
        lhs = m.group(1) if m and ("++" in s or "--" in s) else ""
    if re.match(r"[A-Za-z_][\w\s\*]*\s\**\w+$", lhs) and " " in lhs:
        lhs = re.split(r"[\s\*]+", lhs)[-1]  # a declaration
    return lhs


def depends(a, b):
    wa, wb = written(a), written(b)
    return any(w and re.search(r"(?<![\w.>])" + re.escape(w) + r"(?!\w)", other)
               for w, other in ((wa, b), (wb, a)))


def swaps(text, start, end):
    lines = body_lines(text, start, end)
    for (pa, a), (pb, b) in zip(lines, lines[1:]):
        if (simple(a) and simple(b) and len(a) - len(a.lstrip()) == len(b) - len(b.lstrip())
                and not depends(a, b)):
            yield (f"swap {a.strip()[:40]} / {b.strip()[:40]}",
                   text[:pa] + b + "\n" + a + text[pb + len(b):])


def dowhiles(text, start, end):
    for pos, line in body_lines(text, start, end):
        if simple(line):
            ind = line[:len(line) - len(line.lstrip())]
            yield (f"do-while {line.strip()[:60]}",
                   text[:pos] + f"{ind}do {{ {line.strip()} }} while (0);" + text[pos + len(line):])


SPLIT_RE = re.compile(r"^(\s+)((?:(?:unsigned|signed|int|short|long|char|u8|s8|u16|s16|u32|s32)\s+)*)"
                      r"(\w+) = ([^;=?]+);$", re.M)

# Binary operators split on, by C precedence (higher binds tighter).
PREC = {"*": 5, "/": 5, "%": 5, "+": 4, "-": 4, "<<": 3, ">>": 3, "&": 2, "^": 1, "|": 0}


def split_point(expr):
    """(a, op, b) with expr == (a) op (b) as C parses it: the last binary
    operator of the lowest precedence outside parentheses, since these all
    group left to right (x - 1 - w is (x - 1) - w, so x = x0 - 1; x -= w,
    never x = x0; x -= 1 - w). None for an expression with a comparison or
    logical operator, or nothing to split."""
    depth, best, i, prev = 0, None, 0, ""
    while i < len(expr):
        c = expr[i]
        two = expr[i:i + 2]
        if c in "([":
            depth += 1
        elif c in ")]":
            depth -= 1
        elif two in ("&&", "||", "<=", ">=", "!=", "==") or (c in "<>!" and two not in ("<<", ">>")):
            return None
        elif two in ("->", "++", "--"):
            i += 2
            prev = "x"
            continue
        elif depth == 0 and (two in ("<<", ">>") or c in PREC):
            op = two if two in ("<<", ">>") else c
            binary = prev and (prev.isalnum() or prev in "_)]")
            if binary and (best is None or PREC[op] <= PREC[best[1]]):
                best = (i, op)
            i += len(op)
            prev = ""
            continue
        if not c.isspace():
            prev = c
        i += 1
    if best is None:
        return None
    a, b = expr[:best[0]].strip(), expr[best[0] + len(best[1]):].strip()
    return (a, best[1], b) if a and b else None


def splits(text, start, end):
    for m in SPLIT_RE.finditer(text, start, end):
        ind, ty, x, expr = m.groups()
        if expr.count("(") != expr.count(")"):
            continue
        parts = split_point(expr)
        if not parts:
            continue
        a, op, b = parts
        new = f"{ind}{ty}{x} = {a};\n{ind}{x} {op}= {b};"
        yield f"split {m.group(0).strip()[:60]}", text[:m.start()] + new + text[m.end():]


def rets(text, start, end, clean):
    body = clean[clean.index("{", start):end]
    for c in sorted(set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", body))):
        decl = None
        for m in re.finditer(r"^\s*(?:extern\s+(?:\"C\"\s+)?)?([A-Za-z_][\w \*]*?)\b%s\s*\(([^;{]*?)\)\s*"
                             r"(?:(?:__asm__|asm)\s*\(\s*\"(\w+)\"\s*\))?\s*;" % re.escape(c),
                             clean[:start], re.M):
            decl = m
        if not decl:
            continue
        ret = decl.group(1).strip()
        new = "int" if ret == "void" else "void"
        alias = f"{c}__ret"
        line = f'{new} {alias}({decl.group(2)}) __asm__("{decl.group(3) or c}");\n'
        b = text.index("{", start)
        fn = text[b:end]
        fn = re.sub(r"\b%s\s*\(" % re.escape(c), alias + "(", fn)
        yield f"ret {c}: {ret} -> {new}", text[:start] + line + text[start:b] + fn + text[end:]


def edits(text, start, end, spec):
    ns = {}
    exec(Path(spec).read_text(), ns)
    variants = ns["VARIANTS"]
    for name, reps in (variants.items() if isinstance(variants, dict) else variants):
        t = text
        for old, new in reps:
            if old not in t:
                print(f"{name}: not in the file: {old[:60]!r}", file=sys.stderr)
                break
            t = t.replace(old, new, 1)
        else:
            yield name, t


def variants_of(mode, text, name, spec):
    """(label, text) of each variant of name's definition in text."""
    clean = strip_comments(text)
    where = find_definition(clean, name)
    if where is None:
        return None
    start, brace, end = where
    if mode == "swap":
        return list(swaps(text, brace + 1, end - 1))
    if mode == "dowhile":
        return list(dowhiles(text, brace + 1, end - 1))
    if mode == "split":
        return list(splits(text, brace + 1, end - 1))
    if mode == "ret":
        return list(rets(text, start, end, clean))
    return list(edits(text, start, end, spec))


GREEDY_MODES = ["dowhile", "swap", "split", "ret"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("mode", choices=["swap", "dowhile", "split", "ret", "edits", "greedy"])
    ap.add_argument("name")
    ap.add_argument("file", nargs="?")
    ap.add_argument("--spec", help="edits: the file of variants")
    ap.add_argument("-j", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--all", action="store_true", help="list every variant that compiles")
    ap.add_argument("--rank", choices=["aligned", "position"], default="aligned",
                    help="order by the aligned count, then position (default), or position alone")
    ap.add_argument("--keep", help="write the best variant to DIR/<file name>")
    ap.add_argument("--rounds", type=int, default=20, help="greedy: at most this many rounds")
    ap.add_argument("-D", dest="defines", action="append", default=[])
    ap.add_argument("--gcc")
    ap.add_argument("--cflags", default="")
    args = ap.parse_args()
    if args.mode == "edits" and not args.spec:
        ap.error("edits needs --spec")
    if args.mode == "greedy" and not args.keep:
        ap.error("greedy needs --keep")

    target, chunk, vram, size = try_func.find(args.name)
    src = Path(args.file).resolve() if args.file else paths.chunk_source(target, chunk)
    text = src.read_text()
    want = try_func.target_words(target, vram, size)
    defines = ["NON_MATCHING"] + args.defines

    def measure(have):
        """(rank key, position count, aligned count, shape)."""
        n, shape = try_func.score(have, want)
        a = try_func.aligned(have, want)
        return ((a, n) if args.rank == "aligned" else (n, shape)), n, a, shape

    def sweep(mode, text, base, quiet=False):
        """The variants of mode that compile, best first, and how many didn't."""
        variants = variants_of(mode, text, args.name, args.spec)
        if variants is None:
            sys.exit(f"{args.name}: no definition in {src.name} (still an INCLUDE_ASM?)")
        if not quiet:
            print(f"{args.name}: {base[1]} of {len(want)} instructions differ as it is "
                  f"({base[2]} aligned); {len(variants)} variant(s)", flush=True)
        with tempfile.TemporaryDirectory() as d:
            def run(job):
                k, (label, t) = job
                p = Path(d) / str(k) / src.name
                p.parent.mkdir()
                p.write_text(t)
                have, _ = try_func.build(args.name, target, p, defines, args.gcc, args.cflags)
                return label, t, (measure(have) if have else None)

            with ThreadPoolExecutor(args.j) as ex:
                results = list(ex.map(run, enumerate(variants)))
        done = sorted((r for r in results if r[2]), key=lambda r: r[2])
        return done, len(results) - len(done)

    def line(r, base):
        label, _, (_, n, a, shape) = r
        return f"{n:5} ({n - base[1]:+d}) {a:5} aligned ({a - base[2]:+d}) {shape:3} runs  {label}"

    have, err = try_func.build(args.name, target, src, defines, args.gcc, args.cflags)
    if have is None:
        sys.exit(err)
    base = measure(have)
    out = Path(args.keep) / src.name if args.keep else None

    if args.mode == "greedy":
        print(f"{args.name}: {base[1]} of {len(want)} instructions differ as it is "
              f"({base[2]} aligned)", flush=True)
        any_kept = False
        for rnd in range(1, args.rounds + 1):
            kept = False
            for mode in GREEDY_MODES:
                done, _ = sweep(mode, text, base, quiet=True)
                if done and done[0][2][0] < base[0]:
                    print(f"round {rnd} {mode}: " + line(done[0], base), flush=True)
                    text, base, kept, any_kept = done[0][1], done[0][2], True, True
                    out.parent.mkdir(parents=True, exist_ok=True)
                    out.write_text(text)
            if not kept:
                break
        print(f"{base[1]} differ ({base[2]} aligned)" + (f": {out}" if any_kept else ", none better"))
        return

    done, failed = sweep(args.mode, text, base)
    better = [r for r in done if r[2][0] < base[0]]
    for r in done if args.all else better:
        print(line(r, base))
    if failed:
        print(f"({failed} didn't compile)")
    if not better:
        print("none better")
    elif out:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(better[0][1])
        print(out)


if __name__ == "__main__":
    main()
