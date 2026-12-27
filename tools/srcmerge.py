#!/usr/bin/env python3
"""srcmerge.py: join chunk sources into one, as #100's file cuts need.

  srcmerge.py cut SRC FUNC          print the line where FUNC's definition (or the
                                    comment block right above it) starts
  srcmerge.py append DST SRC [A B]  append SRC's lines A..B (1-based, inclusive;
                                    default: all but its #includes) to DST after a
                                    marker line naming SRC; SRC's #includes are added
                                    to DST's; the lines are removed from SRC (the
                                    file is deleted when nothing but #includes and
                                    comments is left)
  srcmerge.py fix OBJ DST           compile OBJ (make) and, while cc1plus reports a
                                    declaration conflicting with an earlier one,
                                    give the later one a second name: renamed NAME_<chunk>
                                    in its marker's region, its declaration asm("NAME")
  srcmerge.py prune DST             drop each region's declarations nothing uses
Run from the repo root inside the devshell.
"""
import os, re, subprocess, sys

MARK = "/* ==== from "  # a region starts at a marker line


def rd(f):
    return open(f).read().split("\n")


def wr(f, L):
    while L and L[-1] == "":
        L.pop()
    open(f, "w").write("\n".join(L) + "\n")


def func_start(L, func):
    pat = re.compile(r"^[A-Za-z_][\w\s\*:&<>,]*\b" + re.escape(func) + r"\s*\(.*\)\s*(const\s*)?\{\s*$")
    for i, l in enumerate(L):
        if pat.match(l):
            j = i
            while j > 0 and (L[j - 1].startswith("//") or L[j - 1].startswith("/*") or L[j - 1].startswith(" *")):
                j -= 1
            return j
    raise SystemExit(f"{func}: no definition")


def cmd_cut(src, func):
    print(func_start(rd(src), func) + 1)


def cmd_append(dst, src, a=None, b=None):
    S = rd(src)
    D = rd(dst)
    inc_s = [l for l in S if l.startswith("#include")]
    if a is None:
        a = 1
        while a <= len(S) and (S[a - 1].startswith("#include") or S[a - 1] == ""):
            a += 1
        b = len(S)
    block = S[a - 1:b]
    rest = S[:a - 1] + S[b:]
    inc_d = [l for l in D if l.startswith("#include")]
    last = max(i for i, l in enumerate(D) if l.startswith("#include"))
    D = D[:last + 1] + [l for l in inc_s if l not in inc_d] + D[last + 1:]
    while D and D[-1] == "":
        D.pop()
    chunk = os.path.splitext(os.path.basename(src))[0]
    D += ["", f"{MARK}{chunk} ==== */", ""] + block
    wr(dst, D)
    left = [l for l in rest if l.strip() and not l.startswith(("#include", "//", "/*", " *"))]
    if left:
        wr(src, rest)
    else:
        os.remove(src)
        print(f"{src}: removed")


def regions(L):
    """[(start, end, suffix)]: 0-based, end exclusive; the first region is the file's own."""
    marks = [i for i, l in enumerate(L) if l.startswith(MARK)]
    out = []
    starts = [0] + marks
    for k, s in enumerate(starts):
        e = starts[k + 1] if k + 1 < len(starts) else len(L)
        suf = None
        if k:
            m = re.search(r"chunk_(\w+)", L[s])
            suf = m.group(1) if m else re.search(r"from (\w+)", L[s]).group(1)
        out.append((s, e, suf))
    return out


def alias(L, a, b, name, suf):
    new = f"{name}_{suf}"
    done = False
    for i in range(a, b):
        l = L[i]
        if not re.search(rf"\b{re.escape(name)}\b", l):
            continue
        l2 = re.sub(rf"\b{re.escape(name)}\b", new, l)
        if (not done and re.match(r"^\s*(extern\s+)?[A-Za-z_][\w\s\*&:<>,]*\b" + re.escape(new) + r"\b.*;\s*(//.*)?$", l2)
                and "asm" not in l2.split("//")[0] and "=" not in l2.split("//")[0] and "return" not in l2.split("//")[0] and not l2.startswith(" ")):
            code, sep, com = l2.partition("//")
            code = code.rstrip()
            l2 = code[:-1] + f' asm("{name}");' + ((" //" + com) if sep else "")
            done = True
        L[i] = l2
    return done


def region_of(L, line):
    for s, e, suf in regions(L):
        if s <= line - 1 < e:
            return s, e, suf


def defines(L, s, e, name):
    pat = re.compile(r"^[A-Za-z_][\w\s\*:&<>,]*\b" + re.escape(name) + r"\s*\(.*\)\s*\{\s*$")
    return any(pat.match(L[i]) for i in range(s, e))


def cmd_fix(obj, dst):
    for it in range(150):
        r = subprocess.run(["make", obj], capture_output=True, text=True)
        if r.returncode == 0:
            print("compiles")
            return
        err = r.stderr + r.stdout
        L = rd(dst)
        # a static inline defined again: renamed in the later region
        m = re.search(rf"^{re.escape(dst)}:(\d+): redefinition of `[^']*?(\w+)\s*\(", err, re.M)
        if m:
            line, name = int(m.group(1)), m.group(2)
            s, e, suf = region_of(L, line)
            if suf is None or not L[line - 1].startswith("static"):
                print(err[-2000:])
                raise SystemExit(f"{name}: redefined at {line}")
            for i in range(s, e):
                L[i] = re.sub(rf"\b{re.escape(name)}\b", f"{name}_{suf}", L[i])
            print(f"{name} -> {name}_{suf} (static)")
            wr(dst, L)
            continue
        m = re.search(rf"^{re.escape(dst)}:(\d+): (declaration of C function `[^']*?(\w+)\s*\(|conflicting types for `[^']*?(\w+)(\[\w*\])?'|declaration of `[^']*?(\w+)(\[\w*\])?' as)[^\n]*\n(\S+?):(\d+): previous", err, re.M)
        if not m:
            print(err[-3000:])
            raise SystemExit("no conflict to fix")
        line, name = int(m.group(1)), m.group(3) or m.group(4) or m.group(6)
        pfile, pline = m.group(8), int(m.group(9))
        s, e, suf = region_of(L, line)
        if defines(L, s, e, name) and pfile == dst:
            # the later region defines it: the earlier declaration gets the second name
            s, e, suf = region_of(L, pline)
            line = pline
            if suf is None:
                suf = "own"
        if suf is None:
            print(err[-2000:])
            raise SystemExit(f"{name} at {line}: in the file's own region")
        l = L[line - 1]
        mm = re.match(r"^(extern\s+[\w\s]+?)\s+(\*?\w+(?:\[\w*\])?(?:\s*,\s*\*?\w+(?:\[\w*\])?)+);(.*)$", l)
        if mm:
            ty, names, rest = mm.group(1), mm.group(2), mm.group(3)
            L[line - 1:line] = ([rest.strip()] if rest.strip() else []) + [f"{ty} {n.strip()};" for n in names.split(",")]
            wr(dst, L)
            continue
        if not alias(L, max(s, line - 1), e, name, suf) and not alias(L, s, e, name, suf):
            print(err[-2000:])
            raise SystemExit(f"{name}: no declaration to alias (line {line})")
        print(f"{name} -> {name}_{suf}")
        wr(dst, L)
    raise SystemExit("too many rounds")


def cmd_prune(dst):
    here = os.path.dirname(os.path.abspath(__file__))
    for s, e, suf in reversed(regions(rd(dst))):
        if suf is None:
            continue
        # the region's declarations: up to its first function definition
        L = rd(dst)
        stop = e
        for i in range(s, e):
            if re.match(r"^[A-Za-z_][\w\s\*:&<>,]*\(.*\)\s*(const\s*)?\{\s*$", L[i]) or L[i].startswith("static inline"):
                stop = i
                break
        subprocess.run([sys.executable, os.path.join(here, "srcprune.py"), dst, str(s + 1), str(stop)])


if __name__ == "__main__":
    c, *a = sys.argv[1:]
    if c == "cut":
        cmd_cut(*a)
    elif c == "append":
        cmd_append(a[0], a[1], *(int(x) for x in a[2:4])) if len(a) > 2 else cmd_append(a[0], a[1])
    elif c == "fix":
        cmd_fix(*a)
    elif c == "prune":
        cmd_prune(*a)
    else:
        print(__doc__)
