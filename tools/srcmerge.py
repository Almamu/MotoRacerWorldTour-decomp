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
                                    in its marker's region (in code only: not in an
                                    asm("...") label, a string or a comment), its
                                    declaration asm("NAME") (one wrapped over lines
                                    too; a line declaring several names is first
                                    split, one name a line)
  srcmerge.py prune DST             drop each region's declarations nothing uses
  srcmerge.py selftest              check the renaming on examples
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


def segments(line, state):
    """The line cut into (is_code, text) pieces: string and character literals
    and comments aren't code. state["block"]: inside a /* */ comment, carried
    from line to line."""
    out, code, i, n = [], "", 0, len(line)

    def flush():
        nonlocal code
        if code:
            out.append((True, code))
            code = ""

    while i < n:
        if state["block"]:
            j = line.find("*/", i)
            j = n if j < 0 else j + 2
            out.append((False, line[i:j]))
            state["block"] = j == n and not line.endswith("*/")
            i = j
            continue
        if line.startswith("//", i):
            flush()
            out.append((False, line[i:]))
            break
        if line.startswith("/*", i):
            flush()
            state["block"] = True
            j = line.find("*/", i + 2)
            if j >= 0:
                out.append((False, line[i:j + 2]))
                state["block"] = False
                i = j + 2
            else:
                out.append((False, line[i:]))
                i = n
            continue
        c = line[i]
        if c in "\"'":
            flush()
            j = i + 1
            while j < n and line[j] != c:
                j += 2 if line[j] == "\\" else 1
            out.append((False, line[i:j + 1]))
            i = j + 1
            continue
        code += c
        i += 1
    flush()
    return out


def code_of(line, state=None):
    """The line's code, its literals and comments blanked out."""
    st = dict(state or {"block": False})
    return "".join(t if c else " " * len(t) for c, t in segments(line, st))


def rename(line, name, new, state):
    """name renamed new in the line's code only (not in an asm("...") label, a
    string or a comment)."""
    pat = re.compile(rf"\b{re.escape(name)}\b")
    return "".join(pat.sub(new, t) if c else t for c, t in segments(line, state))


def block_state(L, a):
    """Whether line a starts inside a /* */ comment."""
    st = {"block": False}
    for i in range(a):
        segments(L[i], st)
    return st


DECL = re.compile(r"^((?:extern|static|const|volatile|unsigned|signed|struct|union|enum)\s+)*[A-Za-z_][\w:<>]*[\s\*&]+")


def split_decl(line):
    """A declaration of several names on one line (`extern int a, *b[4];`)
    as one line each, its trailing comment on the first; None if it isn't
    one."""
    code = code_of(line)
    semi = code.rfind(";")
    if semi < 0 or code[:semi].count("(") or "{" in code or code[0:1].isspace():
        return None
    body, tail = line[:semi], line[semi + 1:]
    m = DECL.match(body)
    if not m:
        return None
    # the type: up to the first declarator's name (a pointer's stars belong to its name)
    head = re.match(r"^(.*?[\w>])\s*([\*&\s]*\w+\s*(?:\[[^\]]*\]\s*)*(?:=.*)?)$", body.split(",")[0])
    if not head or "," not in body:
        return None
    ty = head.group(1)
    names = [head.group(2)] + body.split(",")[1:]
    if any(not re.match(r"^\s*[\*&\s]*\w+\s*(\[[^\]]*\]\s*)*(=.*)?$", d) for d in names):
        return None
    out = [f"{ty} {d.strip()};" for d in names]
    if tail.strip():
        out[0] += " " + tail.strip()
    return out


def alias(L, a, b, name, suf):
    """name renamed name_suf in L[a:b]'s code; its first declaration there
    gets asm("name"). False if there's none."""
    new = f"{name}_{suf}"
    done = False
    st = block_state(L, a)
    i = a
    while i < b:
        l = L[i]
        before = dict(st)
        l2 = rename(l, name, new, st)
        if l2 == l:
            i += 1
            continue
        code = code_of(l2, before)
        if (not done and not l2[:1].isspace()
                and re.match(r"^(extern\s+)?[A-Za-z_][\w\s\*&:<>,\[\]]*\b" + re.escape(new) + r"\b", code)
                and not re.search(r"\basm\b|=|\breturn\b|\{", code)):
            parts = split_decl(l)
            if parts:
                # one name a line first, then the one that conflicts
                L[i:i + 1] = parts
                b += len(parts) - 1
                st = before
                continue
            # the declaration's end: this line or one it's wrapped onto
            j, end = i, code
            while ";" not in end and j + 1 < b and "{" not in end:
                j += 1
                end = code_of(L[j], st)
            if ";" in end and "{" not in end:
                for k in range(i + 1, j + 1):
                    L[k] = rename(L[k], name, new, st)
                last = l2 if j == i else L[j]
                c = code_of(last, before if j == i else st)
                p = c.rfind(";")
                last = last[:p].rstrip() + f' asm("{name}");' + last[p + 1:]
                if j == i:
                    l2 = last
                else:
                    L[j] = last
                done = True
                L[i] = l2
                i = j + 1
                continue
        L[i] = l2
        i += 1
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
            st = block_state(L, s)
            for i in range(s, e):
                L[i] = rename(L[i], name, f"{name}_{suf}", st)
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
        parts = split_decl(l)
        if parts:
            L[line - 1:line] = parts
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


def cmd_selftest():
    def chk(got, want):
        if got != want:
            raise SystemExit(f"selftest failed:\n{got!r}\n!=\n{want!r}")

    # the label and comments keep the name; the code's uses are renamed
    L = ['/* ==== from chunk_09 ==== */',
         'extern int gFoo; // gFoo: the count',
         'extern int gBar asm("gFoo2");',
         'void f() { gFoo++; puts("gFoo"); /* gFoo */ }']
    chk(alias(L, 1, 4, "gFoo", "09"), True)
    chk(L[1:], ['extern int gFoo_09 asm("gFoo"); // gFoo: the count',
                'extern int gBar asm("gFoo2");',
                'void f() { gFoo_09++; puts("gFoo"); /* gFoo */ }'])
    # an existing label naming it isn't touched
    L = ['extern int gX_a asm("gX");', 'extern int gX;', 'int g() { return gX; }']
    alias(L, 1, 3, "gX", "b")
    chk(L, ['extern int gX_a asm("gX");', 'extern int gX_b asm("gX");', 'int g() { return gX_b; }'])
    # several names on a line: split, then the one that conflicts renamed
    L = ['extern int gA, *gB[4], gC; // three', 'int h() { return gA + gC; }']
    alias(L, 0, 2, "gC", "12")
    chk(L, ['extern int gA; // three', 'extern int *gB[4];', 'extern int gC_12 asm("gC");',
            'int h() { return gA + gC_12; }'])
    chk(split_decl('extern struct Foo *a, b;'), ['extern struct Foo *a;', 'extern struct Foo b;'])
    chk(split_decl('extern void f(int, int);'), None)
    # a declaration wrapped over two lines
    L = ['void Wrapped(int a,', '             int b); // two lines', 'void k() { Wrapped(1, 2); }']
    alias(L, 0, 3, "Wrapped", "30")
    chk(L, ['void Wrapped_30(int a,', '             int b) asm("Wrapped"); // two lines',
            'void k() { Wrapped_30(1, 2); }'])
    # a block comment over lines
    L = ['/* gY', '   gY */ extern int gY;']
    alias(L, 0, 2, "gY", "q")
    chk(L, ['/* gY', '   gY */ extern int gY_q;'])
    print("ok")


if __name__ == "__main__":
    c, *a = sys.argv[1:]
    if c == "selftest":
        cmd_selftest()
        raise SystemExit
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
