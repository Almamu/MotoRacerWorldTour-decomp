# The per-function loop

Every function was taken from splat's disassembly to matching C or C++
with this loop, and it's the same loop for rewriting one today (a
clearer shape, a field for a raw offset, a method for a function) without
changing a byte: the original's instructions are the target either way.
Opening the PR is in [CONTRIBUTING.md](../CONTRIBUTING.md); the
techniques the loop refers to are in
[matching_techniques.md](matching_techniques.md).

Every step, every function. Don't leave the write-up (step 8) for later.

## 1. Read it

Read the function's C (its source file: `grep -w <name> build/<target>.sym`
gives its address, `build/<target>.map` the object at that address), its
callers and its callees (`grep -rl <name> src/ lib/ include/`), and what's
known about the globals and structs it uses (`include/`,
`lib/psyq/include/`). The original's instructions are
`tools/try_func.py <function> -v` (or `tools/diff_func.py <function>
--all`, against your copy of the game). Work out what it does before
writing anything.

- Check how callers set its arguments: a function that seems to take
  nothing may pass its own `$a0` on.

## 2. Write it

Change the function in its source file (`src/<target>/`, or
`lib/psyq/src/<library>/` for Sony's), or in a scratch copy of it (step 4).

- Use C++ where the code shows it (`this` in `$a0`, vtable calls, mangled
  callee names); classes go in a header.
- Declare what it uses in a header, with real types: a small global with
  its type (`extern int x;`, so it's `$gp`-relative), callees with the
  return type the code shows.
- Free functions have C++ linkage: `extern "C"` only for functions defined
  outside C++ or named by a C or `.s` object (docs/decomp.md, "Linkage").

## 3. Compare it

```sh
tools/try_func.py <function>              # the differing instructions
tools/try_func.py <function> -v           # every instruction, side by side
```

It compiles the function's source with the Makefile's own command and
compares the function with the original's bytes (your copy of the game in
`extracted/`, or `build/<target>.bin` while it matches), the address from
the last `make`. The last line counts the differences and the "opcode runs
out of place":

- **0 runs out of place**, some instructions differ: only registers or
  immediates. Go to step 5.
- **Runs out of place**: the instructions themselves, their order or
  count differ. That's the source shape (step 4), or the compiler.

The count is by position, so a build one instruction longer or shorter
reads as wrong from there on. `--aligned` adds `(M aligned)`: the
instructions that differ once the two lists are aligned (difflib, branch
offsets ignored as well as relocations), which shows progress the
position count hides.

`--fields` lists the field offsets (loads and stores off a register other
than `$sp`) the build and the original access a different number of
times: a member the C reads where the original reads another, or a value
the C keeps in a register where the original reads it again. Run it
before the sweeps: a sweep can only make up for a wrong field
(matching_techniques.md, `tools/sweep.py`).

If the shape is wrong in ways that look structural (a loop compiled
differently, registers wrong throughout), **check the compiler before
anything else**:

```sh
tools/try_func.py <function> --gcc 2.91.66
tools/try_func.py <function> --gcc 2.95.2
```

A function that only matches with the other one means its file was
built apart: it goes in a library with its own settings
([libraries.md](libraries.md)). Flags can be tried the same way
(`--cflags=-mno-split-addresses`).

## 4. Shape the source

Iterate on the C until the instructions match. Keep a scratch copy of the
chunk (same file name) and compare versions of the function side by side:

```sh
cp src/langimg/sndengine.cpp /tmp/v/sndengine.cpp   # edit it
tools/try_func.py <function> /tmp/v/sndengine.cpp
```

The usual levers, in rough order: statement order, where the result
variable is assigned, early returns vs one exit, the loop's form
(`while`/`do`/`for`/`goto`), temporaries (a pointer variable, a
block-local), types (signed/unsigned, `short`/`int`), struct vs array
access. [matching_techniques.md](matching_techniques.md) has each with
the case it came from.

When a loop won't take the original's shape (no pointer per field, a
constant left inside it), ask GCC why: run
`tools/try_func.py <function> --cflags=-dL` from a scratch directory and
read `gccdump.loop` (matching_techniques.md, "Loops").

## 5. Registers: sweeps and the permuter

Before the permuter, let `tools/sweep.py` try the usual small rewrites
one at a time; it compiles each (as try_func does, in parallel) and lists
those closer to the original, ranked by the aligned count (`--aligned`
above), then by position (`--rank position` for position alone):

```sh
tools/sweep.py ret <function>        # each callee returning int if declared void, void if not
tools/sweep.py swap <function>       # each two adjacent one-line statements swapped
tools/sweep.py dowhile <function>    # each one-line statement in do { } while (0)
tools/sweep.py split <function>      # x = a + b;  ->  x = a; x += b;
tools/sweep.py edits <function> --spec v.py   # your own: VARIANTS = {"a": [(old, new), ...]}
tools/sweep.py greedy <function> --keep DIR   # dowhile, swap, split, ret in turn, keeping the best, until none helps
```

It works on the function's C (or a scratch copy given after the name), and
`--keep DIR` writes the best variant out to look at with try_func. A
callee's declared return type is the one to try first: one declared
`void` that returns something changes the registers around the call
(`CobjetMotoHumain::PlaceWheels`, `__16CobjetMotoHumain`; `ret` matched chunk_23's
`CModuleGameMenu::Start` from 5 off). A swap or split only moves code, so check
that the result means the same.

When only registers differ and reshaping doesn't help, run
[decomp-permuter](https://github.com/simonlindholm/decomp-permuter)
(checked out anywhere; not a dependency of the build). It needs
pycparser 2.x; the dev shell's is 3.x, so put a 2.x copy first on
`PYTHONPATH` (nothing to install: any unpacked pycparser 2.x directory
will do). Set PATH inside the dev shell (`direnv exec` sets its own):

```sh
tools/permuter_setup.py <function> /tmp/perm/<function>
PATH=/tmp/perm/<function>/bin:$PATH python3 ../decomp-permuter/permuter.py /tmp/perm/<function> -j8 --best-only
```

`permuter_setup.py` makes the permuter's `base.c` from the function's C
(`--source FILE` for a scratch copy), and its `target.o` from the
original's words (no relocations, so an address operand counts as a
difference in every candidate alike): the chunk preprocessed with its own
includes and flattened to what the permuter's parser (C, not C++, no
asm) reads. The asm macros (`GTE_*`, `MULSHIFT`, match.h's, a chunk's
own) stay calls and the compile script defines them first; extern "C"
blocks, classes, asm labels, asm statements and register variables are
hidden from the parser with `PERM_IGNORE` (a plain copy in
`PERM_PRETEND`); every definition before the function is kept for the
compiler, as GCC's code for one function can depend on those before it.
It then checks that base.c's function compiles to the chunk's own
instructions, and prints its score. When the parser can't read something
in the function itself (a pointer to member, say), it says what; write
that part plainly in a scratch copy. A hand-written plain-C base still
works: `tools/permuter_setup.py <function> base.c DIR`, compiled in
`extern "C"` for a C++ chunk (chunk_06's `Frustum::ScanTriangles`, 214 off to 24
in two runs).

Most of what the permuter finds is noise; read the best result's
`diff.txt` for the idea behind it and write that plainly. A changed
declaration is often the real finding.

## 6. Match, or keep what matched

**It matches** (`tools/try_func.py` says 0 differ):

```sh
make                                  # both lines must say OK
tools/diff_func.py <function>         # identical
```

**It doesn't**: the rewrite doesn't go in, and the code that matched stays
(with a comment saying what the plainer version changes, if that's worth
knowing). There's no disassembly to fall back on any more, so nothing can
be parked: every change keeps both executables byte-identical. (While the
code was being matched, a function understood but not matched was parked:
its C under `#ifdef NON_MATCHING`, its `INCLUDE_ASM` under `#else`. None
is left.)

## 7. Clean up and verify

Name what you understood (`tools/rename.py`, only when confident;
docs/decomp.md, "Renaming"), give the function a comment saying what it
does, format (`tools/format.py`), and run the verification in CONTRIBUTING.md from clean. A workaround stays
only if the plainer code doesn't match: try removing it once more.

## 8. Write it up

Add what you learned to the docs in the same PR:

- A **new technique** (a build setting, a source shape, a workaround, a
  tool) goes in [matching_techniques.md](matching_techniques.md), under
  its topic, naming the function it came from. A workaround that fits in
  a macro gets one in `include/match.h`.
- A **pass** (a chunk's functions, a cleanup) gets a write-up in
  [docs/matching/](matching/README.md) when it found something: each
  function, what matched it or what's left, and what was tried that
  didn't work.
- Library findings (a compiler, a flag, where it starts and ends) go in
  [libraries.md](libraries.md).
