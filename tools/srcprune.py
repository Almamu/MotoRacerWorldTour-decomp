#!/usr/bin/env python3
"""prune.py FILE STARTLINE ENDLINE: drop the declarations in lines [START, END]
(1-based) whose names nothing else in the file uses. Items: one-line
declarations, struct blocks, static inline functions, #defines."""
import re, sys
f, s0, e0 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
L = open(f).read().split("\n")
KW = {"asm", "__asm__", "extern", "struct", "void", "int", "char", "short", "unsigned", "const",
      "static", "inline", "return", "if", "sizeof", "u8", "s8", "u16", "s16", "u32", "s32"}

def items(a, b):
    i = a
    while i <= b:
        l = L[i]
        st = l.strip()
        if re.match(r"^(struct|union) \w+ \{", l) or re.match(r"^template <.*> struct \w+ \{", l) or re.match(r"^static inline .*\) \{$", l):
            j = i
            while not (L[j].startswith("}") and (L[j].rstrip() in ("};", "}"))):
                j += 1
            if re.match(r"^static inline", l):
                m = re.search(r"(\w+)\s*\(", l.split("static inline", 1)[1])
                names = [m.group(1)]
            else:
                names = [re.search(r"struct (\w+) \{", l).group(1)]
            yield (i, j, names)
            i = j + 1
            continue
        if l.startswith("#define "):
            j = i
            while L[j].endswith("\\"):
                j += 1
            yield (i, j, [re.match(r"#define (\w+)", l).group(1)])
            i = j + 1
            continue
        if st.endswith(";") and not l.startswith((" ", "\t", "}")) and "{" not in st and "=" not in st and not st.startswith("SECOND_NAME") and "_def" not in st:
            # continuation lines before? skip multi-line (previous line ends with ',')
            if i > 0 and L[i - 1].rstrip().endswith(","):
                i += 1
                continue
            code = re.sub(r"//.*", "", l)
            code = re.sub(r'(asm|__asm__)\s*\("[^"]*"\)', " ", code)
            names = []
            m = re.match(r"^[^(]*?\b(\w+)\s*\(", code)
            if m and "(*" not in code.split("(")[0] + "(":
                names = [m.group(1)]
            else:
                names = re.findall(r"\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])*\s*(?=;|,|=)", code)
            names = [n for n in names if n not in KW]
            if names:
                yield (i, i, names)
        i += 1

changed = True
while changed:
    changed = False
    text = "\n".join(L)
    for a, b, names in list(items(s0 - 1, e0 - 1)):
        rest = "\n".join(L[:a] + L[b + 1:])
        if all(not re.search(rf"\b{re.escape(n)}\b", rest) for n in names):
            del L[a:b + 1]
            e0 -= b - a + 1
            changed = True
            break
open(f, "w").write("\n".join(L))
print("region now ends at", e0)
