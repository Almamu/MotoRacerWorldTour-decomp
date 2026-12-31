#!/usr/bin/env python3
"""Set up a decomp-permuter directory for one function.

  tools/permuter_setup.py NAME DIR                 base.c made from NAME's chunk
  tools/permuter_setup.py NAME DIR --source FILE   ...from a scratch copy of the chunk
  tools/permuter_setup.py NAME BASE.c DIR          base.c written by hand
      [--gcc VERSION] [--cflags FLAGS] [-D DEFINE]

The permuter parses its base.c with pycparser, which knows C, not C++ or
asm. Without BASE.c, base.c is made from the chunk (NAME parked under
#ifdef NON_MATCHING, or a scratch copy that has its C), preprocessed with
the chunk's own includes and flattened to what the parser takes:

  - the macros whose body is asm (inline_c.h's GTE_*, MULSHIFT, match.h's,
    a chunk's own) stay calls: compile.sh defines them again (prelude.h);
  - what the parser can't read but the compiler needs (extern "C" blocks,
    classes, asm labels on declarations, asm statements, register
    variables) is hidden from it with PERM_IGNORE, with a plain-C copy in
    PERM_PRETEND where it has one; every struct, union, class and enum tag
    is declared a typedef for the parser, as C++ uses tags;
  - in NAME itself, a nested type (Outer::Inner) gets a typedef and
    new T[n] a macro;
  - every definition before NAME is kept for the compiler (GCC's code for
    one function can depend on those before it), hidden from the parser
    but for its prototype; nothing after NAME is kept.

Then it checks that base.c's NAME compiles to the same instructions as the
chunk's, and prints its score against the original. What it can't flatten
in NAME (a pointer to member, a member function) it names; write that
part plainly in a scratch copy, or write the base by hand. A hand-written
BASE.c is plain C with every declaration it needs above it; compile.sh
wraps it in extern "C" { } for a C++ chunk and defines the asm macros
first.

DIR gets:

  base.c, settings.toml   the function, and the permuter's settings
  target.o                the original, assembled from NAME's .s file
  compile.sh, prelude.h   the chunk's own compile command (tools/try_func.py),
                          and the asm macros it defines first
  bin/                    an objdump under the name the permuter looks for

Then, with decomp-permuter checked out somewhere (it isn't a dependency of
the build) and pycparser 2.x first on PYTHONPATH:

  PATH=DIR/bin:$PATH python3 permuter.py DIR -j8 --best-only

docs/workflow.md, "The permuter". Its suggestions are often noise; what's
worth keeping is the idea behind one, written plainly.
"""
import argparse
import re
import shlex
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

import paths
import try_func

ROOT = paths.ROOT
ASM_RE = re.compile(r"\b(?:__asm__|__asm|asm)\b")
DEFINE_RE = re.compile(r"#\s*define\s+(\w+)(\(?)")
# Macros that must stay expanded.
KEEP_EXPANDED = set()


# --- Lexing -----------------------------------------------------------------

def skip_literal(s, i):
    """The index after the string or character literal starting at s[i]."""
    q = s[i]
    i += 1
    while s[i] != q:
        i += 2 if s[i] == "\\" else 1
    return i + 1


def matching(s, i):
    """The index after the bracket that closes the one at s[i]."""
    opening, close = s[i], {"(": ")", "{": "}", "[": "]"}[s[i]]
    depth = 0
    while True:
        c = s[i]
        if c in "\"'":
            i = skip_literal(s, i)
            continue
        if c == opening:
            depth += 1
        elif c == close:
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1


def strip_comments(s):
    """s with its comments blanked (each character a space but newlines,
    so offsets stay)."""
    out = []
    i = 0
    while i < len(s):
        if s.startswith("//", i) or s.startswith("/*", i):
            if s[i + 1] == "/":
                j = s.find("\n", i)
                j = len(s) if j < 0 else j
            else:
                j = s.index("*/", i) + 2
            out.append(re.sub(r"[^\n]", " ", s[i:j]))
            i = j
        elif s[i] in "\"'":
            j = skip_literal(s, i)
            out.append(s[i:j])
            i = j
        else:
            out.append(s[i])
            i += 1
    return "".join(out)


def find_definition(s, name):
    """(start, brace, end) of name's first definition in s (its comments
    blanked): its head, its body's {, and the index after its }; None if
    it has none."""
    for m in re.finditer(r"^[^\n;#{}]*\b%s\s*\(" % re.escape(name), s, re.M):
        j = matching(s, m.end() - 1)
        k = re.match(r"\s*(?:const\s*)?\{", s[j:])
        if k:
            b = j + k.end() - 1
            return m.start(), b, matching(s, b)
    return None


# --- The asm macros -----------------------------------------------------------

def directives(s):
    """(start, end, text) of each preprocessor directive, continuation
    lines included."""
    for m in re.finditer(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", s, re.M):
        yield m.start(), m.end(), m.group(0)


def split_asm_macros(s, macros):
    """s with its asm macros' #defines blanked (line for line); each one,
    and each other #define, recorded in macros as name: (text, asm)."""
    out = []
    last = 0
    for a, b, text in directives(s):
        m = DEFINE_RE.match(text.strip())
        if not m:
            continue
        name = m.group(1)
        body = strip_comments(text)
        is_asm = bool(ASM_RE.search(body)) and name not in KEEP_EXPANDED
        if name not in macros or (is_asm and not macros[name][1]):
            macros[name] = ("\n".join(l.rstrip() for l in body.strip().splitlines()), is_asm)
        if is_asm:
            out.append(s[last:a] + "\n" * text.count("\n"))
            last = b
    out.append(s[last:])
    return "".join(out)


def prelude(macros, used):
    """The #defines compile.sh needs: the asm macros among used, and the
    macros they use in turn."""
    want = []
    todo = [n for n in used if n in macros and macros[n][1]]
    while todo:
        n = todo.pop()
        if n in want:
            continue
        want.append(n)
        todo += [w for w in re.findall(r"\b\w+\b", macros[n][0].split(None, 2)[-1])
                 if w in macros and w != n]
    order = list(macros)
    return "".join(macros[n][0] + "\n" for n in sorted(want, key=order.index))


def asm_macro_prelude():
    """Every asm macro of include/ and lib/psyq/include/ (for a hand-written
    base)."""
    macros = {}
    for h in sorted((ROOT / "include").rglob("*.h")) + sorted(
            (ROOT / "lib" / "psyq" / "include").rglob("*.h")):
        split_asm_macros(h.read_text(), macros)
    return prelude(macros, [n for n, (_, a) in macros.items() if a])


def preprocess(cmd, src):
    """src run through cmd's preprocessor, the asm macros left as calls:
    (text, macros). Every directory it includes from is copied with its
    headers' asm #defines removed, so a header includes the copies."""
    argv = shlex.split(cmd.split(" | ", 1)[0])
    macros = {}
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)

        def mirror(p):
            return tmp / Path(p).resolve().relative_to("/")

        dirs = [argv[i + 1] for i, a in enumerate(argv) if a == "-I"]
        for inc in dirs:
            for h in sorted((ROOT / inc).rglob("*.h")):
                m = mirror(h)
                m.parent.mkdir(parents=True, exist_ok=True)
                m.write_text(split_asm_macros(h.read_text(), macros))
        for h in sorted(src.parent.glob("*.h")):
            mirror(h).parent.mkdir(parents=True, exist_ok=True)
            mirror(h).write_text(split_asm_macros(h.read_text(), macros))
        # the chunk's own definitions win over the headers'
        own = {}
        text = split_asm_macros(src.read_text(), own)
        macros.update({n: v for n, v in own.items() if v[1] or n not in macros})
        ms = mirror(src)
        ms.parent.mkdir(parents=True, exist_ok=True)
        ms.write_text(text)
        out = []
        it = iter(range(len(argv)))
        for i in it:
            a = argv[i]
            if a == "-I":
                out += ["-I", str(mirror(ROOT / argv[i + 1]))]
                next(it)
            elif (ROOT / a).resolve() == src.resolve():
                out.append(str(ms))
            else:
                out.append(a)
        out += ["-P", "-DPERMUTER"]
        r = subprocess.run(out, cwd=ROOT, capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"preprocessing {src.name} failed:\n{r.stderr}")
    return r.stdout, macros


# --- Flattening ---------------------------------------------------------------

def top_level(t):
    """The top-level items of preprocessed t, as (kind, text): "open" and
    "close" for an extern "C" block's braces, "func" for a function
    definition, "item" for anything else (a declaration, a definition)."""
    items = []
    cur = 0
    i = 0
    blocks = []  # depth of each open extern "C" {
    depth = 0
    n = len(t)
    while i < n:
        c = t[i]
        if c in "\"'":
            i = skip_literal(t, i)
            continue
        if depth == 0 and c == "e":
            m = re.match(r'extern\s*"C(?:\+\+)?"\s*\{', t[i:])
            if m and not t[cur:i].strip():
                items.append(("open", m.group(0)))
                i += m.end()
                cur = i
                blocks.append(depth)
                continue
        if c == "{":
            if depth == 0:
                head = t[cur:i]
                if (re.search(r"\)\s*(?:const\s*)?$", head) and "=" not in head
                        and not re.match(r"\s*(?:typedef|struct|union|enum|class)\b[^(]*\{?$", head)):
                    j = matching(t, i)
                    items.append(("func", t[cur:j]))
                    i = cur = j
                    continue
            depth += 1
        elif c == "}":
            if depth == 0 and blocks:
                blocks.pop()
                if t[cur:i].strip():
                    items.append(("item", t[cur:i]))
                items.append(("close", "}"))
                i = cur = i + 1
                continue
            depth -= 1
        elif c == ";" and depth == 0:
            items.append(("item", t[cur:i + 1]))
            cur = i + 1
        i += 1
    if t[cur:].strip():
        items.append(("item", t[cur:]))
    return [(k, s.strip()) for k, s in items if s.strip() not in ("", ";")]


class Parser:
    """pycparser, told the typedef names seen so far."""

    def __init__(self):
        try:
            from pycparser import c_ast, c_parser
        except ImportError:
            sys.exit("needs pycparser (the permuter's 2.x copy on PYTHONPATH will do)")
        self.ast = c_ast
        self.parser = c_parser.CParser()
        self.names = set()

    def check(self, text):
        """None if text parses, else the error."""
        pre = "".join(f"typedef int {n};\n" for n in sorted(self.names))
        try:
            tree = self.parser.parse(pre + text)
        except Exception as e:  # pycparser's ParseError, and its lexer's
            m = re.search(r":(\d+):(\d+): (.*)", str(e))
            if not m:
                return str(e)
            k = int(m.group(1)) - len(self.names) - 1
            line = text.splitlines()[k] if 0 <= k < len(text.splitlines()) else ""
            return f"{m.group(3)}, in: {line.strip()}"
        for node in tree.ext:
            if isinstance(node, self.ast.Typedef):
                self.names.add(node.name)
        return None


def balanced(text):
    """Whether text's parentheses balance when counted as the permuter
    counts them, in strings too."""
    depth = 0
    for c in text:
        depth += (c == "(") - (c == ")")
        if depth < 0:
            return False
    return depth == 0


def perm(kind, text):
    """text in a PERM_ macro, its commas and newlines kept."""
    if not text:
        return ""
    if not balanced(text):
        sys.exit(f"can't hide this from the parser (its parentheses don't balance):\n{text[:200]}")
    return f"PERM_{kind}({text})"


def plain(item):
    """item with what C can't read taken out (asm labels, attributes,
    extern "C"), or classes written as structs: a pretend copy."""
    s = re.sub(r'\b(?:__asm__|__asm|asm)\s*\(\s*"[^"]*"\s*\)', "", item)
    s = re.sub(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)", "", s)
    s = re.sub(r'extern\s*"C(?:\+\+)?"', "extern", s)
    if re.match(r"(?:typedef\s+)?(?:class|struct|union)\b", s) and "{" in s:
        s = re.sub(r"^((?:typedef\s+)?)class\b", r"\1struct", s)
        b = s.index("{")
        head = re.sub(r":[^:{][^{]*$", " ", s[:b])  # base classes
        body = s[b + 1:s.rindex("}")]
        body = re.sub(r"\b(?:public|private|protected)\s*:", "", body)
        # member functions: declarations, and definitions with their bodies
        out = []
        for st in re.findall(r"[^;{}]*(?:\{[^{}]*\}|;)", body):
            if re.search(r"\w\s*\((?!\s*\*)", st) or "operator" in st or "~" in st:
                continue
            if st.strip().endswith("}"):
                continue
            out.append(st)
        s = head + "{" + "".join(out) + "\n}" + s[s.rindex("}") + 1:]
    return s


def statement_asm(body):
    """body with its asm statements and asm-labelled declarations hidden
    from the parser (PERM_IGNORE, with a PERM_PRETEND copy of the
    declaration)."""
    out = []
    last = 0
    i = 0
    n = len(body)
    while i < n:
        c = body[i]
        if c in "\"'":
            i = skip_literal(body, i)
            continue
        if c in ";{}" and i + 1 < n:
            m = re.match(r"(\s*)((?:register\s+)?[\w\s\*]*?\b(?:__asm__|__asm|asm)\b)", body[i + 1:])
            if m:
                a = i + 1 + len(m.group(1))
                j = a
                depth = 0
                while True:  # to the statement's ;
                    ch = body[j]
                    if ch in "\"'":
                        j = skip_literal(body, j)
                        continue
                    depth += ch == "("
                    depth -= ch == ")"
                    if ch == ";" and depth == 0:
                        break
                    j += 1
                stmt = body[a:j + 1]
                if re.match(r"(?:__asm__|__asm|asm)\b", stmt):
                    new = perm("IGNORE", stmt)
                    prev = body[:a].rstrip()
                    if prev.endswith(")") or re.search(r"\belse$", prev):
                        new = "{ " + new + " }"
                else:  # a declaration: register int sp __asm__("$29");
                    new = perm("PRETEND", plain(stmt)) + " " + perm("IGNORE", stmt)
                out.append(body[last:a] + new)
                # from its ; again, so a declaration right after this one is seen too
                last = j + 1
                i = j
                continue
        i += 1
    out.append(body[last:])
    return "".join(out)


def cxx_function(head, body, tags, macros):
    """The C++ the target's definition may use, put where the parser doesn't
    see it: (lines before it, head, body). extern "C" on the definition is
    ignored; a nested type (Outer::Inner) gets a typedef of its own name;
    new T[n] becomes a macro (defined in macros)."""
    before = []
    m = re.match(r'extern\s*"C(?:\+\+)?"\s*', head)
    if m:
        before.append(perm("IGNORE", m.group(0).strip()))
        head = head[m.end():]
    nested = {}

    def unnest(m):
        if m.group(3) not in tags:
            return m.group(0)
        nested[m.group(3)] = f"{m.group(2)}::{m.group(3)}"
        return m.group(3)

    pat = r"\b(?:(struct|class|union)\s+)?((?:\w+::)*\w+)::(\w+)\b(?!\s*\()"
    head, body = re.sub(pat, unnest, head), re.sub(pat, unnest, body)
    before += [perm("IGNORE", f"typedef {q} {n};") for n, q in nested.items()]

    def new(m):
        t, arr = m.group(1), m.group(2)
        if arr:
            j = matching(body, m.end() - 1)
            name = f"new_{t}_array"
            macros[name] = (f"#define {name}(n) (new {t}[n])", True)
            return f"{name}({body[m.end():j - 1]})", j
        macros[f"new_{t}"] = (f"#define new_{t}() (new {t})", True)
        return f"new_{t}()", m.end()

    body, k = re.subn(r"\boperator\s+new\s*\(", "operator_new(", body)
    if k:
        macros["operator_new"] = ("#define operator_new(n) operator new(n)", True)
    out = []
    i = 0
    for m in re.finditer(r"\bnew\s+(\w+)\s*(\[)?", body):
        if m.start() < i:
            continue
        text, j = new(m)
        out.append(body[i:m.start()] + text)
        i = j
    out.append(body[i:])
    return before, head, "".join(out)


def expand_perm(text):
    """text as the permuter's parser sees it: PERM_PRETEND's text kept,
    PERM_IGNORE's dropped."""
    out = []
    i = 0
    while True:
        m = re.compile(r"PERM_(PRETEND|IGNORE)\(").search(text, i)
        if not m:
            out.append(text[i:])
            return "".join(out)
        j = matching(text, m.end() - 1)
        out.append(text[i:m.start()])
        if m.group(1) == "PRETEND":
            out.append(text[m.end():j - 1])
        out.append("\n")
        i = j


def flatten(t, name, macros):
    """base.c from preprocessed t: see the module's docstring. Macros it
    needs defined are added to macros."""
    p = Parser()
    tags = sorted(set(re.findall(r"\b(struct|union|class|enum)\s+([A-Za-z_]\w*)", t)), key=lambda x: x[1])
    lines = []
    seen = set()
    for kind, tag in tags:
        if tag not in seen:
            seen.add(tag)
            lines.append(perm("PRETEND", f"typedef {'struct' if kind == 'class' else kind} {tag} {tag};"))
            p.names.add(tag)
    found = False
    blocks = 0  # extern "C" blocks open
    for kind, s in top_level(t):
        if kind in ("open", "close"):
            blocks += 1 if kind == "open" else -1
            lines.append(perm("IGNORE", s))
            continue
        if re.match(r"(?:__asm__|__asm|asm)\b", s):
            continue  # a top-level asm (asm_macros.h's labels.inc)
        if kind == "func":
            b = s.index("{", matching(s, s.index("(")) if "(" in s else 0)
            head = s[:b].rstrip()
            fn = re.search(r"([~\w:]+)\s*\(", head)
            fname = fn.group(1) if fn else ""
            if fname == name:
                body = s[b:]
                if p.check(head + body):
                    before, head, body = cxx_function(head, body, seen, macros)
                    body = statement_asm(body)
                    err = p.check(expand_perm(head + body))
                    if err:
                        sys.exit(f"{name}: the parser can't read its C ({err}); write that as plain C")
                    lines += before
                lines.append(head + " " + body)
                lines += [perm("IGNORE", "}")] * blocks  # the function's own block
                found = True
                break
            if re.search(r"\binline\b", head) and not p.check(s):
                lines.append(s)
                continue
            # The compiler gets every definition before the target: GCC's
            # code for one function can depend on those before it
            # (the sound engine's func_80011FCC).
            proto = plain(head) + ";"
            if "::" not in fname and "operator" not in head and not p.check(proto):
                lines.append(perm("PRETEND", proto))
            if balanced(s):
                lines.append(perm("IGNORE", s))
            continue
        if not p.check(s):
            lines.append(s)
            continue
        pre = plain(s)
        if pre != s and not p.check(pre):
            lines.append(perm("PRETEND", pre) + "\n" + perm("IGNORE", s))
        else:
            lines.append(perm("IGNORE", s))
    if not found:
        sys.exit(f"{name}: no definition of it as a function in the source"
                 " (a C++ member function? write a plain-C base by hand)")
    return "\n".join(lines) + "\n", p


# --- The directory ------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name")
    ap.add_argument("paths", nargs="+", metavar="[BASE.c] DIR")
    ap.add_argument("--source", help="a scratch copy of the chunk to take the function from")
    ap.add_argument("-D", dest="defines", action="append", default=[])
    ap.add_argument("--gcc")
    ap.add_argument("--cflags", default="")
    args = ap.parse_args()
    if len(args.paths) > 2:
        ap.error("too many paths")
    given = Path(args.paths[0]) if len(args.paths) == 2 else None
    out = Path(args.paths[-1]).resolve()

    target, chunk, vram, size = try_func.find(args.name)
    chunk_src = paths.chunk_source(target, chunk)
    src = Path(args.source).resolve() if args.source else chunk_src
    rel = chunk_src.relative_to(ROOT).as_posix()
    cpp = chunk_src.suffix == ".cpp"
    defines = ["NON_MATCHING"] + args.defines
    cmd = try_func.compile_cmd(target, src, Path("OUT.o"), defines, args.gcc, args.cflags)

    if given:
        base = given.read_text()
        pre = asm_macro_prelude()
    else:
        text, macros = preprocess(cmd, src)
        base, parser = flatten(text, args.name, macros)
        pre = prelude(macros, set(re.findall(r"\b\w+\b", base)))
        used = [n for n, (_, a) in macros.items() if a and re.search(r"\b%s\b" % n, base)]
        decl = "".join(perm("PRETEND", f"int {n}();") + "\n" for n in used)
        base = decl + base

    out.mkdir(parents=True, exist_ok=True)
    (out / "base.c").write_text(base)
    # the GTE commands' assembler macros (asm_macros.h, left out of base.c)
    pre = '__asm__(".include \\"include/labels.inc\\"\\n");\n' + pre
    (out / "prelude.h").write_text(pre)
    (out / "settings.toml").write_text(f'func_name = "{args.name}"\ncompiler_type = "gcc"\n')

    # the defines are in base.c already (preprocessed), or not wanted
    cmd = try_func.compile_cmd(target, src, Path("OUT.o"), [], args.gcc, args.cflags)
    srel = src.relative_to(ROOT).as_posix() if src.is_relative_to(ROOT) else str(src)
    cmd = cmd.replace(f" {shlex.quote(srel)} ", ' "$OUT.src" ', 1).replace("-o OUT.o", '-o "$OUT"')
    # only NAME assembled: the permuter scores the whole object
    head, asm_step = cmd.rsplit(" | ", 1)
    cmd = f"{head} | python3 tools/permuter_setup.py --only {args.name} | {asm_step}"
    pq = shlex.quote(str(out / "prelude.h"))
    if given and cpp:
        wrap = f"""{{ cat {pq}; echo 'extern "C" {{'; cat "$IN"; echo '}}'; }}"""
    else:
        wrap = f'{{ cat {pq}; cat "$IN"; }}'
    script = out / "compile.sh"
    script.write_text(f"""#!/usr/bin/env bash
# compile.sh IN.c -o OUT.o: {args.name}'s chunk ({rel}), as the Makefile compiles it,
# keeping only {args.name}
set -e -o pipefail
IN=$(realpath "$1"); OUT=$(realpath -m "$3")
{wrap} > "$OUT.src"
cd {shlex.quote(str(ROOT))}
{cmd}
rm -f "$OUT.src"
""")
    script.chmod(script.stat().st_mode | stat.S_IXUSR)

    t = out / "target.s"
    t.write_text('.include "macro.inc"\n.set noat\n.set noreorder\n.text\n' +
                 try_func.target_asm(args.name, target, vram, size))
    subprocess.run([try_func.cross("as"), "-EL", "-march=r3000", "-mabi=32", "-G0",
                    "-I", str(ROOT / "include"), str(t), "-o", str(out / "target.o")], check=True)

    (out / "bin").mkdir(exist_ok=True)
    link = out / "bin" / "mips-linux-gnu-objdump"
    if link.is_symlink() or link.exists():
        link.unlink()
    link.symlink_to(shutil.which(try_func.cross("objdump")))

    # base.c as the permuter compiles it: its PERM_ macros expanded
    with tempfile.TemporaryDirectory() as d:
        expanded = Path(d) / "base.c"
        expanded.write_text(expand_compiled(base))
        r = subprocess.run([str(script), str(expanded), "-o", str(out / "base.o")],
                           capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"base.c doesn't compile:\n{r.stderr}")
    have = try_func.object_words(out / "base.o", args.name)
    want = try_func.target_words(target, vram, size)
    diffs, shape = try_func.score(have, want)
    if not given:
        err = parser.check(expand_perm(base))
        if err:
            print(f"warning: the parser can't read base.c: {err}", file=sys.stderr)
    ref, _ = try_func.build(args.name, target, src, defines, args.gcc, args.cflags)
    if ref is not None:
        n = try_func.score(have, [(w, r, "") for w, r in ref])[0]
        if n:
            print(f"warning: base.c's {args.name} differs from {src.name}'s in {n} instructions",
                  file=sys.stderr)
        else:
            print(f"base.c's {args.name} compiles to {src.name}'s instructions")
    print(f"{args.name}: {diffs} of {len(want)} instructions differ ({len(have)} built), "
          f"{shape} opcode run(s) out of place")
    print(out)


def only_function(asm, name):
    """The compiler's assembly with every function but name taken out: the
    permuter scores the whole object."""
    out = []
    skip = None
    for line in asm.splitlines(keepends=True):
        m = re.match(r"\s*\.ent\s+(\S+)", line)
        if m and m.group(1) != name:
            skip = m.group(1)
        if skip is None:
            out.append(line)
        elif re.match(r"\s*\.end\s+%s\s*$" % re.escape(skip), line):
            skip = None
    return "".join(out)


def expand_compiled(text):
    """text as the permuter writes it for the compiler: PERM_IGNORE's text
    kept, PERM_PRETEND's dropped."""
    out = []
    i = 0
    while True:
        m = re.compile(r"PERM_(PRETEND|IGNORE)\(").search(text, i)
        if not m:
            out.append(text[i:])
            return "".join(out)
        j = matching(text, m.end() - 1)
        out.append(text[i:m.start()])
        if m.group(1) == "IGNORE":
            out.append("\n" + text[m.end():j - 1] + "\n")
        i = j


if __name__ == "__main__":
    if sys.argv[1:2] == ["--only"]:  # compile.sh's filter
        sys.stdout.write(only_function(sys.stdin.read(), sys.argv[2]))
    else:
        main()
