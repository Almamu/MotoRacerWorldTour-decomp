# Matching techniques

The reference for what it takes to make C and C++ compile to the
executables' exact bytes: the build settings each piece of code needs,
and the source shapes and workarounds that steer GCC 2.9x. Each technique
names the function it came from; the write-ups of the passes that found
them are in [docs/matching/](matching/README.md). The per-function loop
(which tools to run when) is [workflow.md](workflow.md).

The right fix is always the plainest C that gives the same bytes. A
workaround (an `asm`, a dummy variable, a `goto` nobody would write) stays
only while the plainer code doesn't match; say at the use what it fixes.
Workarounds that fit in a macro have a named form in
[include/match.h](../include/match.h).

**An isolated compile is not proof.** `tools/try_func.py` compiles one
source file and compares one function; only a clean `make` with both
executables `OK` counts.

## Contents

1. [Tools](#tools)
2. [Compilers and flags](#compilers-and-flags): find the compiler first,
   per library; exception cleanups (`-fexceptions`); unsplit addresses; loop constants (`-fmove-all-movables`); global CSE off
   (`-fno-gcse`); small globals; arrays small to cc1 only; divisions; signed char
3. [Source shape](#source-shape): statement order, result variables,
   branches, loops, temporaries, pointers, struct copies, types
4. [Calls and declarations](#calls-and-declarations)
5. [Register allocation](#register-allocation)
6. [Assembler-level fixes](#assembler-level-fixes): the match.h macros
7. [Data](#data): literals, static objects, hand-written asm
8. [NON_MATCHING](#non_matching)
9. [Pitfalls](#pitfalls)
10. [Open problems](#open-problems)

## Tools

| Tool | What for |
|---|---|
| `tools/try_func.py NAME [FILE] [-D NON_MATCHING] [-v] [--gcc V] [--cflags F]` | Compiles one source with the Makefile's own command for its chunk and compares one function with its `.s`, word by word (relocated fields masked). `--cflags` go last, so `-O1` wins over the Makefile's `-O2`. No linking, so it works while the chunk doesn't match. Its last line counts the differing instructions and the "opcode runs out of place": 0 runs out of place means only registers or immediates differ. `--aligned` adds the count with the two lists aligned (difflib, branch offsets ignored), which a build one instruction longer or shorter doesn't throw off. `--fields` lists the field offsets the two access a different number of times (chunk_15's `CobjetMotoHumain::PoseParts` reloads `m_B8` where its C kept it; chunk_17's `CobjetMotoHumain::UpdateObject` reads `b->m_64` where its C went through a pointer to it). |
| `tools/diff_func.py NAME` | The same comparison on the linked build against the original. Only meaningful once everything before the function has its original size. |
| `tools/permuter_setup.py NAME BASE.c DIR` | A [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) directory with the chunk's compile command (with `mulshift.h` included first: `MULSHIFT` is declared to the permuter with `PERM_PRETEND`, workflow.md step 5). |
| `tools/sweep.py MODE NAME [FILE] [--keep DIR]` | Small rewrites of one function, each compiled and compared, best first: adjacent statements swapped (`swap`), one wrapped in `do { } while (0)` (`dowhile`), `x = a op b` split at the operator C applies last (`split`: `x = y - 1 - w` becomes `x = y - 1; x -= w`), callees' return types flipped (`ret`), or a spec's edits (`edits --spec`). Run greedily (keep the best, sweep again) it took wave 4's parked functions a long way: chunk_09's `CobjetMotoHumain::Reset` from 18 off to matching with two swaps, chunk_04's `CollFace::PushOut` from 123 to 25; group 2i's greedy pass on chunks 15-29, chunk_15's `CobjetMotoHumain::PoseParts` from 231 to 68 and chunk_17's `CobjetMotoHumain::UpdateObject` from 101 to 46, one `do { } while (0)` doing most of each; group 3l's on chunks 30-44, chunk_31's `Race::EntryLapProgress` from 58 to 25 (two `do`s; three edits by hand then matched it, and the `do`s were no longer needed) and chunk_44's `HudFeed::Draw` from 23 to 4 (a `do` around the last bump). Rerun it after each hand edit: what it finds changes with the code around it, and drop the `do`s and splits it kept before when a hand edit fixes something real: chunk_15's `CobjetMotoHumain::LeanStep` had a wrong field in its parked C (`m_490` where the original divides `m_29C`); with that fixed, its three `do`s and a split from earlier sweeps were in the way (73 off with them, 3 without), and it matched. `tools/sweep.py greedy NAME --keep DIR` runs the greedy loop itself (dowhile, swap, split and ret in turn, keeping the best of each, until a round finds nothing); read each kept rewrite against the asm before keeping the result. Score the sweep by an aligned count (difflib over the two instruction lists) as well as by position: group 2j's pass so ranked took chunk_16's `CobjetMotoHumain::Turn` from 446 to 268 aligned, chunk_18's `CrashBody::Move` from 374 to 259 and chunk_29's `Track::DrawRecords` from 104 to 58, several of them more off by position (an instruction more or less shifts the rest). Ranked by position it kept, for chunk_17's `Cockpit::Draw`, variants that were worse aligned. Group 3l's aligned pass on chunks 30-44 took chunk_43's `MotoAi::PickLane` from 33 to 17 aligned with one split (`bits &= 0x3F;` on a line of its own; still 63 by position), and hand edits then took it to 6. Its best swaps also moved a store across a call reading it (twice) and a call writing a local above the copy reading it: check each against the original's order. Run `ret` as well: it took chunk_18's `CrashBody::Move` from 259 to 217 aligned (`VecShlTo` called through a `void` alias). A swap only moves code, and its dependency check is textual (two statements naming the same variable aren't swapped, but a store through a pointer and a read of a global are): check it means the same. Calls that take the same local's address aren't caught either: chunk_35's best swap (`CModuleMr3::SoundsUpdate`, 152 to 105) called `VecLength(&w)` before the `VecSubTo(&w, ...)` that sets `w`, the original's calls in the other order, so it was dropped. Group 1x's pass on chunks 02-14 took chunk_07's `Particles::Draw` from 172 to 105 aligned (five `do`s) and chunk_13's `CobjetMotoHumain::GroundContacts` from 78 to 42 (its two vector helpers declared `void`). A `ret` win is better as the file's prototype when no call in the file uses the result, but rebuild: chunk_06's `VecMulFix32` as `void` for the whole file changed the matched `Particles::Step`, so its parked caller keeps an `__asm__` alias. |
| `tools/regprio.py NAME [FILE] [-D NON_MATCHING] [--local] [--keep DIR]` | Which pseudo got which register, and why: global alloc's order with each pseudo's weighted references, live length, priority and variable name (`--local`: also each block's local pseudos). For two registers swapped ("Register allocation" below). |
| `tools/localalloc_trace.py NAME [FILE] [-D NON_MATCHING] [--gcc V]` | Local alloc's decisions, read from the compiler itself under gdb (from PATH, or `nix shell nixpkgs#gdb`): each quantity in the order taken, its first pseudo, weighted references, life and the widened range it was tried for, and the register it got ("Register allocation", "Watching local alloc decide"). |
| `m2c` | A first draft from the `.s` file. |
| `tools/try_func.py NAME --cflags=-dL` | GCC's own account of its loop pass, in `gccdump.loop` in the current directory (`-dL`; other letters dump other passes). Says which invariants it hoisted (`moved to`) or didn't (`not desirable`), and which addresses it strength-reduced (`giv ... reduced`) or not (`not worth while`). The compiler runs in the repository's root, so the dumps land there whatever the current directory; add `-dumpbase /some/dir/f` to the flags to write them as `/some/dir/f.loop` instead. |

Permuter weights for natural rewrites: a `[weight_overrides]` table in
the directory's `settings.toml` sets each randomisation pass's weight
(`permuter.py --help=randomization-passes` lists them). Group 3ak set to 0
the passes whose finds are never natural C (`perm_add_mask`,
`perm_xor_zero`, `perm_mult_zero`, `perm_factor_*`, `perm_dummy_comma_expr`,
`perm_add_self_assignment`, `perm_duplicate_assignment`, `perm_remove_ast`,
`perm_empty_stmt`, `perm_sameline`, `perm_float_literal`,
`perm_var_cond_block`), raised the statement and declaration reorders (30,
20), `perm_refer_to_var` (20), `perm_split_assignment` and
`perm_ins_block` (15), and ran `-j4 --best-only --keep-prob 0.7` for 90
minutes (70k to 140k iterations a function). It matched chunk_38's
`MotoBase::Reset`; the other finds still needed checking (copies set on one
path, a variable read before it is set). A permuter score under the base's
can still be more off aligned: check every find with `tools/try_func.py
--aligned` (chunk_27's `func_80048494`, score 90 to 70, 6 to 10 aligned).

Keep a scratch copy of the chunk and try several versions of a function
in a row (`tools/try_func.py NAME /tmp/x/chunk_00.cpp`): the file must
have the chunk's name, so the right compile command is picked.

## Compilers and flags

### Find the compiler first

Code that was built apart can have another compiler than the executable
it's linked into, and no amount of source reshaping fixes the wrong one.
When a function resists in ways that look structural (a loop compiled
differently, registers wrong everywhere), compile it with the other
candidates before going on:

```sh
tools/try_func.py NAME --gcc 2.91.66
tools/try_func.py NAME --gcc 2.95.2
```

A function that matches with only one compiler decides it; the rest of
the file must still match with it. **Case:** the game's sound engine is
GCC 2.91.66's (`SoundSlot::Of` and `SndNote::Rate` only match with it),
the boot executable's compiler, not the game's 2.95.2. Before that was
found, `SndNote::Rate` took a long search of source shapes under 2.95.2
that got within two instructions and no further; under 2.91.66 it
matched with the second form tried
([issue-1-langimg-sound.md](matching/issue-1-langimg-sound.md)). Such code
goes in `lib/` with its own settings ([libraries.md](libraries.md)).

The game was once thought to come from two compilers, its classes 2.95.2's
and the plain functions between them 2.91.66's (`CName::Equals` matched
with 2.95.2 first, [issue-3-langimg-chunk02.md](matching/issue-3-langimg-chunk02.md)).
Every source of the game now matches with 2.91.66 (2.95.2 changes chunk_02,
02a and 02d throughout):
one compiler, and one set of flags but for a few files
([source_files.md](source_files.md), "One command line", has the survey and
the exceptions; the Makefile's `langimg_CFLAGS`).

| Code | Compiler | `-G` | Flags | maspsx |
|---|---|---|---|---|
| `LANGIMG.DAT` (`src/langimg`) | GCC 2.91.66 | 8 | `-fmove-all-movables -fwritable-strings` (split addresses) | `--expand-div --div-no-checks --small-externs=...` (each file's) |
| `LANGIMG.DAT`'s `-G0` files (chunk_44b, 52, 71b, 72d, 72b, 72c, 73, 74b, 74c) | GCC 2.91.66 | 0 | `-fmove-all-movables` | `--expand-div --div-no-checks` (the memory card's chunk_72b, 72c and 73 without `--div-no-checks`) |
| the sound engine (in `LANGIMG.DAT`) | GCC 2.91.66 | 8 (cc1 `-G1024`), chunk_01 0 | `-fmove-all-movables -fwritable-strings` (split addresses) | `--expand-div --div-no-checks` |
| the CD audio (cdaudio.cpp) chunk_01b | GCC 2.91.66 | 0 | (split addresses) | `--expand-div` |
| `SCES_030.37` (`src/sces`) | GCC 2.91.66 | 0 | `-fsigned-char` | `--expand-div` |

All at `-O2`, C++ with `-fno-exceptions -fno-rtti` (chunk_52 with
`-fexceptions`, below), through maspsx (`--aspsx-version=2.79`) and
`tools/maspsx_plus.py`.

### Exception cleanups (`-fexceptions`)

A constructor whose asm ends with a block no branch reaches, `jal` to an
empty function, the base's destructor with 0, a `j` back, and another
`jal` (`Display::Display`, chunk_51's then, chunk_52's now), is egcs's exception cleanup: if a call
after the base's constructor throws, the base is destroyed and the
exception rethrown (`__throw`), `terminate()` if that throws. Only
`-fexceptions` emits it, and only for C++ callees (GCC assumes an
`extern "C"` function can't throw: `Display::Defaults` is a method), and only
with a real base class whose destructor has GCC's mangled name (an asm
label on the destructor loses the cleanup): `Display` on `DisplayBase`,
both real classes since #1471; `__throw` and `terminate` are the game's
own empty functions (strutil.cpp). The regions' table (three words each, ended by -1, -1)
is the 8 words at the start of the game's `.text`: the object's own
`.gcc_except_table`, renamed `.text.startup` (the Makefile's `OBJ_OBJCOPY`),
which `ld`'s script puts before every object's `.text`.
GCC also writes DWARF frame info for every function at the end of `.data`,
which the game doesn't have: `maspsx_plus.py --no-frame-info` drops it.
With `-fexceptions` no other function of chunk_51 changed, so the whole
chunk took it; now Display::Display is in the display's file (chunk_52, whose
other functions don't change either), and chunk_51 is built without it.

### Loop constants in saved registers (`-fmove-all-movables`)

When the original keeps constants (5, -1, 0x400000, /1000's multiplier)
in saved registers through a loop with calls, and GCC loads them where
they're used, the chunk was built with `-fmove-all-movables`: loop.c then
hoists every invariant, not only the ones it judges worth a register. It
is per chunk (the Makefile's `<chunk>_CFLAGS`), and with it chunk_03,
chunk_04, chunk_05, chunk_09, chunk_19, chunk_20 and chunk_22 matched
functions that had been parked for this (chunk_22's `Scene::SetButtonImage` with no
change to its C), every function already matched in those chunks still
matching. Locals written to hold such constants as a workaround (`int one
= 1;`) go back to literals. A sweep of a chunk's parked functions with and
without the flag (`tools/try_func.py NAME -D NON_MATCHING
--cflags=-fmove-all-movables`) shows which chunks want it. chunk_02,
chunk_06 and chunk_24 have it too (their parked functions got closer,
nothing matched yet), and so do chunk_59, chunk_68, chunk_72 and chunk_74
(chunk_72's `Cd::ReadSectors` from 92 off to 2, chunk_59's `ScreenList::LinkOts`
from 104 to 16), chunk_37 (its new `CModuleMr3::SetupRace` keeps a loop's 4 in
`$s7` with it, from 214 off to 134), chunk_55 (its string-width loop
`Font::LineWidthKerned` keeps -1, -4, 0xFFFF and a base in saved registers: 169
off to 92), and chunk_60 (`WorldView::ReleaseOld`'s constant 1 in `$a2`, 3 off to matching).
chunk_64 takes it too: `Pose::Blend`'s bitfield store masks stay in the
loop without it (262 off; 9 with), and nothing else in the chunk changes. chunk_33 too: `CModuleMr3::Frame` keeps
the 0x42 its loop compares bikes' kinds with in a saved register.
So does chunk_17: `CrashBody::Start`'s points loop stores a constant 1 from
`$t3`, a reload register. Hoisted out of the loop by the flag, the 1 is a
pseudo that gets no saved register (all nine are taken) and is reloaded
at its use; without the flag it's loaded into `$v0` there, and every
`$t` register after it is one off (87 off to matching).
So does chunk_29: `Track::DrawRecords` compares each record's time with -1
through `addiu $t0, $zero, -0x1` and builds two formats' `%hi` in `$t0`
inside its loop. With the flag all three are hoisted and reloaded into
`$t0`, as the original (6 off to 7: the hoisted constants then lengthen the
loop counter's life, and it swaps saved registers with a pointer).
So does chunk_61: `SceneLayer::Draw` keeps its packet codes (0x04000000,
0x66000000, 0x64000000, 0x01000000) and a draw mode mask in saved
registers through its tile loops.
So does chunk_46 (was chunk_47): `TrackSection::Walk`'s first walk back keeps its -1 in `$s1`
(288 off to 243, nothing else in the chunk changing).
The sound engine (the sound engine) has it for its whole library:
`Voice::Collect`'s -1 and -2 (`FreeSlot`'s `ClearFlags`) reloaded into
`$a3` in the slot loop, where two locals holding them (`int none = -1;
int mask = ~1;`) had matched it first (group D1c).
So does chunk_53: its drawing loops compute the depth limit (`len - 5`,
written in the loop's test) in the preheader, after the branch on the
count, which only the flag's hoisting gives (`Model::DrawFT3`).
So does chunk_38 (was chunk_39): `BikeControls::Combos`'s loop over the button sequences keeps
five strength-reduced addresses and its counters in saved and `$t`
registers, which only the flag gives (285 off without it, 3 with).
So does chunk_42: `MotoAi::Speeds`'s loop over the linked bikes keeps 2
and three stack vectors' addresses in saved registers and reloads -1,
0x400 and 1 through `$t0` at their uses, hoisted pseudos left without a
register (333 off without the flag, 61 with; no other function of the
chunk changes).
So does chunk_62: `AnimChannel::IkTurnTwoBones` reloads a bound (0x3FFFF, from a stack
slot), -0x40000 and its tables' addresses through `$t8` and `$t9` inside
its loop, hoisted by the flag and left without a register; without it
GCC loads them in place and has `$t7` free, which it then takes for every
reload (252 off to 130). A spilled value or a constant reloaded through
the reload registers inside a loop is the sign.
So does chunk_56: `RacePanel::SetLapTimes`'s loop over a row's three times keeps
the times' base, `f * 32` and -1 in `$s5`-`$s7` (68 off to 7). Its two
colour words, stored in the two arms of an `if`, are a constant the
flag shouldn't hoist. With the literals it hoists both into saved
registers. One variable set in each arm and stored there (`w = 0xFFFF01;
p->v = w;` / `w = 0xFFFFFF01; p->v = w;`) is set twice, so loop.c can't
move it, and the two stores stay apart (stored once after the `if`, they
are shared).

The flag can apply to part of a chunk only: chunk_52's mesh drawers keep
their packet tags and masks in saved registers (with the flag all six
matched), but the flag breaks chunk_52's matched `Display::DrawAreas`, whose
`%hi` it hoists. The chunk was cut at `Model::DrawCopies`, the first of them,
into chunk_52b with the flag (`config/langimg.yaml`, the Makefile), as
chunk_02 was cut for its compiler.
chunk_54 was cut the same way at `EnvMap::SetMatrix` into chunk_54b: its drawing
loops need split addresses and the flag (without the flag a mask the original
keeps in a register is folded away; without split addresses a scratchpad
constant is folded into an address), and `EnvMap::SetMatrix` needs unsplit
addresses. So does `Model::EnvMapUVs` before it (the same sprite matrix, made
the light colour matrix): its matrices' pointers only match with
`-mno-split-addresses`, so chunk_54b started there. (They were one original
file; it is two objects now, chunk_52a and chunk_54c, for these flags:
docs/source_files.md.) Both later matched split, with the one pointer that
differed, the light's position `gEnvMapLight` passed to `VecSubTo`, declared
small (`extern int D_800CBCA8Small asm("gEnvMapLight");`, as `gFrustumSmall`):
cc1 then writes its address as one `la`, which maspsx expands to an adjacent
`lui`/`addiu` where the original has them, instead of a `lui` the scheduler
moves up.

**A loop made of a goto.** loop.c only works on the loops the front end
marks (`for`, `while`, `do`); a loop made of a label and a `goto` is
none, so the flag hoists nothing out of it. chunk_07b's `SkidMarks::DrawSeen`
(now in chunk_07) matched without the flag and changed with it: its restart
(`for (;;) { for (; i != 0; i--) ...; if (s == p->m_marks && ...) { ...;
continue; } break; }`) had `&p->m_marks` hoisted into a spill slot, where
the original builds it (`addiu $v0, $s6, 4`) at the test. Written as
`again: for (...) ...; if (...) { ...; goto again; }` nothing is hoisted, and
with one loop level fewer the register weights change too: the `do { }
while (0)` a sweep had put around `++n` to rank it into `$s0` came out.

**A goto loop lets CSE follow the jump into the other branch.** The reverse
case: written as a real loop, a branch stops CSE where the goto form lets it
through. chunk_71's `RecordTable::Insert` (now in chunk_70b) searches up or
down a table after a `-1` test of its first entry. The descending search
reads the entry again for its first compare, and the ascending search
compares the value the test read. With the ascending search written as
`up: if (x < a) { ...; goto up; }`, CSE (`-fcse-follow-jumps`, on at `-O2`)
followed the branch into the descending one and reused the test's value
there too, so the file needed `-fno-cse-follow-jumps`. With both searches the
same shape, a first compare and then a `do { } while (~x && x < a)` loop, the
whole file matches with the game's flags. A part that only matches
without `-fcse-follow-jumps` (or `-fcse-skip-blocks`) may have a loop that was
written as gotos.

**One constant left in the loop: a user variable set before a branch.**
With the flag, two compares with the same constant inside a loop share one
hoisted register. When the original hoists one and loads the other afresh
(`addiu $v1, $zero, 1` in the delay slot of the test before the compare),
the second is a local set before that test: `one = 1; if (f && o->m_08 ==
one)`. loop.c won't move a user variable's set that is conditionally
executed and used outside its own block (scan_loop's three cases), so it
stays in the loop and the delay slot filler takes it. chunk_49b's
`CanimBase::Update` (31 off to matching, with its divisor in a local read again
after the calls and the direction read in the test at each use rather than
kept in a local; found with the permuter).

**Hoisted constants that lose their registers: count reload's spill
registers.** When the original keeps some hoisted constants in saved
registers and rematerialises others (`addiu $s3, $zero, 2` in the loop,
`$s3` reused for unrelated values), check the loop dump first
(`tools/try_func.py NAME --cflags=-dL` writes `gccdump.loop` in the
repo root; delete it after): if loop.c moved them all, the difference is
which ones global alloc or reload gave up. A register taken by reload as
a spill register (it shows up loaded with several unrelated values)
kicks out the pseudos global alloc put there. chunk_02's `UiListDraw`
had two spill registers where the original has one. The second came from
an ordering table clamp written as a macro, `OT_Z(1)` = `(1 < len ? 1 :
len - 1)`, which folds the constant into both arms. The original's `z =
1; if (z >= len) z = len - 1;` (an inline taking `z`) keeps `z` in a
register set twice, shifted once after the join. With it the constants
fell into the original's registers (121 to 58 aligned; the function then
matched with statement order).

**Spilled values in each other's registers: reload rotates its spill
registers.** Reload gives each reload the spill register after the one
it gave last (`last_spill_reg` in egcs 1.1.2's reload1.c), in the order
of the insns after sched1. Two spilled values that have swapped
registers (`$t5`/`$t8`) were reloaded in the other order: read the
`.greg` dump (`--cflags="-dg -dumpbase DIR/f"`), list the reloads in
order with their registers, and find the order that gives the original's
rotation. Then move the *set* of the value that must come first above
the other's in sched1's order: a `do { } while (0)` between them is a
barrier sched1 doesn't cross. chunk_63's `Anim::DrawKind1`: `pts =
model->m_14;` written after the `do { last = ng; } while (0);` but
above `last -= 1;` gave `pts` `$t5` and `last` `$t8`, as the original's;
a sweep of the block's statement orders from there went 14 to 13.
Without a barrier: a value computed into a variable set twice (`bias =
-a->m_depthBias; ... bias -= 16;`) isn't raised in sched1, so it and its
load stay at the top of the block; into a variable set once (`nb =
-a->m_depthBias; ... bias = nb - 16;`) its `neg` is raised and sinks to the
block's end with its load, after the other reloads. chunk_62's
`Anim::DrawKind0` (group D80): `a` is then reloaded a second time, as the
original, and the MULSHIFT constants after it get `$s7`/`$t9` (136 to 130
aligned).

**A pointer hoisted into another's register: a second local, set once.**
When the original keeps a stack object's address in a saved register for
the calls before a loop and in the loop, but computes it afresh (`addiu
$a0, $sp, 0x38`) for the loop's other calls, the loop's uses go through
their own pointer declared in the loop: `{ Vec49 *q = &d; f(q, ...); }`.
Set once, the flag hoists it, and it shares the first pointer's register
(the two never live at once). The same pointer set again in the loop is
set twice in the function and stays (one `addiu` too many); set at the
loop's top it's hoisted, but CSE puts it in place of every `&d` in the
loop. chunk_49's `Traffic::MakeWay`, 3 off to matching.

**Hoisted stack addresses set in the wrong order: a pointer local where
the later one is first used.** The flag's hoisted addresses are set in
the preheader in the order of their first sets in the loop. When the
original sets `sp + 0x20` before `sp + 0x30` and ours the other way
round, because the first block using both passes `&c` to the first call
and `&b` only to the second, declare `Vec42 *pb = &b;` at the top of that
block and pass `pb` to its calls: the pointer's set comes first, and set
once in the block it is hoisted into the same register as the other
`&b`s. The same pointer, set just before a call (`pe = &e; f(&w, k, &b);
g(pe, &w, 0x1000);`) and inside an `if` so it stays in the loop, puts the
address's `addiu` before the call, where the delay slot takes it.
chunk_42's `MotoAi::Turn` (5 aligned to 3).

**An address hoisted at some uses and fresh at others: a pointer set
before a branch.** When the original passes the same frame address from a
hoisted (often spilled) pseudo to some calls and as a fresh `addiu` to
others in the same block, the hoisted uses read a pointer that CSE
couldn't fold back into the address: one set in an earlier basic block.
chunk_43's `MotoAi::Ground` (group D44): `MATRIX f;` declared one block
earlier, before the `m_44C` tests, with `Vector3 *ft = (Vector3 *)f.t;`
there, and `ft` passed to the two `VecAdd`s that take the hoisted pseudo,
`f.t` written out for `VecRotateGte` (158 to 135 aligned). Set in the
same block as its uses, CSE replaces the pointer with the address.

**An inline's temporary written out to share a hoisted address.** An
inline's local is a constant address substituted into each use, so it
never joins the caller's hoisted register for the same slot. When the
original reads such a temporary's address from a hoisted register (a
spill, `lw $a0, 0xD8($sp)`), write the inline's two calls in place with
the temporary in a block of its own: `{ Vec42 e; f(&e, a, b); g(&d, &e,
2); }`. Used twice, `&e` is a pseudo merged with the hoisted one, and the
closed block lets a later local take its slot, as the original's frame
does (chunk_42's `MotoAi::Turn`, 8 aligned to 6). A stack address used
once is still built in place (loop.c substitutes a single use back).

**A stack address used once in the loop: a pointer set before the call
ahead of its use.** When the original passes a hoisted register (`addu
$a0, $s6, $zero`) for an address its block uses only once (the call's
destination, read back at its stack offsets) and ours rebuilds it
(`addiu $a0, $sp, 0x20`): loop.c's single-use substitution puts a
pseudo set once and used once back into its use, unless something
between the two may change its source. The frame base is a call-clobbered
hard register in the RTL (`(reg:SI 1 at)`), so a call in between stops
it: `Vec42 *pc = &c; f(&d, &b, k); g(pc, &d, 0x400);`. Left alone, the
pointer (a user variable used only in its basic block) is hoisted and
merged with the other `&c`s' register. Set just before its own call, it
is substituted back (1 off); a pointer passed to the copy too reads the
copy's last words through it; set at the loop body's top, before its
first `if`, it is hoisted too, but its set moves to the preheader's front
(and the object, now in the outer block, may stop sharing a slot); set
after that `if` (maybe never executed), a user variable used in other
blocks is not moved and keeps a register of its own. chunk_42's `MotoAi::Turn`, 3 off to matching.
The same pointer outside a loop (chunk_30's `CModuleMr3::CameraFollow`, no
`-fmove-all-movables`) also stays in a saved register when a call sits
between set and use. The reverse, an address the original hoists that
ours rebuilds at each use, isn't given by a pointer local or an inline's
pointer parameter set to it: both compile the same as `&x` (chunk_43's
`MotoAi::Ground`).

**A copy of a value in each loop's preheader: read the field in the loop.**
When the original copies a value it already holds into another register
before a loop (`addu $t2, $a0, $zero`, the copy used in the loop, the
first register still live), the loop read the value from memory and the
flag hoisted that load: CSE then made the hoisted load a copy of the
first read. A local read once above the loop gives no copy. chunk_49's
`Traffic::IsClear` wraps distances by the lap's length (`t->m_2C`) in two
loops and copies the length into `$t2` and `$t0`, one per loop: with
`t->m_2C` at each use (and only `half = t->m_2C >> 1` read once at the
top) both copies and the entries' count's saved register come out and it
matches (33 aligned to 0). The same goes for a loop bound read from
memory, which the original copies into a saved register (`addu $s1, $v1,
$zero`).

**A sum the flag would hoist: a variable set twice.** The same function
recomputes `lo - m` in each pass (in a branch's delay slot) where loop.c
moves it out: `int a = lo - m; a -= e->m_38;` makes `a` a user variable
set twice, which loop.c leaves alone, and the wrap written out on it (an
inline returning the wrapped value is copied back and forth).

### Global CSE off (`-fno-gcse`)

**Reloads PRE would share: a fresh base, or a store before the read.** A
part that matches only with `-fno-gcse` inside a file built with GCSE
(docs/source_files.md) is often a load the original repeats where PRE
(egcs's GCSE, the `-dG` dump's "PRE: redundant insn") deletes it as
available on every path. Two shapes keep the original's loads with GCSE
on. A field read again through its base read again (`b->m_motor->m_20`,
not `mo->m_20`): PRE turns the second `b->m_motor` into a copy of `mo`,
but the field's load has another base pseudo during that one pass, so it
stays, from `mo`'s register once copies are propagated. And a store
before the read in its block (`b->m_29A = 0;` before `Motor *m2 =
b->m_motor;`, not after): egcs's GCSE treats any store as killing every
load, so the read isn't redundant at the block's start; the scheduler then
lifts the load above the store anyway. chunk_12b's `CobjetMotoHumain::GroundDrag` (both;
now in chunk_09, with the bike file's flags).

**A macro's index shift shared by PRE across its uses: an inline taking
pointers.** A step written as a macro on a variable (`NEXT42(secs, s,
pt)`: `e = &secs[s]; if (++pt >= e->m_count) { pt = 0; if (s) { pt =
e->m_rejoin; s = 0; } }`), used several times in a row, gives PRE the
same `(ashift s 2)` in each: it keeps it in a register of its own and
inserts its value where `s = 0` (an `addu $s4, $zero, $zero` beside the
`s = 0`, the `-dG` dump's "PRE: end of bb N, copying expression"), where
the original computes `s * 20` afresh at each step (`sll`, `addu`, `sll`,
`addu`). The same step as an inline taking the index and the point by
pointer (`NextGate(secs, &s, &pt)`: the addresses are purged back to
registers) is a new expression at each call, and each step's address is
computed again. chunk_42's `MotoAi::Steer` (group D41, 150 to 111
aligned with the loop below); `OPAQUE(s)` before each step instead was
far worse (309), and `-fno-gcse` for the chunk worse still.

**A copy that becomes its source's head: set it after the source's last
read in the block.** After `sn = s;`, CSE puts `sn` in `s`'s class and
makes `sn` the head when it lives past the block and its last use is
later than `s`'s (`make_regs_eqv`); every later read of `s` in the block
then reads `sn`, and PRE can share `sn`'s expressions with them. chunk_42's
`MotoAi::Steer` read `&secs[s]` for the last step's test right after `sn
= s; pn = pt;`: the `-dG` dump had `(ashift sn 2)` at the test, shared
with the gate's `t->m_lists[sn]` (an `addu $a3, $zero, $zero` where `sn =
0`, and the two `* 20`s' saved registers swapped). With the copies after
`&secs[s]` is taken, the test reads `s` (45 to 52 aligned, but 661
built, the original's instruction count less one; a sweep `do` was then
in the way, see "A macro's `do { } while (0)` is a loop"), and from
there the last step through the same inline as the others (`sn = s; pn =
pt; NextGate(secs, &sn, &pn);`) matched it (group D44, 8 aligned in all).

**A quotient in its variable's register: a variable that lives on.**
A division's quotient is always a new pseudo (expand_divmod's
`gen_reg_rtx`), copied into the variable; CSE keeps the quotient as the
class's head, and the variable's reads become reads of it, unless the
variable lives past the CSE block (`make_regs_eqv`, above). So `d = (x
<< 12) / n;` with `d` read only in the next few blocks leaves `d` a
block-local pseudo (the subtraction and shift before it tied to the
loads' register by local alloc) and the quotient a global one. Where the
original keeps the subtraction, the shift and the quotient in one
register that none of them would get as block-locals (`subu $a2, $v1,
$v0; sra $a2; sll $v0, $a2, 12; div $v0, $a0; mflo $a2`), compute them in
a variable that is set again much later: chunk_15's `CobjetMotoHumain::SuspensionPitch`
reuses `t` (the pitch asked for, set to 0 further down) as `t = a - b; t
>>= 5; t = (t << 12) / n;` (one statement each: with `t = (a - b) >> 5;`
the subtraction is a temporary again). The variable is then one global
pseudo across all three, and the combined live range (with the
remainder's register, set by the same `div`) puts it in the original's
`$a2`. A `do { } while (0)` around the clamp after it had to go as well:
the clamp's compare in the loop counts its references twice, and local
alloc gave it `$v0` before the shift's temporary (group D86b, 4 to 0
aligned).

**`&a[i]` and `a[i].f`: the add's operand order.** A pointer to an array
element (`T *e = &secs[*s]; e->m_count`) adds the index's product to the
base as `addu $v0, $t0, $v0` (base first); the member read with no pointer
(`secs[*s].m_count`, CSE still sharing the address between two such
reads) as `addu $v0, $v0, $t0`. chunk_42's `NextGate` (group D44): the
original's three steps all have the product first (14 to 9 aligned).
When the address has to be a pointer (both of its reads shared with no
recompute, where `secs[*s].m_count` and `secs[*s].m_rejoin` in two blocks
computed it twice), write it as integers with the product first: `T *e =
(T *)(*s * (int)sizeof(T) + (int)secs);` gives `addu $v0, $v0, $a2`
(chunk_42's `NextGateFrom`, group D44b, 5 to 4 aligned).

**One field stored off `$sp`, the others through the pointer: pass both.**
When the original copies a vector into a local whose pointer is spilled
(`lw $a1, 0x74($sp)`, copied into `$t2`), and stores the first field at
`0x10($sp)` but the other two through `$t2`, the first store was written
on the local itself: an inline taking both (`VecCopyA42(&a, pa, src)`:
`a->vx = x; d->vy = y; d->vz = z;`). Written out in place, not through
an inline, the source address was the gate pointer's, in other registers
(11 aligned against the inline's 0). `VecCopyL42(&a, ...)` for all three
had PRE keep `&a` in a pseudo of its own. chunk_42's `MotoAi::Steer`
(group D44b): 4 aligned to a match.

**PRE's load in the arms of a chain: each arm a block of its own.** When
the original reads a field after an if/else-if chain only on the paths
of the arms that didn't read it (the other arms jump past the load), PRE
put the load in the arms' blocks. An arm with no code of its own (`k =
50; if (!t) { } else if ...`) is an edge straight to the join, and PRE
puts the load at the join instead, for every path. Setting the value in
the arm (`if (!t) { k = 50; } else if ...`) gives it a block. chunk_30's
`CModuleMr3::CameraFollow` (group D71b): with the kind 0 arms' reads of `c->m_158`
hoisted into one local, the original's 1178 instructions (1173 before), and
the variable whose life that lengthened then spilled as the original's.

**One load block that several arms jump to: a `goto` past it.** PRE here
inserts a load at the end of each predecessor block and never splits an
edge. When the original's arms of a chain all jump to one block holding
the load, and the arms that already have the value jump past that block,
write the block yourself: the value in one variable, set early in the
arms that read it (ending in `goto join;`), and `h = c->m_158;` after
the chain, just before `join:`. chunk_30's `CModuleMr3::CameraFollow` (group D71c):
three copies of the load down to the original's one block (85 to 81 with
`f`'s 0 moved).

**A stepped pointer, not an index, when the original combines givs.**
The loop.c here (egcs 1.1.2's) combines a giv into another only when the
other one's add value is a constant. Stores through `ed[i].m_x`,
`.m_y`, `.m_z` are three givs with register add values (`ed + 0/2/4`),
so they never combine. Through a stepped `ed` (`ed->m_y = ...; ed++`) the
pointer is a biv and the fields are givs with constant add values, which
do combine (the original's `ed` and `ed + 4`, with `m_y` at -2). chunk_64's
`Pose::Blend4` (group D71c): 586 to 580 instructions built (577 original),
though the registers then need redoing.

**A pointer's spilled copy for one branch: PRE's, kept by a set on the
way.** When the original stores a pointer kept in a saved register to a
spill slot right after its set (`sw $s5, 0xDC($sp)`, the last spill slot,
so a late pseudo) and reloads it only in one branch's calls, that branch
read the same address afresh (`&o->m_D4`, where `sp = &o->m_D4` at the
top): PRE replaces the reads with a copy `R = sp` made after `sp`'s set.
gcse's final copy propagation folds `R` back into `sp` whenever the copy is
available at the branch, i.e. unless some block on every path between sets
`sp` or `R`. A register copy into `sp` there doesn't do (`sp = &o->m_D4`
becomes `sp = R`, `sp = sp2` stays a copy, and copy propagation then puts
`R` in every later use of `sp`); `OPAQUE(sp)` does: a set that is not a
copy, in a block before the branch, on every path to it, with the branch
written on `&o->m_D4`. The copy then gets no register and is spilled.
After the asm, CSE doesn't know `sp`'s value, so later `o->m_D4` accesses
through an inline's pointer become PRE's copy too: write those through `sp`
(and the offset-0 field on `o`). chunk_18's `CrashBody::Move` (group D78b,
12 to 6 aligned, then a match).

**A global's load that reload_cse makes a copy: `OPAQUE` on the stored
value, dead after the asm.** When the original steps a global just
stored (`gPacketNext = q; ...; gPacketNext += 8;`) through a copy of the
stored register (`addu $v0, $v1, $zero; addiu $v0, $v0, 8`), its load
survived CSE and reload_cse replaced it with the register holding the
stored value. Ours has CSE fold the load into `q + 8`. A volatile asm
doesn't stop cse2 and a memory clobber also empties reload_cse's table
(an `lw` either way). `OPAQUE(q);` after the store, with `q` read
nowhere after it: CSE sees `q` set anew, so the memory is no longer in
`q`'s class and the load stays; the asm isn't volatile and its output is
dead, so flow deletes it before reload, and reload_cse, finding `$v1`
still the stored value, makes the copy. A volatile `"+r"` asm keeps the
load too, but sets `$v1` for reload_cse (an `lw`). The load's pseudo
must not end up in the stored value's register (the copy is then a no-op
and deleted): an unrelated statement before the step moved it in sched1.
chunk_69's `MenuBdVitesseDraw` (group D82, 24 to 19 aligned and then a
match with a `do`'s loop notes removed: "Statement order", the loop
notes as scheduling barriers). chunk_52's `Display::DrawArea` (group D82,
28 aligned to a match): `OPAQUE(q)` after each branch's packet end is
stored keeps the next link's `(mem)` input as well as the last step's
load, and both become reload_cse's copies; with the packet pointer a
block-local of each branch, four older workarounds were no longer needed.

**A table's `%hi` shared by PRE across an `if`.** When a global array is
read inside an `if` block and again after the join, PRE can hoist one
`lui` above the test and keep it in a saved register for both. If the
original has its own `lui`/`addiu` at the later read, compute that
read's index into a local first (`i = (x >> 1) + 0x800; return T[i];`):
chunk_42's `SlopeAngle` (in `MotoAi::Turn`) then builds the table after
the index, as the original, and the block keeps its own `%hi` (34 to 32
aligned; `(&T[0x800])[x >> 1]` also gave a separate `%hi` but folded the
0x800 into the `%lo`).

**Copies of a loaded pointer: the global read again, PRE's.** When the
original copies a pointer it just loaded from a global for the next uses
(`lw $a2, gPacketNext; ... addu $t3, $a2` for a link, `addu $v1, $a2;
addiu $v1, 0xC` for the step) where GCC uses the loaded register, the
source read the global again at those uses, and PRE replaced each read
with a copy (the loaded register was still live, so local alloc couldn't
tie them). Nothing between may store to the global: a store through the
pointer with no offset (`p[0] = ...`) may alias a scalar global and the
read is a real reload; stores to a struct's fields, or off the pointer
with offsets, can't. chunk_58's `StartLights::Draw` (group D20e): each draw
area's words stored through `struct Area58 { u_long m_00, m_04, m_08; }`
(or as `q[1]`, `q[2]`), then `ADD_PRIM(gOt + 1, gPacketNext);
gPacketNext += 12;` gave both copies (73 to 70 aligned).
A global passed straight to an asm's `"r"` input stays a memory operand
of the asm (`-dS`) and reload loads it right in front of the asm, after
whatever the other inputs computed: there the link's copy came after
`gOt`'s `addiu`, leaving the load's delay slot empty. Read into a local
first (`u_long *ot = gOt; u8 *pn = gPacketNext; ADD_PRIM(ot + 1, pn);`),
the copy sits between `gOt`'s load and its add, in the slot (70 to 61,
group D20f).

egcs's global CSE (`-fgcse`, on at `-O2`) can make two copies of a pointer
one: after `r2 = r; ... p = r2;` it knows `p`, `r` and `r2` equal across the
loop body's branches, and the next step `p = r + 13` comes out from `p`
(`addiu $a3, $a3, 0x34`). When the original steps from the register it
copied (`addiu $a3, $t3, 0x34`), and no placement of the copies changes the
end (statement swaps, `do { } while (0)`, identity inlines, linking through
another copy all leave it), try `--cflags=-fno-gcse`. **Case:** chunk_54's
double-drawn loops: `Model::DrawGT4Env` and `Model::DrawG4Env` matched with no change
to their C (16 and 74 off), `Model::DrawFT4Env` from 169 to 4, and the others to a
few registers, which statement order then gave. chunk_12's `CobjetMotoHumain::GroundDrag` reads the motor's
flags twice, in two tests on paths that join (`if (f & 1 && x) ... else
if (~f & 1 ...)`), where GCSE keeps the first load's register for the
second: with the flag 290 to 130 off, its size right; cut into chunk_12b
(only `CobjetMotoHumain::Move` after it changed, so chunk_12c goes on without it). It
matched later with the flag and then with the bike file's GCSE on (now in
chunk_09): see "Reloads PRE would share" below. Their matched neighbours
`Model::DrawGT4Cell` and `Model::DrawF4Cell` change with the flag, so the chunk was cut
at `Model::DrawF3Env` into chunk_54c (`-fmove-all-movables -fno-gcse`). chunk_36
was cut the same way at `CModuleMr3::EndUpdate` into chunk_36b (`-fno-gcse`): its
search of a list reads the list's address again after the search's join
(`lw $v0, 0x1E3C($t0)`), where GCSE keeps it in a register from before the
loop. With the search written as the original's rotated loop, it matched
with the flag alone; the functions after it match either way, and
`CModuleMr3::EntryFollowTrack` before it only without. Then `CModuleMr3::EndMenuRanked` matched
only with GCSE on, so chunk_36b ends after `CModuleMr3::EndUpdate` and chunk_36c
(chunk_36's flags) goes on from `CModuleMr3::StartIdle`, the .rodata (the parked
`CModuleMr3::RaceReset`'s) with it. And chunk_22 at its last
function, `Scene::BindPages`, into chunk_22b (`-fmove-all-movables
-fno-gcse`): after a lookup the original loads the records' table again
in the found branch and after it, where GCSE moved the load above the
branch (into the found entry's load delay slot, one instruction early to
the end: 194 off); with the flag it matched, the record written in place
(`s->m_A7C[i].m_60 = e->m_04;`, not through a pointer local). The other
functions of chunk_22 are further off with it. And chunk_45 at
`Ease::Step` into chunk_45b (`-fno-gcse`, that function alone): a test
`(a && t2 < cur + step) || (t2 < cur && cur + step < t2)` followed by
`v = cur + step` after the join, where GCSE reuses the test's sum for `v`
and then folds the taken branch's `cur + (tgt - cur)` to `tgt`; the
original computes the sum again at the join. A `?:` form had hidden it
(right sums, wrong jumps); the `||` form with the flag matched once its
registers were fixed. Check such a flag with the form the jumps need,
not only the form that came closest without it. A
`tools/try_func.py NAME --cflags=-fno-...` sweep over the `-O2` passes'
switches (`-fno-gcse`, `-fno-rerun-cse-after-loop`, `-fno-cse-follow-jumps`,
`-fno-cse-skip-blocks`, `-fno-regmove`, `-fno-schedule-insns`, ...) is cheap
when a function is a few registers off in a way no source change moves.
It is worth running over every parked function of a range, not only the
close ones: over chunk_57 to chunk_74's 55 (twenty flags each, a loop of
`tools/try_func.py NAME -D NON_MATCHING --cflags=$flag` under `xargs -P4`,
about 25 minutes), the large wins were on far-off functions:
chunk_61's `TrackCam::Update` from 368 off to 46 with
`-fno-expensive-optimizations`, chunk_60's `WorldView::AddSector` from 121 to 24
with `-fno-rerun-cse-after-loop`, both with no change to their C; none of
the 4-off ones moved. Both were then cut (Group 5, wave 6): chunk_60 on
both sides of `WorldView::AddSector` (chunk_60b, `-fno-rerun-cse-after-loop`;
chunk_60c after it, as the flag made the parked `WorldView::MakePackets` much worse),
chunk_61 at `TrackCamAtPoint` (chunk_61b), with the flag on chunk_61 itself,
since the functions before `TrackCam::Update` it changed are none. With the
flag and their C revised, 14 and 19 off. **Sweep again after the C changes:** chunk_60b's
flag stopped helping once `WorldView::AddSector`'s C was revised; dropped (Group
5ad), the plain C matched, where with it the best was a workaround one
instruction short. A flag found on old C is a guess about that C. The same sweep over chunk_02d
to chunk_14's twenty parked functions (group 1r, nineteen switches, one
compile at a time, a few minutes) moved none by more than four aligned
instructions, except chunk_07's `Particles::Draw` under `-fno-gcse` (195
to 171 aligned, with more opcode runs out of place, so not a lead); what
is left there is source, not flags.

To see which functions a flag changes, the matched ones needn't have their
`.s` files restored: compile the chunk's source twice with its own command
(`make -n` of its `.o`), the flag added the second time, and compare each
function symbol's words in the two objects, a word with a relocation on it
and a `j`/`jal`'s target masked (`objdump -dr`; otherwise every function
after one that changed size differs in its absolute jumps). The functions
still in INCLUDE_ASM come out the same, and with `-D NON_MATCHING` the
parked ones are compared too.

CSE's path following (`-fno-cse-follow-jumps -fno-cse-skip-blocks`, both:
either alone changes nothing) is the same kind of switch. **Case:**
chunk_72's `Card::CharToSjis` (a character's glyph) sets one of two locals in
each arm of an `else if` chain, then tests one of them; with path
following on, cse knows the tested local is 0 after the digits' arm and
sends its jump straight to that ending, dropping the arm's own `range =
0` and its jump. With the pair it matched (Group 5, wave 7, from 23 off),
the endings written as one result variable set in `if (punct != 0) ...
else ...` and returned. Only three of the chunk's 59 functions changed
with the flags, none of them its neighbours, so it is a one-function
chunk, chunk_72b.

`-fno-cse-follow-jumps` alone does change code when a jump's target arm
reads memory a load before the jump already read: with path following
CSE carries the load's register into the arm (the jump's label has one
use), without it the arm loads again, and GCSE won't merge the two when
their addresses are written differently (`4($a0)` and `0($t0)`, the same
entry through the group and through a pointer). **Case:** chunk_71's
`RecordTable::Insert` (a name added to a group, from 72 off to 2): its
descending search loop, in the `else` of the mode test, starts with `lw
$v0, 0($t0)` where GCC reused the `-1` test's `$v1`. Only that function
in the chunk changed with the flag (with `-fno-cse-skip-blocks` too a
matched one breaks), so the chunk takes it.

GCSE's PRE can also keep a load alive across a whole function: a pointer
read from a struct after the last store of a block, on a path with no
store to the end, is copied to a register there and reused at the end
instead of reloaded, and every register after it moves. Read it into a
local before that store and its value dies at the store (2.91.66's GCSE
kills every memory load at any store). **Case:** chunk_24's
`CModuleGameMenu::Frame`, the scene's pointer read for the mode's tests before
`o->m_15C = 1` (576 off to 234 with that alone; the original reloads the
pointer at the end, `lw $a1, 0xA0($s1)`). When the first difference is
an instruction out of place near the start of a long function and
`-fno-gcse` fixes it, look in `-dG`'s dump for `PRE: ... copying
expression` lines: they name the load that's being kept.

To keep PRE off one read without a flag, read it through a copy of the
base pointer (`g = h;` ... `g->m_00`): GCSE doesn't take `g->m_00` for
`h->m_00`, so that read is reloaded on every path, with no copy of the
earlier load. A permuter find, and a workaround (comment it); it helps
only when the original reloads there too. **Case:** chunk_60b's
`WorldView::AddSector` (12 off aligned to 5, but one instruction short: the
original reuses the earlier load on one path, without PRE's copy).

PRE's reaching register can also make every read of one field a single
pseudo over the whole function, where the original's loops each have
their own (`PRE: ... reaching reg is N` in `-dG`, set at every read).
A `volatile` read is not an expression GCSE takes, so reading the field
once through a cast (`int n = *(volatile int *)&g->m_n;`) gives that
loop its own pseudo; a plain reread kept in the same local after each
call (`n = g->m_n;`, the call may change it) then shares it. **Case:**
chunk_59's `ScreenList::Place` (group D15): the two update loops' counts in
`$v1`, the searches' in `$a1`, 8 aligned to a match with the cast on
the first update loop's entry read (on both also matches; on the second
only, or on neither, 3 aligned). A cast on every read of the loop keeps it, but then
pins the reread below the counter's increment. The real shape (#1617): each
update loop read its count before the store that precedes it (`m_ots = 0`),
not after; read after the store, PRE joined it to the searches'.

The other way round, a field the original reloads after a call may be one
the source simply reads in each test, PRE making the reload. A flags word
tested before and after two calls (`if ((m->m_494 & 0x202) != two)
{ ... calls ... } if (m->m_494 & 0x202) ...`) read again in each `if`
loads it again on the path through the calls only, where PRE puts it: in
the shadow of the block's last `mult`, and the next test's `andi` stays
after the join label. Kept in a local `f` and reloaded by hand (`f =
m->m_494;` after the calls), PRE copies the whole `f & 0x202` into the
fallthrough block instead, and the scheduler hoists it above the sum
into another register. **Case:** chunk_42's `MotoAi::Speeds` (34 off, 2
aligned, to matching; a `do` around the hand reload had got it from 5).

The same over a long stretch: **one register for a field at many reads
far apart, all written as the plain read.** When the original loads a
field (`o->m_race`, `lw $a3, 0x378($s4)`) into the same register in
block after block, reloads it only on the path through a call inside a
loop, and copies it where an inline takes it as its parameter (`addu
$a2, $a3, $zero`), every one of those reads is PRE's reaching register:
one pseudo, with every block's conflicts, so global alloc gives it the
register the busiest block leaves free. A local holding the field (`r =
o->m_race;` before the counts, again after the call in the loop) splits
it: the local's pseudo and PRE's (for the reads the local doesn't
cover) each get a register of their own, PRE's copy of the local
conflicts with it, and the inline's copy of a plain local is folded
into the load by combine (a copy survives only from a hard register or
PRE's register). Written `o->m_race` at every read (`o->m_race->CountKind(
1) + o->m_race->CountKind(2)`, `&o->m_race->m_entries[k]` in the loop,
no reload after the call: PRE inserts it), everything joined the one
pseudo and took `$a3`. **Case:** chunk_36c's `CModuleMr3::RaceReset` (group
D46), 18 aligned to 2 (then matched with one pin); the same reads had
been tried one place at a time, which always left a local or a PRE
copy beside it.
When the original's reload sits oddly early or late in a block that ends
at a join, try the field read in place.
The same goes for products: when the original starts some multiplies only
after the first stores, those products were written in the stores, not
in locals before them. **Case:** chunk_58's `Mr3Pic::Update` (eight
interpolated shorts) matched with the first five products in locals and
the last three in their stores (Group 5ad, from a permuter hint that
inlined one).

When the original computes an address for each small struct a run of
stores fills (`w + i*60 + 0x28`, `+ 0x34`, `+ 0x40`, each its own
register, before any store), the stores went through an inline taking
the struct's address (`SetPl65(&w->m_28[i][k], x, y, z)`): each call's
pointer argument is a pseudo of its own, where plain field stores share
one row base. A value read back from the struct it was just stored in
can matter too: from a local `r = ratan2(...) * 2`, GCC folds
`(r / 2) & 0xFFF` into the raw angle; written `p->m_38 = ratan2(...) *
2;` and indexed by `(p->m_38 / 2) & 0xFFF`, it keeps the doubled value
and gives the original's `sll 1`, `andi 0x3FFC`. **Case:** chunk_65's
`Backdrop::SetView` (80 aligned to 0, Group 5ae; chunk_06's matched
`Frustum::Transform` sets the same planes this way). Look for the same code
already matched elsewhere in the game: its shape is often the answer.

**A junk assignment from the permuter can point at a statement split.**
In chunk_60c's `WorldView::MakePackets` the permuter's best, `pk[1] = par = c0 |
code << 24` (an unrelated variable), only made the or's value a pseudo of
its own; `c0 |= code << 24;` as its own statement after `c0 = c[0];`, then
`pk[1] = c0;`, matched (50 aligned to 0, Group 5ad).

**Long permuter runs: half with the junk passes off.** A `[weight_overrides]`
block in the run's settings.toml can set to 0 the passes whose finds can't
be kept (`perm_add_mask`, `perm_xor_zero`, `perm_mult_zero`,
`perm_dummy_comma_expr`, `perm_add_self_assignment`, `perm_empty_stmt`,
`perm_sameline`, `perm_pad_var_decl`, `perm_var_cond_block`,
`perm_duplicate_assignment`, `perm_float_literal`, `perm_factor_*`) and
raise reordering, commutation, conditions, splits and variable reuse;
with `--keep-prob 0.4` it wanders further from the base. Group 5ag ran
ten near misses 45 minutes each way at `-j4` (33k to 124k iterations a
run): the natural half didn't find anything the default half missed, and
neither matched anything. Read every better score against the asm: by
our count most were no better (the permuter's score isn't the aligned
count), and the rest read uninitialised variables, store twice or drop a
store. One such, a redundant `need1 = 0` before `i = need1 = 0`, took
chunk_59's `ScreenList::Place` from 16 aligned to 9. That isn't natural C,
but it shows which register sharing the original has.

A byte field the original loads once with `lbu` and sign-extends in a
register (`sll`/`sra` 24) at each signed test is read through PRE too:
the field is `s8`, and each test reads it fresh (`kind = b->m_58;` just
before the test, or `(s8)b->m_58` in it), PRE sharing one zero-extended
load and reloading only on the paths with a store in between. A test
that wants the unsigned byte (`kind` 1 or 2, `lbu` then `addiu -1`,
`sltiu 2`, no sign extension) is `(u8)(b->m_58 - 1) < 2`: a local `u8`
or `int` set from the field gets a load of its own (`lb` for the `int`).
**Case:** chunk_12c's `CobjetMotoHumain::Springs` (6 aligned and one instruction
short, to matching).

`-fno-rerun-cse-after-loop` (the second CSE pass off) is the same kind of
flag. **Case:** chunk_49's `CanimBase::Update` from 105 off to 31 with no change
to its C, `CanimBase::NextKey` and `CanimMove::Update` closer. To find where to cut,
compile every function of the chunk with and without the flag, the matched
ones' `.s` files restored from git for the test (`git log --diff-filter=D`
on the chunk's `asm/` directory gives the commits that deleted them):
every function it broke came before `CanimKey::CanimKey`, and from there on no
matched function changed, so one cut made chunk_49b
(`-fmove-all-movables -fno-rerun-cse-after-loop`).

### Unsplit addresses (`-mno-split-addresses`)

GCC 2.95 splits an address into `lui %hi` and `addiu %lo`, separate
instructions the scheduler can move, for example the `lui` into a branch
delay slot. The game's code has the address as one `la` macro, expanded by
the assembler, which never goes in a delay slot. **Case:** `SndEngine::SetOutput`
(`if (mode == 0) p = A; else p = B;`) had `lui` in the `bnez` delay slot;
with `-mno-split-addresses` the slot is a `nop` as in the original. The
flag changes no matched function of the game. chunk_11 is the exception in
chunk_07 to chunk_12: `CobjetMotoHumain::SpeedTimers` loads an address as `lui $v0, %hi;
addiu $t5, $v0, %lo` (two registers, so split), and the chunk is now built
without the flag. A `la` in a parked function's diff where the original has
the two halves in different registers is worth a `--cflags=-msplit-addresses`
try. chunk_08 is built split too: `RiderState::AnimRide` has the sine table's
`lui %hi` and `addiu %lo` apart in one register, scheduled around other
instructions (a `la` keeps them together). The boot executable stops
matching with it, so it keeps GCC's default.
When only one function of a chunk wants the other setting, it isn't a
reason to cut it out: one original file was built with one command line
(docs/source_files.md), so the C of one side isn't the original's form.
`tools/flagtest.py` lists the functions that change; make those match with
the file's flags. chunk_07's `SkidMarks::DrawSeen` splits `Vrm::s_table[46]`'s
halves, but `SkidMarks::Cull` before it and `RandomFractionsInit` after it
had the `la`s, so they were three objects (chunk_07, 07b, 07c, group D22b).
Built split, the two `la`s are a global declared small (`(Frustum
*)&gFrustumSmall`; `gRandomFractions` through the file's `short`
alias, though the file defines the array), and the particles' file is one
object (see "A loop made of a goto" for `SkidMarks::DrawSeen`'s
`-fmove-all-movables`).

In a chunk built with split addresses, a global *pointer* read as a
plain variable is still one `lw` macro: the assembler expands it with
both halves in the destination (`lui $t0`, `lw $t0, %lo($t0)`). When the
original has the `%hi` in a register of its own (`lui $v1`, `lw $t0,
%lo($v1)`), declare the global as an array and read its element 0
(`extern u8 *D_800CC088[];` ... `D_800CC088[0]`): GCC then computes the
address, splits it into a `%hi` pseudo, and the `%lo` folds into the
load. chunk_37's `CModuleMr3::PlacesLayout`, 5 to 1 aligned (and matched with the
font table as one `la`, group D10, "Reading the scheduler's decisions"). A pointer to the
global (`u8 **pg = &D_800CC088; g = *pg;`) folds back into the macro.
(`D_800CC088` and the other entries read this way are now loading.h's
`Vrm::s_table[22]` and so on: an element of the whole table gives the same
split, so the second names went.)
The same declaration fixes a scalar that the original loads with
`lui`/`lw` though it's small enough for `$gp` (declared `extern int x;`,
GCC makes it `$gp`-relative): chunk_34's `CModuleMr3::RaceOver` reads
`gGameBonus` and `gPlacePoints` that way, 215 to 170 aligned with both as
tables (group X1).

### Small globals (`$gp`)

Whether a piece of code uses `$gp` at all tells its `-G`: the game's sound
engine reads its small globals with `%gp_rel`, the next file (chunk_01)
reads the same globals with `lui` + `lw`, so it was built with `-G0`
(`SndWorldNoteLoop` matched with `--cflags=-G0`).

The game reaches every variable of 8 bytes or less through `$gp`
(`%gp_rel`), from every file. maspsx alone only does that for the
variables the file defines, so an `extern int x;` came out as `lui` + `lw`.
`tools/maspsx_plus.py` (the Makefile's maspsx) also treats a declared
variable as small when GCC's `.extern x, SIZE` says so. For that GCC must
know the size: declare a small global with its type (`extern int x;`),
not as an array of unknown size. Arrays and structs over 8 bytes are
reached with `lui`/`addiu` as before. **Case:** `Voice::KeyOff`,
`SndEngine::Quit`.

Not every file was assembled that way. The 2.91.66 helpers in chunk_02b
reach most of the game's small globals with `lui` + `lw`, although they
are in `.sdata` and the file is `-G8`, and only two (`gCobjetAngleLast`,
`gCobjetMatrixDepth`) with `%gp_rel`: their assembler knew only the sizes of what
the file defined. chunk_03 is the same with `gBlinkTime` and `gCobjetRefs`.
`-G8` matters even where nothing is small: GCC then emits a global it
might reach through `$gp` as one `lw` macro, so the loads look unsplit
whatever the address mode, and only `-G8` with split addresses matched
all of chunk_03 (`CobjetText::Align`'s jump table needs split addresses;
`-G0` with split addresses broke the global loads). `--small-externs=gCobjetAngleLast,gCobjetMatrixDepth` (a per-chunk
maspsx flag) makes only those small. Both GCC versions emit `.extern`
with sizes, so this isn't the compiler's doing.

Under split addresses a global declared with a size of 8 bytes or less
(`extern int gHudTextObjects;`) is still one `la`, which stays out of delay
slots; declared as an array of unknown size it's split and scheduled.
chunk_45 has both (`HudStaticFini`, `Sfx::Quit`). A call whose
delay slot is a `nop` after an address argument built with `lui`/`addiu`
is the sign (chunk_35's `CModuleMr3::RaceStart`: `extern int gMr3PlaybackPath;` passed
as `&gMr3PlaybackPath`). chunk_33 passes
chunk_06's racer (`gFrustum`) as one `la`: declared `extern int` and
passed as `(Racer *)&gFrustum`, as a `Racer` it was split
(`CModuleMr3::ScanGround`, `CModuleMr3::MarkObjects`). chunk_72 reads most
of its globals split, a few through `$gp`: the split ones are declared as
arrays of unknown size and used as `x[0]`. The registers tell which: a
global loaded with `lui $v1` and `lw $v0, %lo(x)($v1)` is GCC's split (an
array; chunk_36's `CModuleMr3::WrongWay` also loads a field between the two
halves, which only the split gives); with one register, `lui $a0` and `lw $a0, %lo(x)($a0)`, it's the
assembler's expansion of an `lw x` GCC emitted for a global it thought
small (a scalar; chunk_71). Worth checking first when a parked function's
registers are off around a global's load: chunk_72's `gSeriesTable`
(`lui $v0`, `lw $a0, %lo(gSeriesTable)($v0)`) was still `extern int *`;
as `extern int *gSeriesTable[]` read as `*gSeriesTable[0]`, `GameState::SeriesNext`
(32 off) and `GameState::SeriesStart` (14 off) matched. chunk_71's
`GameStateCurrentName` the same (`gTrackList`, read as a pointer elsewhere in
the chunk, got an array alias of its own), with a local table's lookup
then taken into a variable before it's used in the address (`int j =
t[...];`, the permuter's find; 35 off to matching). chunk_52's `Display::Flip`
too: the buffer's end and start (`lui $v1`, `lui $a0`, `lw $a2, %lo`,
`lw $a1, %lo`, the first `lui` in a branch's delay slot) through array
aliases declared beside the scalars (`extern u8 *gPacketNextArr[]
asm("gPacketNext");`, read as `[0]`), 32 off to matching.

chunk_38's `CModuleMr3::BikeDraw` has both kinds in four instructions: the clut
loaded with `lui $v0` / `lw $v1, %lo(D_800CC2A8)($v0)` (`extern int
D_800CC2A8[]`, read as `[0]`) and then the sprite's address kept in
`$s4` as one `la` (`(EnvMap *)&gEnvMapIndex` through envmap.h's `extern
int gEnvMapIndex`, where a struct declaration split it).

A function that matches only with `-mno-split-addresses`, in a chunk where
that flag breaks a matched function, often needs only one address unsplit:
declare that global small (`extern int x;`, used through `&x` and a cast)
in place of the flag. chunk_24's `CModuleKeep::CModuleKeep` and `ModuleRunner::Tick`
matched that way (`gCModuleKeepVtable`, chunk_74's `gTimer`), and chunk_24's
`CModuleGameMenu::Start` went from 20 to 13 off (`gGameSound`, a `Seven` copied
through `*(Seven *)&gGameSound`).
chunk_29's `Track::DrawRecords` picks a records table in an `if`/`else`, each
arm `&gGameRecords[gGameTrack]` (`Best29 gGameRecords[]`). Split, the first
arm's `lui` went into the `bne`'s delay slot and the arms came out two
instructions shorter. With both tables declared small through asm labels
(`extern int gGameRecordsSmall asm("gGameRecords");`, used as `&((Best29
*)&gGameRecordsSmall)[gGameTrack]`) it went from 261 off by position to 6. One
table alone gave 256. The same for a table of function
pointers whose address the loop pass hoists: chunk_53's code loops keep
it in a saved register built as `lui $s5` / `addiu $s5, $s5` (one `la`);
as an array GCC split it with the high half in `$v0`. `extern int
gModelDrawByKind;` and `((FaceDrawFn *)&gModelDrawByKind)[n & 0x3F]` matched
`Model::DrawFaces` (and fixed the table in the parked `Model::DrawCells`).
That was the files' -G8: since draw.cpp and motobase.cpp give cc1 -G1024,
their sized tables are small data to it too, one `la` each, and
`gModelDrawByKind` and `gRevsSpeedTables` are declared as the tables they
are (#1816).
The sign of it can be a delay slot: with split addresses the filler puts a
`lui` from the branch target in a `bnez` slot, which one `la` can't fill.
**Case:** chunk_48's `TrackPathPoint::Between` sets two planes' normals to two
statics' addresses after their guards (`if (!g) g = 1;`, a local static
with an empty constructor); split, the second guard's slot took
`lui %hi(gTrackAroundNormal1)`. `extern int gTrackAroundNormal1, gTrackAroundNormal2;` (`(Vec48
*)&gTrackAroundNormal1`) matched it, where `-mno-split-addresses` broke three of
the chunk's other functions. An unconditional `j` does the same: chunk_61's
`TrackCam::Update` jumps to the end of its switch, where the first call passes
the racer `gFrustum`; as `char gFrustum[]` the slot took its `lui`, as
`extern int` (`&gFrustum`) it keeps the original's `nop`.

A split address's high half is a value to CSE like any other: across a
call in one extended block it can end in a saved register. chunk_46's
`BikeSound::Update` passes the voices' bank `gSndWorld` to four calls; GCC
kept the first one's `lui` in `$s1` for the later ones, which pushed every
saved register one along (the original builds the address again for each
call, or once in the block where two calls share it). A second name for
the same address for the later calls (`extern u8 D_800D11D0b[]
asm("gSndWorld");`) is a different `symbol_ref`, so CSE doesn't share
the high half, and the saved registers come out as the original's.

The other way round, a chunk built with `-mno-split-addresses` because a
function or two needed one global unsplit can turn out to be split
addresses throughout: chunk_06 was unsplit for its static racer's `la`
(`FrustumStaticFini`, `FrustumStaticInit`), but `Frustum::Transform` reads the sine
table with a hoisted, spilled `%hi`, which only split addresses give.
With the racer declared small, the chunk matched split, and its parked
`Frustum::Setup` (47 off) matched with no change (wave 2). A `lui` with a
bare constant (`lui $t2, 0x800C`) in splat's output is a `%hi` too far
from its `%lo` for splat to pair them.

Where the rest of the chunk needs the global with its real type, a second
declaration of the same symbol through an `asm` label is the small one:
`extern int D_800D4898_s asm("gGameState");`, passed as `(Card72
*)&D_800D4898_s`. chunk_72's `Game::Init` passes the cards' state to
`GameState::Reset`: as one `la` its address can't go into the call's delay
slot, which takes the constant set after it, as the original's.

### Arrays small to cc1 only (`-G` for the compiler, not the assembler)

cc1's `-G` does more than choose `$gp`: a global of that size or less gets
`SYMBOL_REF_FLAG`, and mips.h then costs its address (`la`) one
instruction instead of two. CSE rewrites a constant address as another
register plus an offset (`la x+6` as `addiu $a0, $v0, 6`) only when that's
cheaper, so with the flag each address keeps its own `la`. The assembler
decides `$gp` on its own (maspsx's `-G`, from GCC's `.extern x, SIZE`), so
cc1 can be told the arrays are small while they're still reached with
`lui`/`addiu`: a `-G` in the chunk's CFLAGS comes after the Makefile's on
cc1's command line and leaves maspsx's alone. **Case:** the sound engine's
loops over its slot array (`SndEngine::s_slots`, 600 bytes): each field's pointer
is loaded with its own `la` in the original (`la D_800CA0FE` for
`&SndEngine::s_slots[0].unk6`). With `-G1024` for cc1 (`-G600` is the least that
does it: the array's size) `SndEngine::FreeAll` matched at once, with the
freeing written as an inline (`FreeSlot`), and `SoundSlot::Collect` went from
17 to 5 aligned with the slot pointer everywhere; nothing matched in
the sound engine changed. It replaced chunk_00c's `-fno-rerun-cse-after-loop`,
which had got `SoundSlot::FreeAll` its `la`s by keeping CSE's second pass from
seeing them together (group D1b).

Outside the sound engine it does little. Group X1 built every chunk with parked
functions with a cc1-only `-G` of 4, 16, 64, 256, 1024, 4096 and 65536:
only chunk_17's `Cockpit::Draw` (42 to 41 aligned, from `-G64`) and chunk_57's
`MapMarker::Draw` (164 to 160, from `-G256`) improve, each leaving every
matched function of its chunk unchanged; most chunks don't move at all, and
`-G0` changes nearly everything. So the game's own code was most likely
built with the target's `-G8` throughout.

That makes an array's declared size matter: one of 8 bytes or less is
small to cc1, one declared `[]` is not. chunk_58's `StartLights::Draw`
(group D52) had its last two instructions swapped, the player's index
`lw` after the colour table's `lui` where the original has it before;
`extern u32 gTrackBoxColours[2];` (two players' colours) matched it, where 4
or more, or `[]`, don't. Declare a table with its real size when it is
small. Short strings count too: chunk_24's `CModuleGameMenu::FillResultPages`
(group D52, 108 to 101 aligned) with `extern char gGameMenuIntStrFormat[6];` (`"%d
%s"`); its other strings of 8 bytes or less made it worse when sized, so
try each one alone. (The size was a step, not the fix: the function
matched in group D65 with the string unsized again, once the call's
arguments were read in the original's order; "Statement order", the
scheduler's readings.)

Group D55 swept the 22 parked functions for this. Each one's `%hi`/`%lo`
and `%gp_rel` symbols were checked against the symbol's size in the linked
ELF, and each one's address form (one register, adjacent `lui` and lo: an
`la` or `lw` macro; or split) was compared between the `.s` and the
`NON_MATCHING=1` object. Nine externs of 8 bytes or less were still
declared `[]`. Sized one at a time, none of them helped:
chunk_18's `gFallRows[5]` (`CrashBody::Move`, 134 to 136 aligned),
chunk_31's `gCamProbeOffsets[1]` (`CamCollider::ProbeFloor`, 4 unchanged), chunk_27's
`D_800C59F0[8]` (`CModuleMenu::Start`, 2 to 4), chunk_28's `gCobjetClassName[8]`
(`RaceSlots::Load`, 4 to 6), and chunk_24's `gGameMenuEndMenuName`, `gGameMenuIntFormat`,
`gGameMenuNameParenFormat`, `gGameMenuTwoStrFormat` and `gGameMenuParenFormat` (`CModuleGameMenu::FillResultPages`:
102, 107, 167, 101 and 101 from 101; the two unchanged ones together, 101).
Sizing the other way did not help either: chunk_28's `gTrackVis` as
`int[4]` left `RaceSlots::Load` at 4, chunk_27's `gCardIconClut`/`gCardIconFrame`
with their sizes took `CModuleMenu::Start` from 2 to 7, chunk_24's
`gGameEntryOrder[5]` took `CModuleGameMenu::FillResultPages` from 101 to 103, and
chunk_17's `D_800CC2A8[]` (split in the original) took `Cockpit::Draw` from
22 to 25. Only one address form differs where a declaration can fix it:
chunk_06's `Particles::Emit` builds `gParticleDefs` (896 bytes) as one `la`
in the original, where ours splits it. Declared small through an asm label
(`extern int gParticleDefsSmall __asm__("gParticleDefs");`, read as
`((ParticleDef *)&gParticleDefsSmall)[kind]` at all three uses) it goes
from 75 to 70 aligned and comes out the original's length (336). The same
for `gRandomFractions` (`RandomFraction`) makes it worse (76 alone, 71 with both).
It is not committed: the function was being worked on by hand at the time.
With particle.cpp's -G1024 (later) the table's own declaration does it, if
it is sized where the object is first declared: particle.h's `extern
ParticleDef gParticleDefs[14]` (cc1 marks a symbol small when it first makes
its RTL, at the header's declaration; an unsized one there stays split even
with the sized definition before the uses, #1816).

### Divisions

GCC 2.9x leaves a division to the assembler (`div $2,$3,$4`), which
expands it. ASPSX 2.79 adds divide-by-zero and overflow checks (`bnez`,
`break 7`, ..., `break 6`); `maspsx --expand-div` emulates that, and the
game's own code has them. The sound engine's division has none: a bare
`div $0,...` and `mflo`. `tools/maspsx_plus.py --div-no-checks` produces
that, for the sound engine (`SndEngine::VolumeAt`) and the game's C helpers in
chunk_02b (`CobjetList::ScaleModels`). That assembler also treated
`mflo` like a load: the next instruction that reads its register gets a
`nop` in front of it, even past a label (in `SndEngine::VolumeAt` a branch lands
on that `nop`); `--div-no-checks` adds it too (`SndNote::ChainLength`).

A division is unsigned (`divu`) only if an operand is: a `u16` times a
constant is an `int`, so `(u32)(x * 28000) / rate` (`SndNote::ChainLength`).

Most of the game's 2.91.66 chunks have `--div-no-checks` because the
first ones did, not because their code showed it. A function whose `div`
has the checks (`bnez`, `break 7`, `break 6`) in a chunk that has the flag
says the flag is wrong there: if no matched function of the chunk divides
by a variable, drop it (chunk_72's card reads `Card::FileRead` and
`Card::FileWrite`, chunk_73's `Card::FileReadAll`).

### Signed `char`

The boot executable's compiler had signed plain `char` (the MIPS
default); decompals' builds default to unsigned (`sces_CFLAGS` adds
`-fsigned-char`). The game uses `s8`/`u8` explicitly where it matters.

## Source shape

### Statement order

Decides the scheduling when nothing else does; reorder before rewriting.
**Cases:** `Archive::LoadFile` (the copy's count and source before the unpacked
size's load), the movie loop's CD position copy (`minute`, `second`,
`sector`). With a few independent statements left (stores to different
globals), a script that tries every order is quicker than guessing:
`SndEngine::LoadBank`'s four last stores matched in 4 of their 24 orders.
Stores of 0 count too: they take no register, but where they sit decides
which constant store the scheduler puts first. chunk_51's `Camera::Defaults`
(parked "whatever the statements' order" of its two swapped constants)
matched with its two zero stores moved between the first and second
constant store, found by trying the constants' 120 orders with the zeros
at each position.

**Store order in the original is often the scheduler's, not the
source's.** When a function stores many independent fields through one
base (a matrix, a packet), GCC's scheduler reorders the stores freely,
so the order the asm shows is a poor guide. Try the fields' natural
order (the struct's or the array's) before anything else: chunk_67's
`QuatMatrix` stalled at 30 aligned through several passes written in the
asm's interleaved order (m01, m10, m00, m02, ...), and matched at once
with the products in their `mult` order and the nine elements stored
m00 to m22.
The same goes for a two-word packet: chunk_55's `Font::Draw` and
`Font::DrawKerned` build their closing packet's colour word
(`0xE1000200 | ...`) before the tag's `0x01000000`, and written `p[1] =
...; p[0] = 0x01000000;` they gain 5 and 4 aligned (group X1).
Stores to constant addresses (the scratchpad's `*(int *)0x1F8003DC`) are
independent of each other and of the plain globals' loads, but a load
through a pointer may alias every one of them: it stays after the stores
before it in the source. Where the original has such a load among the
stores, read it into a local at that point. chunk_63's
`Anim::DrawKind1Lit` (group D45, 57 to 44 aligned): `gEnvMapTexture->m_02`,
stored last, is loaded right after the `0x3EE` store in the original;
read into a local there (and the `do` that had kept the stores in order
dropped), with the four global stores then tried in every order (one of
them, `0x3EA` first, comes out as the original's), every instruction of
the top block took the original's place.

- **One store, not one per branch.** `if (c) x |= 4; else x |= 2;` gives
  two identical stores that GCC merges into one only after scheduling,
  so nothing that follows can be scheduled above it; `x |= c ? 4 : 2;`
  has the store after the branches from the start, and the next
  statement's constants moved above it as in the original
  (`SndEngine::LoadBank`).
- **The other way round: a store in both branches as a barrier.** When
  the original keeps a run of constant stores in source order, each
  constant in `$v0` after the previous one dies, and GCC hoists one above
  the stores before it into another register, the same store in both arms
  of `if (p) { ... } else { ... }` (p never null) ends the block there:
  the arms are merged into one store after scheduling, and nothing is
  hoisted across it. chunk_42's `MotoAi::ResetMotion` (a long reset of a
  model's fields) matched with `m->m_35E = 25;` written so (from 7 off
  with a `do { } while (0)` around the next store, whose loop notes end
  the block too but also change local-alloc's priorities); the permuter
  found it. The same after an `if`/`else` that sets a global: chunk_03's
  `CobjetText::DrawItem` stores `gSpriteMode` (8 or a computed value) and then
  `gSpriteLevel = 0x80`, both before the halving of a stack word; written
  once after the `if`, GCC scheduled the halving's first `lbu` above both
  stores. `gSpriteLevel = 0x80;` in both arms gave the original's order,
  `0x80` loaded before the two stores (12 off to 2). Its `if` had to be
  an `if` too: `!c ? 8 : e` lays the arms out the other way round.
- **A constant's store written later to get it hoisted.** The original
  sets a constant in `$v1` above an earlier run of stores through an
  address register (`$v0`), GCC only after that register dies (in `$v0`
  again). Stores through `$s0` to different fields move freely past each
  other, so the store can be written further down, after stores through
  `$s0`: there its constant's pseudo lives across the next address
  pointer's birth, takes the other register, and the scheduler brings
  both back up. chunk_41's `MotoAi::Reset` matched with `o->m_400 = -1;`
  moved past ten stores to just before the identity matrix's (13 to 2
  off); every earlier place gave 13. Try this before the barrier above.
- **A global read into a local between stores puts its load above them.**
  chunk_46's `SceneSoundVoice::Setup` opens with four constant stores and a store
  of a global's bit-field; the original loads the field (and the
  parameter's pointer before it) above the last two constant stores, GCC
  after them all. `t = gTimerNow.m_t;` read between the second and third
  stores and stored after the fourth (`v->m_14 = t;`) gave the original's
  prologue (14 to 4 off). The last 4, the tail's two loads in each other's
  registers, went with two of the function's last stores swapped
  (`v->m_26 = 0x40;` before `v->m_04 = d;`): trying every order of the
  last seven statements (839 of them, a few minutes) found it, where no
  rewrite of the two loads had.
- **A stack argument loaded before a store: the stores swapped.** GCC
  won't move the load of an argument passed on the stack above a store
  through a pointer, but it reorders two stores to different fields of
  one object. chunk_24's `CModuleGameMenu::ShowCaption` loads its fifth argument, stores
  the third (`x`) at 0x150, then the fifth at 0x148: `o->m_148 = e;
  o->m_150 = x;` gave that; in the stores' order the load came after the
  first store.
- **A stack argument's load placed by a field read first.** chunk_51's
  `Camera::SetMotion` copies a table's words into an object and stores its
  fifth (stack) argument between two of them; the original loads the
  argument where it's stored, GCC earlier. The word after it read into a
  local before the argument's store (`e = src[9]; o->m_154 = i; o->m_140
  = e;`) gave the original's order (the permuter's find).
- **Register arguments loaded before the stack ones are stored: locals.**
  GCC stores a call's stack arguments first and loads its register
  arguments after (the loads can't move above the stores). When the
  original reads the register arguments' fields first (`lw $a3,
  0x10C($s0)` before `sw $s4, 0x10($sp)`), read them into locals before
  the call (`int *pos = p->m_64; u8 *vel = p->m_11C; int sp = p->m_10C;
  func(o, pos, vel, sp, k, p, d);`). With the stack stores last, a stack
  argument also keeps its own register (`d` in `$t0`, not reusing `$a2`).
  chunk_41's `MotoBase::AvoidBikes`.
- **A constant argument's `lui` before the stack arguments' loads:
  the stack arguments in locals.** When the original builds a string's
  address (`lui $a3, %hi(fmt)`) before it loads the two fields it
  passes on the stack, and stores both after both loads, where GCC loads
  the first, stores it and only then loads the second, the fields are
  read into locals before the call (`char *nm = b->m_48; int no =
  b->m_4C; f(o, d, e, fmt, nm, no);`). In place the stack store can go
  above the second field's load (a fixed-address scalar store and a
  struct field don't alias); as locals' sets both loads come before the
  argument stores. chunk_24's `CModuleGameMenu::FillResultPages`, four calls
  (group D61).
- **A load before a store tells the source's order.** GCC never moves a
  load from a pointer above a store to a global (they may alias), so a
  field the original reads before a store was read first in the source:
  `gEnvMapTexture = o->m_54;` before `gEnvMapIndex = -1;`, the two stores then
  scheduled in either order (`CobjetModel::DrawModel`).
- **A load sched1 sinks below stores it doesn't depend on: one set.**
  sched1 (egcs 1.1.2's sched.c, backward) gives an insn that sets a
  register live after it and set only once in the function
  (`birthing_insn_p`) the top priority, which puts it just above its
  first use, under the independent stores (priority 1) whatever the
  source's order; `-fsched-verbose=4` shows it as `7f000001` in the ready
  lists. A store through a pointer to a local (`s = &sub`) and a plain
  global's load never depend on each other (a stack base and a global
  can't alias, and a field through a pointer can't alias a plain global
  either). chunk_63's `Anim::DrawKind1` loads `gPacketNext` above the packet
  table's `0x100` and `0x80` stores; in a block-local `t` it sinks below
  the first. Loaded into a variable set twice (`e`, the ordering table's
  entry after the call) it ties with the stores at priority 1 and keeps
  the source's order, but `e`'s two lives are one quantity across the
  call, which can't take `$a0` (it went to `$a3` with a copy: 17 to 27
  aligned). A struct alias for the load (as below) plus a pointer whose
  base GCC can't trace (an `asm` copy of `s`) gave the order too, at an
  extra copy and two workarounds; parked at 17 instead (group 4ai).
  The fix (group 4aj): load it into a variable that is set twice but dead
  across the call, here the division's constant just above (`c =
  0x100000; k = c / (r * 2); ... c = (int)gPacketNext; s->m_00 = (u_long
  *)c; ... ClearOTagR((u_long *)c, 0x200);`). Its two lives are in
  different blocks (an `if` between), so it's a global pseudo, not one
  local quantity across the call, and it takes `$a0` in both, as the
  original's.
- **A birth held above a store: load it through a plain pointer, not a
  field.** egcs 1.1.2's `anti_dependence` says a field's load
  (`MEM_IN_STRUCT_P`, address in a register) can't alias a scalar store
  at a fixed address (the scratchpad's `*(int *)(spad + 0x3F0)`, `spad`
  a constant), unless the load is `QImode`. So a birth with no use in
  the block (a pointer only the loop reads) sinks under such stores to
  the block's end, whatever the source's order, and a `do { } while
  (0)` that holds it in place also cuts sched2's region. Read it as
  `*(T **)((u8 *)p + off)` instead (a scalar `MEM`): it may then alias
  the store, sched1 keeps it above, and after reload it may alias the
  spill stores too, so sched2 keeps it after the spills before it. No
  instruction changes, only the order. (`*(T **)&p->field` folds back to
  the field.) chunk_63's `Anim::DrawKind1` (group D101 of issue-64, 10
  aligned to a match): `chans`, `pts` and the shift read so, with no
  `do`s; reload's spill registers then rotate as the original's (`chans`
  `$t8`, `ng` `$t9`, `pts` `$t5`, `last` `$t8`). The count, a birth in a
  variable of its own (`cc`), sinks to just above `i = cc + last;`,
  after `ng`'s load and so after its spill store, as the original's `lb`.
- **A field's load the original has above a store through a pointer GCC
  can't trace: read it into a local first.** GCC 2.95's
  `find_base_value` gives a sum of a parameter and an index no base
  (the parameter's base is an `ADDRESS`, and its `PLUS` case only picks
  a constant, a symbol or a pointer-flagged register), so a store through
  that pointer may alias any field load and the loads stay below it. When
  the original loads the field first, the source read it first: chunk_06's
  `Particles::Emit` (group D94), `u16 m02 = d->m_02;` (and `q.vx`, in the
  original's order) before `p->m_def = d;`. The stores then follow the
  loads, and `p` (set once) is raised to just above its first store, as
  the original's `addiu`.
- **A field load free of a global's stores only when it comes first.**
  egcs 1.1.2 (`alias.c`) applies the struct/scalar rule (a field through a
  pointer, `MEM_IN_STRUCT_P` at a varying address, can't alias a plain
  global at a fixed one) in `anti_dependence` and `output_dependence` but
  not in `true_dependence` (`flag_structure_noalias`, off by default). So a
  field load written after a global's store depends on it (the dump shows
  `insn_list` to the store), and written before it it is free of it. When
  the original's load sits between the stores, or far from them, read it
  before them. chunk_06's `Particles::Emit` (group D102): `k = ps->m_next;`
  before the spread's three `RandomFractions::s_next++`, where read after the
  first value it was tied to that store, which raised `k * 96`'s priority
  above the store it must follow in sched1; sched2 then put the `lh`
  between the stores, as the original.
- **A sum kept above a load by setting its variable twice.** A set-once
  pseudo live after its insn is a birth (`7f000001`), which sched1 sinks to
  just above its use; written after a timer's load in the source, the sum
  of Particles::Emit's slot address went below the load, its operand's
  `$v0` overlapped the load's value, and the load took another register.
  `p = (Particle *)(k * 96 + (int)ps); ... p = (Particle *)((u8 *)p +
  0x2584);` (one variable, set twice) keeps the sum's own priority, and
  sched1 left it above the load with the stores between (group D102). The
  second set is an in-place add after a call, which sched1 may raise above
  that call when the pseudo crosses it; here it stayed below.
- **A global's load kept above a struct's stores: read it as a field.**
  The other way round, GCC 2.91's alias rules say a plain global (a
  fixed address, not in a struct) can't alias a field through a pointer
  (`MEM_IN_STRUCT_P` with a varying address), so sched1 may move the
  global's load past the stores, and with nothing using it in the block
  it sinks to the block's end. When the original loads the global early,
  among the first stores, read it through a struct alias: `struct GameTimeBox
  { int m_00; }; extern GameTimeBox gTimerGameTimeBox __asm__("gTimerGameTime");`, then
  `now = gTimerGameTimeBox.m_00;`. In a struct, it may alias the stores and
  stays above them. chunk_48's `TrafficCar::Start` (14 off to matching; no
  place of the plain read in the source moved it).
- **A last store's place moves the whole function's registers.**
  chunk_51's `Camera::SetView` ends by storing a pointer to one of its
  object's matrices in a global and setting another matrix's
  translation; the global stored last, as `gViewMatrix = &o->m_40;` after
  the translation, matched, stored before it every register from the
  first block copy on was different (the block moves' temporaries
  included). The pointer's live range ends at the store, and its length
  decides its allocation priority. Try the last statements in each order
  when the registers are off from early on (the permuter's find).
- **A global's store that stays after the fields'.** GCC 2 assumes a
  scalar global and a field reached through a pointer don't overlap, and
  schedules their stores in either order; an array element may overlap.
  chunk_27's `CModuleMenu::Destroy` stores to `gGameShowRecords` after five stores
  through the object: declared `int`, GCC moved it above them; declared
  `int gGameShowRecords[2]` (with its neighbour `gGameMenuFresh`), it stayed.
  This replaces `volatile` stores used to hold the order: chunk_57's
  `HudContext::Set` stored its first word through `*(volatile int *)` and
  the second through a volatile `w`. With `extern int gHudContext[1];`
  (small, so still `$gp`) and `gHudContext[0] = a;` it matches without
  them. The same one-element declaration replaced chunk_58's `asm` alias
  `D_800C8BACa` (group 5ab).
- **Words read into locals before the packet's stores.** chunk_51's
  `SpriteDraw` loads a texture's UV word, then its CLUT, before storing
  the packet's size and position: `u16 uv = *(u16 *)&t->u0; u16 c =
  t->clut;` before the stores and `p[3] = uv | (c << 16);` after. Read in
  the store's expression, the CLUT came first and a parameter kept its
  argument register where the original copies it (one instruction short).
  `SpriteDrawScaled` reads its fourth UV word into a local after computing a
  corner, the same way.
- **Read the fields first.** For the same reason, a function that loads
  all of a struct's fields before its first store through another pointer
  had them in locals: the 2D items' `x0`, `y0`, `x1`, `y1` before the
  packet's stores (`UiListDraw`).

- **Copies through pointers: an inline function.** When the original
  computes both structs' addresses into registers and copies through them
  (`addiu $v1, $s0, 0x98; lw $a0, 0x98($s0); lw $a1, 4($v1)`), the copy
  was an inline function taking pointers; chunk_64's `AnimList::Update` and
  `PoseStaticInit` matched so, the copy loading into locals before
  storing.
- **Two loads, then two stores.** chunk_21's `Scene::SetLayer` copies
  pairs of words loading both before storing either; field by field, GCC
  interleaved them. Fresh locals in their own block, `{ int x = p->m_08;
  int y = p->m_0C; k->m_18 = x; k->m_1C = y; }`, matched; a two-word
  struct copy changed which pointer stayed in a saved register.
- **A chained assignment.** chunk_23's constructor stores three zeros
  before two -1s; written apart, GCC loaded -1 first. The permuter found
  `o->m_04 = o->m_10 = *(int *)o = 0;` (`__7CModule`).
  A chained assignment stores right to left: chunk_59's `ScreenList::NewScreen`
  stores 0x2AA at 0x34 and then at 0x10, `m_10 = m_34 = 0x2AA;`.

- **A counter set after the first call.** chunk_68's `main`
  sets its loop counter in the delay slot of its second call: `i = 0;`
  written after the first call, not at its declaration.
  The same when the counter is set before the call but its block's first
  instruction should be the call's argument: the boot executable's
  `WorkBuf::DecodePicture` has `addu $a0, $zero, $zero` (`DecDCTReset(0)`) in the
  delay slot of the branch after `bcmp` and `i = 0` after the next load.
  Written before the call, `i = 0` came first in the block (the delay
  slot); written after `DecDCTReset(0);`, sched2 still moves it above the
  call (a saved register), but after the argument (2 off to matching).
- **A load repeated in each branch.** chunk_33's `CModuleMr3::DrawPoints` picks
  x from one of two fields and loads y (the same field either way) right
  after: `y = scr->m_20;` written in both branches matched; once after
  the `if`, GCC scheduled the load later.
- **A field read before a copy.** chunk_33's `CModuleMr3::MarkObjects` loads a
  found object's pointer before copying a vector to the stack: `Ent33x *y
  = x->m_04;` first, then the copy.
- **The stores in a load's delay.** chunk_37's `CModuleMr3::ResetEntry` stores
  three of a bike's fields after loading a byte of the run's: the byte's
  store written before them (`b->m_42 = o->m_378->m_1F44;`) put them in
  the load's delay, as above; written after, they came before the load.
- **A stored value read back for the next store.** chunk_72's
  `Card::FileWrite` stores a block count and 33 times it to two split
  globals, the `lui`s in the order of the stores: `Card::s_writeLeft[0] = (size +
  0x7F8) / 0x7FC; Card::s_writeEvents[0] = Card::s_writeLeft[0] * 33;` gave it (GCC still
  multiplies the register); through a local, the two `lui`s swapped.
- **A copy set after the early return.** chunk_67's square root copies its
  argument to shift it: `if ((u32)x < 2) return x; v = x; r = 0; ...`;
  `u32 v = x;` at the declaration swapped two registers (`MathSqrt`).
- **A difference in a local before a quotient.** chunk_12's
  `CobjetMotoHumain::SuspensionTravel` computes `s->m_1C - base` into a local, then `0x4000000
  / t`, then the two `MULSHIFT`s. Written inside the `MULSHIFT` call, the
  difference moved after the division and the constant's `lui` into the
  delay slot of the branch before (two instructions short).
- **A store written later than the scheduler puts it.** chunk_24's
  `__15CModuleGameMenu` stores -1 to four fields, then zeroes others. Written
  with the other -1s, `o->m_168 = -1;` kept the -1's pseudo born early,
  and it took `$v0` before the table's address could; written after the
  zeroed fields, the scheduler still moves the store back among the -1s
  (stores to different fields of one object are independent), but the
  registers came out as the original's. Found by a script moving each
  statement of the block to every other place (the session's
  `movesearch.py`: a list of moved copies of a block of lines, each
  compiled with `tools/try_func.py`, sorted by the count of differences;
  about a minute for 272 orders at three at a time).
- **A global read into a local between stores, through an unsized
  alias.** chunk_32's `CModuleMr3::DrawText` loads a font after two of three
  stores to other globals: `f = D_800CC084_a[0];` (`extern int
  D_800CC084_a[] __asm__("D_800CC084");`) written between them, passed
  as `f`. With the plain global in the call GCC scheduled the load first;
  read into the local from the plain global, the `lui` stayed with the
  load.
- **Reads before a local's stores.** A local struct whose address is
  taken (a `MATRIX` filled by an inline function, then handed to the GTE)
  may alias any pointer as far as GCC 2.91 knows, so a read through a
  parameter can't be scheduled above the stores into it. When the
  original reads some fields before the local's stores and others after,
  the source reads them in that order: chunk_58's `Mr3Pic::Draw` reads
  the centre's products and the screen's origin before `Ident58(&m)`, the
  box's place after it (255 to 117 off). Asm statements are volatile and
  nothing moves past them either: the translation the original computes
  before setting the rotation is computed before `GTE_SET_ROT_VA` in the
  source, not inside `GTE_SET_TRANS`'s arguments.
  The other way round, a local whose address was passed to a call (`m`
  in `TimeSplit(v, &m, &sec, &cs)`) is read again after each store
  through a pointer: when the original's load of it comes before such a
  store, read it into a local there (`mins = m;`) and use the local after.
  chunk_57's `RaceGap::SetTime` (from 12 aligned to 3; the local also took
  the call's argument register, `$a1`, as the original's).

**A store the scheduler won't leave first: two volatile stores.** chunk_57's
`HudContext::Set` stores its six arguments into a table, the first through
`$gp` (the table's name, a small global) and the rest through its address.
The scheduler (it runs backwards) found the `$gp` store free of the stack
loads of the last two arguments and moved it after the other stores,
wherever it was written (4 off at best). Written first through `*(volatile
int *)&gHudContext`, with the next store also volatile (`((volatile int
*)w)[1] = b;`), the two keep their order and the function matched; either
one alone was 6 off. Volatile memory references aren't moved past each
other, so two of them fix a store's place before the next.
Loads through a pointer returned by a call never alias a global for GCC.
alias.c takes the copied `$v0` as the pointer's base, and a register
base never conflicts with a symbol. So stores to globals move freely
around those loads, where the original may keep them on either side.
chunk_65's `Vrm::Load` (group D12, 3 aligned to a match) keeps the count's
store above `h[1]`'s load and the entries' store under it, with both
stores volatile.

**Stores that tie: the source's order, read off the original.** Stores of
constants to one local (a matrix filled with its identity) have no
dependences among them, so the scheduler keeps them in source order, and
the original's order is the source's. chunk_58's `Mr3Pic::Draw` (group
D43, 56 to 48 aligned) fills the identity as each row's diagonal, its
translation word, then the row's other two from the right; written in
that order, every store lands where the original's does. An `asm` with
several operands is the same kind of tell: when the original sets an
operand between two of its instructions (the third `ctc2`'s 0 loaded
after the second), they were separate `asm`s (`GTE_CTC2` each, not
`GTE_SET_TRANS`).

**Two tied ALU insns in an expression: the operands as statements.** In
`a = ((x + 1) & 0xFFFF) | ((y - 20) << 16);` the mask of `x + 1` and the
add of `y - 20` tie in sched2, and the tie goes to the insn later in the
block, so the mask stays first. The original computes both adds first:
`int x1 = x + 1; int y1 = y - 20;` then `a = (x1 & 0xFFFF) | (y1 <<
16);` expands them in that order. Masked locals, `(u16)` casts and the
operands swapped don't do it. chunk_58's `StartLights::Draw` (group D52, 3 to
2 aligned; the stores' order D49 needed then went back to the struct's).

**A constant's store hoisted to its pointer's load: store it one later.**
A packet filled through a fresh pointer local (`u_long *pg = gPacketNext;
pg[0] = ...; pg[1] = 0x28404040; pg[2] = a; ...`) has its constant
stores free of everything but the load, and sched1 (scheduling
backwards, the lowest priority placed first) puts a store of a constant
right after the load. Local alloc then sees the constant live for a few
insns and gives it a low register (`$v1`), where the original keeps it
in a higher one (`$t0`) to a store at the end. Written after the next
store (`pg[0] = ...; pg[2] = a; pg[1] = 0x28404040;`) its store waits
for `a`, the constant lives over the block, and it takes the original's
register; the pointer and the other locals follow. chunk_58's
`StartLights::Draw` (group D49, 42 to 25 aligned): all 720 store orders
compiled (a script, a few minutes); only that one, written without the
`do` that had kept the old pointer's last store in place.

**Reading the scheduler's decisions: `-fsched-verbose=5`.** With
`--cflags="-dS -dR -fsched-verbose=5 -dumpbase DIR/f"`, `f.sched` and
`f.sched2` list each block's insns with their priorities and, cycle by
cycle, the ready list and the insn picked (`;; ready list at T-5: 1052 (2)
1055 (1), now 1052 1055`: the first after `now` is taken). This GCC's
`sched.c` schedules backwards from the block's end, so the insn picked at
`T-1` goes last, and a priority is the longest path from the block's
*start*: a higher priority means placed later. Ties go to the insn later
in the block (`INSN_LUID`), so equal insns keep their source order, and
after reload a load wins a tie over an ALU insn (`has a greater potential
hazard`). Group 3u's readings:
- chunk_35's `CModuleMr3::BikeEffects`: the engine table's `lui`/`addiu` before the
  `sll` of the index is sched1's order whenever expand emits the address
  first (every form of `T[kind]`); computing `off = kind << 2;` in a
  statement before the lookup gives the `sll` first in sched1, but sched2
  then has the reload of `kind` (`lw $t1, 0xB4($sp)`) and the `lui` ready
  in the same cycle and picks the load to go later (the hazard rule), so
  the two still come out swapped.
- chunk_37's `CModuleMr3::PlacesLayout`: the middle branch's `m_3BC.z` store has
  priority 3 (it only follows the two `lbu`s, an anti-dependence that
  costs nothing) and `m_3B0`'s store 4 (after the `subu` and `sra`), so
  `m_3B0`'s store is placed later and `z` ends up above it. Both must
  precede the load of `t->m_30`. For `z` to stay last, something has to
  give it a true dependence on an insn of priority 3 or more.
- chunk_35's `CModuleMr3::BikeEffects` (group D6), a reload's `lw` above a split
  address's `lui`, which no split form gives. Both have priority 1. The
  reload is ready two cycles after the `sll` that uses it, and the `lui`
  one cycle after its `addiu`, which comes after the `sll`. So whenever
  the `lui` is ready the reload is too, and the load wins. Only a
  one-insn `la` can be placed right after the `sll` and above the reload.
  When the original has `lw`, `lui`, `addiu` for an index's reload and
  an address, look for an unsplit `la`. It matched (group D6b) with the
  table declared small through an asm label (`extern int D_800C68DC_s
  asm("gEngineSounds");`, read as `(&D_800C68DC_s)[kind]`): cc1 doesn't
  split a small symbol's address (mips.md's `movsi` checks
  `mips_check_split`, which refuses `SYMBOL_REF_FLAG` symbols), and the
  chunk's `--small-externs` keeps maspsx from reaching it through `$gp`,
  so the assembler expands the `la` to the same `lui`/`addiu`. ("Small
  globals (`$gp`)" has the same alias for delay slots; a cc1-only `-G`
  would do it for every array of the chunk up to that size.)
  chunk_37's `CModuleMr3::PlacesLayout` matched the same way (group D10): the
  font table's `lui` was tied with an `lh` reload after a call, and as
  one `la` (`extern int D_800CBD58_s asm("gRaceFont0");`, used for every
  read of the table in the function, since the loops reuse the first
  read's address) the load went first. A split `lui` that ties with a
  load and loses is the sign. chunk_46's `BikeSound::Update` (13 to 7 aligned,
  then a match in group D11 with its entry read once after the arms)
  has the same fix for the tables picked in an `if`. As one `la` each,
  their `lui`/`addiu` stay in one register and keep their place around
  the tests' branches.
- chunk_27's `CModuleMenu::Frame` (group D6b): a `do { } while (0)`'s
  `NOTE_INSN_LOOP_END` makes the insn after it a barrier in both
  schedulers (in `-dR`, later insns have a true dependence on it).
  The first insn expanded after the `do` stays first, here a table's
  `%hi`, which expand always emits before the index's `sll`. When a
  `do` workaround leaves one insn too early right after it, that's the
  note, not the priorities.
  Written `*(int *)((r << 2) + (char *)T)`, the `sll` is expanded
  first, and it becomes the barrier (group D10). But that also moves
  the index's birth in local alloc, and its quantity then loses a
  priority tie it won before (`tools/localalloc_trace.py`). Expansion
  order decides the registers as well as the order.
  A `do` a sweep kept long ago can be the last thing in the way:
  chunk_38's `RaceEntry::CrashStep` (group D25) had one around `VecAdd`, which
  kept the next statement's first load (`w.vx`, copied into `m_278`)
  first, so sched2 couldn't put the next call's `$a0` `addiu` into the
  load's delay slot, and the copy came out with all three loads first.
  Dropped, it matched (8 aligned before). When the diff starts right
  after a `do`, try the function without it before anything else.
  chunk_63's `Anim::DrawKind1Lit` (group D64, 7 aligned to a match) is the
  same: its depth sum's `mfc2` had sat in a `do` since group D21, and the
  first insn after it, `tab`'s index `sra`, stayed first in sched2 (every
  later insn of the block depended on it, `ref_count` 20 in
  `-fsched-verbose=5`), where the original computes `tab5`'s first. Some
  30 orders and temporaries of the block's statements (group D62) didn't
  move it; without the `do` the block and the function match, and the
  pin on `z` that went with it isn't needed any more. A `do` kept while
  the function was far off can be the last thing in the way once the
  rest matches: try dropping each again near the end.
  Group X4 removed every workaround from the 50 parked functions one at a
  time (147: 104 `do`s, 34 pins, 9 `OPAQUE`s and barriers). Most still earn
  their place: 90 of the `do`s, 31 of the pins and all of the barriers made
  the function worse without them. Eleven `do`s and four pins could go at no
  cost, and were dropped. Two of those removals helped: a pin in
  `Mr3Pic::Draw` (60 to 58) and a `do` in `CModuleMr3::CameraFollow` (258 to 257). None of the functions matched. Rerun the sweep
  after a function's code changes, since hand edits made after a sweep can
  leave its workarounds unneeded.
- chunk_28's `RaceSlots::Load` (group D5b): within a priority, stores (the
  memory unit) go before register moves (no unit) every time, so a call's
  argument moves among equal-priority stores end up at the block's top. A
  move wins only in the cycles where every store is blocked, which is
  right after a load has been placed (it holds the memory unit). So moves
  found just above a load in the original point at a load in that block
  at sched1 time, not only a reload.
  The store's preference never wears off within a block (group D67, on
  egcs 1.1.2's `sched.c`). `potential_hazard` scales with
  `unit_n_insns`, which `prepare_unit` counts once per block and nothing
  decrements. A ready store therefore beats every equal-priority ALU
  insn, even when it is the block's last memory insn left. chunk_27's
  `CModuleMenu::Start` shows the result: a spill store that sched1 put
  first after a call ends up right above the next store in sched2. To
  place it first, the store would need a dependent among those insns,
  or a block boundary right before them.
- chunk_53's `Model::DrawCells` (group D7): the original fills the first
  call's delay slot with `p = o->m_10`'s `addiu`, ours with the `-1`
  argument. reorg takes the nearest insn before the call it may move
  (loads may not go in a slot), so `p`'s set has to come after the
  argument moves in sched2's order. All of them have priority 1 (none
  depends on a load), so both schedulers order them by luid, and the
  argument moves are expanded right before the call, after any statement
  of the source: `p` always comes out first. Only a dependence on a load
  (priority 2) would move it, and `p` is an address off `o`. The
  rank's other rule, an insn data dependent on the last one placed going
  earlier, doesn't apply here either (the call's uses cost 1).
  Group D7b, how reorg picks a call's slot (reorg.c,
  `fill_simple_delay_slots`): first the insn immediately before the call
  if it may go there; then, scanning back, the first eligible insn that
  sets nothing the skipped insns use (an argument move qualifies: the
  call's own uses don't count). The build's `-1` sits between `lw d` and
  `lw a` and is taken past `lw a` and `lw b`. A priority adds 0
  for an ALU producer and 1 for a load, so `p` off the argument's copy
  stays at 1.
  So when the original's call slot holds an insn of a later statement
  (an address the next call takes) where ours holds an argument move,
  that insn stood before the call in the original's sched2 output: take
  it there in the source (`py = &y;` before the call, `py` passed to the
  next one). chunk_38's `RaceEntry::CrashStep` (group D15, 9 to 8 aligned).
- Before reload (sched1), `adjust_priority` raises an insn to the top
  priority (`7f000001` in the dump) when it becomes ready if it sets a
  pseudo that is set only once and live after it (`birthing_insn_p`).
  Stores, moves into hard registers and sets of a pseudo set twice keep
  their small static priority. A move into a hard register is raised
  when that register is set only once in the function, and a pin counts:
  a variable pinned to `$a0` anywhere in the function keeps a call's
  `this` adjustment into `$a0` from being raised. To keep the reverse
  (an insn not raised), pin its pseudo to a register already pinned
  elsewhere, or set it twice (`OPAQUE` twice on a copy). chunk_70's
  `CardTask::DrawGaugeAt` (group D35c): the method pinned to `$v0` put its load
  above the adjustment, and the display, live over both, took `$t0`.
  A set that combine leaves single counts as one: chunk_18's
  `CrashBody::Move` set `l` twice, but the second (`l = VecDotFix(..);
  VecMul(&n, l >> 2);`) folds into its use, so `l = VecDotFix(..) - 10`
  was raised and placed below the next statement's address. `OPAQUE(l)`
  right after it put the `addiu` back right after the call (group D78b).
  A constant pinned to a saved register that the original sets first in
  its block, where ours is raised to the block's end: `OPAQUE(c)` on the
  pin (its second set, no code) unraises it. Put the `OPAQUE` where it
  doesn't come between a branch and the insn reorg should take into its
  delay slot (chunk_07b's `SkidMarks::DrawSeen`, group D57: just before the
  node loop's `do`, 32 to 28 aligned).
  A pseudo set once whose set the original has early in a block bounded
  by volatile asms, where ours comes after them (or, moved up, sinks down
  to them): set it where the original does and give it a use before the
  next asm, `KEEP_LIVE_G(x)` (or `KEEP_LIVE`, an empty asm, no code).
  chunk_63's `Anim::DrawKind1Lit` (group D62): `s = &sub;` before the lens
  quotients with `KEEP_LIVE_G(s);` after their two `ctc2`s puts its
  `addiu $s1, $sp, 0x10` before the bias's `addiu`, as the original
  (set there without the asm: 19 aligned on the final source; with it
  7; set after the `ctc2`s, as before, its `addiu` came after them).
  The other way round: loads into pseudos set once are raised (placed as
  late as they can be), while a load into a pinned variable isn't, so
  the pinned one goes first whatever the source order. chunk_07b's
  `SkidMarks::DrawSeen` (group D64) loads a node's three steps, `z1`'s
  pinned to `$t1`. Read into variables set twice (`dx = nd->m_06; x +=
  dx;` at the first node and again in the loop, `dy` the same), none of
  the three is raised and they keep the source's order, the original's
  (`m_06`, `m_16`, `m_0E`, into `$v1`, `$t1`, `$v0`): 15 to 12 aligned.
- chunk_24's `CModuleGameMenu::FillResultPages` (group D65): a split address's
  `lui` (the call's format, `$a3`) between the address of the stack
  argument's load and the load itself in the original, where ours had
  the whole `la` after the load (string sized, D52) or the `lui` at the
  block's top (unsized). In sched1 the `high` and the count's insns are
  all raised (`7f000001`), so ties go to the later luid: with the call
  written `f(o, d, e, FMT, T[b->i].n, CModuleMr3::Text(...))` the format's `high`
  is expanded before the count's `lw` of `b->i` and loses every tie down
  the count's chain, ending up first. `s8 *t = CModuleMr3::Text(...); int c =
  T[b->i].n; f(o, d, e, FMT, c, t);` expands it after the count, so it is
  placed right after the count's address, its `$a3` taken once the index
  in `$a3` dies, as the original (1 aligned to a match). With the string
  sized the same locals change nothing (D63 tried them): look at the
  split form again once the order is right.
- **A pseudo that lives across a call can be scheduled above the call.**
  sched1 ties an insn to the last call before it only when its pseudo
  crosses no call (it would otherwise need a saved register). An
  in-place add on a pointer kept in a saved register (`p = (Particle
  *)((u8 *)p + 0x2584);` written after a call) is free to rise above
  the call, where the original's sits after it. A `DELAY_SLOT_BARRIER()`
  between the call and the add keeps it below (chunk_06's `Particles::Emit`,
  group D62: the add then lands right after the call; the original's
  comes after two loads, and the build is worse elsewhere, so not kept).
  Written as a fresh pointer (`it = pb + 0x2584`) the add stays below the
  call, but CSE then folds each `&it->field` into `pb + 0x2584 + off`,
  so `pb` stays live and `it` gets a register of its own.
- **An invariant address set first in an inner loop's body is hoisted to
  that loop's entry, after its test.** Set before the loop (at the outer
  loop's top), `pp = &pos` was CSE'd with the function's earlier `&pos`
  and set once at the top. chunk_06's `Particles::Emit` (group D64): the
  original spills its `&pos` right after the inner loop's `beqz` (`addiu
  $t5, $sp, 0x10` in the slot, `sw $t5, 0x90($sp)`). `Vector3 *pp =
  &pos;` as the inner loop body's first statement gives that, and the pos
  copy above it builds its own `&pos` in `$v1`, as the original: 48 to 41
  aligned (after the `ParticleDef *d` read instead: 46).
  A load the original leaves far above its use, next to the loads before
  it, where ours sits right above its use, points at a variable set
  twice. Look for one of the function's later values in the same
  register: chunk_58's `Mr3Pic::Draw` (group D45, 31 to 18 aligned with
  the stores below) reads `m_06` into `$t3`, which the points' loop's
  `mfc2 $26` later sets, and `m_04` into the other `mfc2`'s `$a3`: read
  into those loop variables (`int mx = o->m_04; int ox = sx * mx;`,
  `mx`/`my` no longer declared in the loop), the loads aren't raised and
  stay with the first ones, and the mesh, the products and the loop take
  the original's registers.
- **The reverse: a value set twice that sinks to its block's top.** A
  `bias = -x; ... bias -= 12;` isn't raised: its `negu` has a small
  priority and sched1 (backward) leaves it at the top of its block, so
  its life begins right after the block's first insns and takes the
  register a value dying there needs. chunk_63's `Anim::DrawKind1Lit`
  (group D47, 41 to 34 aligned): written `int nb = -a->m_depthBias;`
  (set once) and `bias = nb - 12;`, the `negu` is raised to its last use
  in the block, local alloc no longer sees it overlap `e2`'s widened range,
  and both take the original's `$a3`. Where the new variable's statement
  goes still matters (before `sc`'s: unchanged; after it: matched).
- **A value set twice with its sets placed by a search.** Set twice, a
  value's first insn isn't raised and floats to wherever its source place
  leaves it in sched1's order; moving the two statements through the
  block can put it back where the original's raised insn would be, while
  keeping what set-twice gives the registers. chunk_05's `Track::LinePos`
  (group D51, 2 aligned to a match): `w = (w1 << 9) - (w0 << 9);` had the
  shift tied to the byte's register (it dies there); as `w = w1 << 9;`
  (before `r1.vx`) and `w -= w0 << 9;` (after `r1.vy = 0;`) the shift
  writes `w`'s `$s1` as the original's, and the schedule is the
  original's. At the statements' old place it was 11 aligned. A script
  over the orders (one statement moved one to three times, a few forms
  of the variable) found it in 1,500 tries, three minutes.
- **A global read between two of a call's field arguments.** A field
  passed straight to a call (`Font::Draw((Font *)o->m_3C, o->m_34, ...)`)
  is loaded at its move into `$a0`/`$a1`, after every other argument is
  computed, so the moves come last in the block, in argument order; the
  global the other arguments read (`gScreen`) is a raised birthing load
  that sched1 puts as late as its uses allow. chunk_58's `Mr3Pic::Draw`
  (group D47, 6 aligned to a match): with `gScreen->m_left` read into a
  block-local before the call (`int l = gScreen->m_left; Font::Draw(...,
  o->m_14.vz + l + o->m_2C, o->m_14.pad + gScreen->m_top, 0);`), `vz`'s
  birthing load is later in the block than `left`'s, so `left`'s and
  `top`'s are taken first and `gScreen`'s becomes ready one cycle later,
  after `m_34`'s move: `m_3C`, `gScreen`, `m_34`, as the original's. The
  same function's first line took the original's registers (`vx`/`left`
  and `vy`/`top` had each other's) only with the four fields read in
  block-locals in one order of 192 tried (`l`, `a = vx`, `t`, `b = vy`,
  then `x = a + l; y = b + t;`): local alloc's ties follow the order
  sched1 leaves the loads in. A short script over the orders of the
  reads is cheaper than reasoning about them.
- A store whose index's `sll` the original puts above it, at a join of
  two arms: write the values in the arms and the stores after the join,
  and pin the index to a register with other sets (`register int off
  asm("$4") = k1 << 2;`) so its `sll` isn't raised as a birth
  (chunk_36c's `CModuleMr3::RaceReset`, the tune's `a[k1]`, group D37).
- A loop note (from a `do { } while (0)` macro such as `ADD_PRIM`) makes
  the insn after it a barrier in both schedulers: everything later
  depends on it. When an insn right after such a macro holds back
  instructions the original puts above it, put an empty asm there
  (`CLOBBER_REG` of the register that insn sets, so local alloc still sees
  that register taken next to the macro's asm). `CardTask::DrawGaugeAt`'s
  `0xE1000220` above `d`'s copy (group D35c).
  The same note holds a reload's copy under the address it should
  precede: in `ADD_PRIM(gOt + 1, gPacketNext)` the `gOt` load is the
  insn after `NOTE_INSN_LOOP_BEG`, reload's copy of the packet and the
  table's `addiu` both hang off it at the same priority, and the copy
  (later luid) goes after the add, leaving a `nop` in the load's slot.
  `ADD_PRIM_E` (a statement expression, no notes) lets the add outrank
  the copy, which then fills the slot (chunk_58's `StartLights::Draw`, group
  D37). If the `do`'s register weights are needed, keep the `do` with
  an empty `DELAY_SLOT_BARRIER()` as its first statement: the barrier is
  then the empty asm.
- The two together place a pinned value: unraised, a pin's set floats to
  the top of its block (backwards, it loses every tie), and an empty
  `do { } while (0)` just before it holds it below everything written
  above. chunk_04's `CollFace::InsideLocal` (group D40): the background
  colour's third value pinned to the original's `$t0` went above the two
  other `sra`s (and their loads); with the first two computed into locals
  before a `do { } while (0)` and the pinned third after it, the order is
  the original's. A pin also escapes local alloc's widened range (a
  local quantity is tried over its life plus three insns on each side, a
  hard register only where it is live): the first table index there
  takes `$v0` right after the asm that reads the colour's pinned `$v0`,
  and keeps its source place (`andi` before the table's `la`).
- Loads the original puts before stores that alias.c says don't conflict
  with them (a global against a pointer it traces to another symbol:
  the stores, with nothing after them, go first): the loads into pinned
  locals, which aren't raised and so float up to the top of their
  region, a `do { } while (0)` just above them to make that top, and a
  second `do` after the stores the original keeps with them. chunk_00c's
  `SndEngine::Start` (group D40, 9 aligned to 0, with the slot's address
  through `OPAQUE` for its register).
- A split constant's `lui` and `ori` that the original separates (`lui
  $a0`, another insn, `ori $a0`): their luids are adjacent, so no
  statement order separates them in a luid tie. Write the halves with an
  `OPAQUE` between (`m = 0x42000000; OPAQUE(m); ... m |= 0x8000;`): the
  `ori` gets a luid of its own wherever the `|=` is written, and the
  `lui` becomes reload's load of the asm's constant input
  (`CardTask::DrawGaugeAt`, group D35c). So in sched1 the stores lose every tie
  with a computation and go up; among computations the hazard rule (a
  load wins) and then the luid decide. A variable set twice
  (`o = k << 2; o += T;`) loses the raise and floats up.
  So a variable set twice and initialised at its declaration, before
  the first call, has the lowest luid of the block and ends up at its
  top, above the parameters' copies; sched2 then breaks its ties with
  them by that order. chunk_48's `TrackSections::WalkToNext` (group D28c): the
  original's `r = 1` (`addiu $t1, 1`, stored to `r`'s slot) comes after
  the prologue's `addu $fp, $a0`, ours before `sw $fp`. Declared after
  the first call it matched: a pseudo that crosses a call gets no
  anti-dependence on the call before it (sched.c adds one only when
  `REG_N_CALLS_CROSSED` is 0), so its set still goes above the `jal`,
  now with the block's highest luid, below the copies. When a
  variable's constant is too early in a prologue, declare it after the
  first call.
  It is the set's place that moves the luid, not the declaration: with
  the sets left where they are, declaring the variables in another order
  (only their pseudo numbers change) gave the same code in all twelve
  orders tried on chunk_04's `CollFace::InsideLocal` (group D30). Nor does
  a luid help an unraised insn that sched1 uses to fill a load's delay
  (the only insn ready in that cycle): chunk_05's `Track::LinePos` gave
  the same code with `w = w1 << 9`'s statement in four places.
  A loop constant hoisted out of a loop comes after every set before
  the loop (loop.c emits it just before the loop's start), so it loses
  the luid tie to a counter's `n = 0` there. Set in a local of its own
  ahead of the counter (`int one = 1; int n = 0; ... == one`), the
  constant is still folded and still hoisted, but the hoisted insn is the
  one first set, and goes ahead of `n = 0` as the original's. chunk_34's
  `CModuleMr3::RaceOver`, both of its player counts (group D34b; "one in a local"
  set after `n` had made no change).
- chunk_28's `Race::SettingsFromMenu` (group D12): a load that must stay under a
  run of stores to other globals while the address arithmetic around it
  floats. alias.c sees differing symbols as bases and lets the load
  pass, and `do { } while (0)` barriers pin the arithmetic too. Made
  volatile (the stores and the load), the memory references keep their
  order and nothing else is held. Then the order of two free insns that
  become ready together in sched2 is their expansion order: the index
  written first (`*(volatile int *)((k << 2) + (char *)T)`) put its
  `sll` above the table's `la`, as the original.
- chunk_27's `CModuleMenu::Frame` (group D12): in sched2 the index's
  `sll` and the table's `%lo` (then `%hi`) become ready in the same
  cycle, when the table's sum is placed. The other table's sum is
  anti-dependent on it, so it is always placed first. All three have
  priority 1 and no unit, so the luid decides, and for the original's
  `sll`-first order sched1's output (what local alloc sees) must already
  have the `sll` above `%hi`/`%lo`. Then the index's quantity lives 14
  halves with 5 references (`2*5/14`, below the second table's `la` at 2
  over 2), so the `la` takes `$v1`. The original needs 7 references, or
  the `la` born at least one insn before its sum. The only insn that
  could sit between them is the first table's load, and sched1 always
  places it under the sum (both raised, and the load wins on the hazard
  rule). It is ready in time because its copy to `$a0` is placed right
  after the second table's store, which wins the cycle before on the
  hazard rule. Still 1 aligned.


**A load stuck behind spill stores: read it from a `const` array.** In
sched2 a load depends on every earlier store it may alias, and a `char`
read may alias anything (alias.c's `true_dependence` gives up on QImode,
and a hard register's base value is unknown after reload), so a byte load
that sched1 put last in a block can't move back over the spill stores
reload put before it. `true_dependence` returns 0 first for a read whose
`mem` is unchanging (`/u` in the dumps): an element of an array declared
`const` (the decl's `mem` has the flag and the indexed `mem` keeps it),
not a read through a pointer to `const`. chunk_31's `CamCollider::ProbeFloor` reads
the race kind's flag before its first loop; sched1 moves the `lb` last in
the block (priority 2 from the `gGameTrack` load before it), then the
loop's hoisted addresses are spilled through `$t6` ahead of it. With
`extern const signed char D_800C66FC_s[4] asm("gTrackWallProbes");` (small, so
its address stays one `la`, see "Small globals") read as
`D_800C66FC_s[gGameTrack]`, sched2 lifts it among the spills as the
original has it and the extra nop goes: 11 to 8 aligned (group D9b).
`(&x)[i]` with `x` a `const` scalar has no `/u`: it is an `INDIRECT_REF`.

**A spill store after a loop guard's load: let PRE compute the value.**
chunk_69's `BdVitesseUpdate` spills a loop-invariant pointer (`b`, `s +
0x3C`) in the delay slot of the loop's first test; ours stored it before
the test's load. Reload puts a spill store right after the pseudo's set,
and a stack store may alias the load, so sched2 can't move it past; the
set itself has to come after the load in sched1's order. Set in the
source before the loop, it is earlier in the block and sched1 keeps it
there. As a block local of the loop's body (and of each later use), GCSE's
PRE finds the sum partially redundant and inserts it at the end of the
guard's block (`PRE: end of bb N, insn M, copying expression ...` in
`-dG`), after the load. The insertions go in expression order, and the
one declared after the body's first call came after the format string's
`lui`, which sched1 then left after the load: 216 to 7 off by position.
PRE's registers are numbered late, in its expression hash table's bucket
order (the order of the `PRE: redundant insn` lines in `-dG`), so the
pseudo's stack slot can move relative to other spilled values. The table
has about half as many buckets as the function has insns when GCSE runs,
so `s + 0x3C` and `s + 0x5C` can swap places when the count changes
(`max_cuid / 2`, made odd: `Expression hash table (N buckets` in `-dG`).
In `BdVitesseUpdate` the original's extra insns were dead sets of counters
that CSE folds and flow deletes: items 6 and 7 copied through `i` (`i =
6; ... c[i] ...; i++; ... i++;`) and a `k++` after the last section, 4
insns, 123 buckets to 125, the slots as the original's. When only the
table's size is off, count the insns missing (each 2 is a bucket) and
look for source like this: index variables stepped past their last use,
constants written through a variable. Where no such source is found, dead
steps of a counter written at the end do the same as a commented
workaround: chunk_68's `MenuConfigurationShow` hoists eight addresses off its
object, three of them spilled in an order no statement order gave
(group D20c); twelve `found++;` after the loop (133 buckets with them) gave
the original's three slots (33 to 25 aligned, group D20d). `tools/try_func.py
--cflags=-dG` writes the dump; each 4 insns move the bucket count by 2,
so try a range.

**A loop's last update before its test, when every register is off.**
chunk_62's `SqrtRound` (a square root by pairs of bits) was 45 of 45
off, parked as "registers": GCC copied the argument to `$t0` and gave the
other values the registers after it. The original's `v <<= 2` sits in
the delay slot of the `if (rem >= t)` branch, so it was before the test in
the source; moved there from after the `if`, the function matched (every
register too). An instruction in a conditional branch's delay slot that
both paths need is a hint that its statement came before the branch.

- **A value read before the stores it would otherwise follow.** A load
  the original makes before a run of stores (`lbu $v0, 0($a2)` ahead of
  `sw`/`sb` into a local struct) stays after them when the C reads it
  last (`c.m_run = *p;` after `c.m_p = p;`): the stores might alias the
  load, so the scheduler can't lift it. Read it into a local first
  (`nx = *(u8 *)p; ...stores...; c.m_run = nx;`). chunk_06's
  `Frustum::ScanSpan` (67 to 59 off; reusing `run`, an `s8`, gave `lb` and
  other registers).

**One arm's value computed before the test that splits them.** When a
branch's delay slot holds an instruction from one arm (chunk_38's
`RaceEntry::Animate`: `bnez $fp` with `subu $v1, $s4, $a1`, the arm's
`now - start`), and GCC instead fills it with something from before the
branch (the trick entry's `addu`), the original computed that value
before the test: `u32 el = now - start;` with the arm's other locals, then
`if (!still) { if (el > len >> 1 ...`. As the instruction just before the
branch, it is the one the delay-slot pass takes. Unused on the other
arm, it costs nothing there. 5 off to 0.

**The other way round: a loop's init taking a delay slot.** The slot
filler takes the nearest insn before the branch it can move. A `for`'s
guard is computed in the block that sets the counter, so `j = 4;` sits
just before the guard's branch and wins the slot over an earlier
`r = 1;`. chunk_71's `RecordTable::Insert` had `r = 1` in the slot in the
original and `j = 4` after the branch: an `if (i < 4)` of its own
around the `for (j = 4; i < j; j--)` puts `j = 4` in the preheader
(the `for`'s own guard folds into the `if`). 2 off to 0.

**A delay slot taken by the second insn when the first is dead at the
target: a (use) marker further on.** The filler (`fill_eager_delay_slots`,
then `fill_slots_from_thread` on the fall-through) takes the first insn
of the thread that sets nothing live at the branch's target. reorg
computes that liveness itself (`mark_target_live_regs`): from the
block's start, then forward from the target, dropping each register set
before it's read. But each insn an earlier fill moved into a delay slot
leaves a `(use (insn))` marker where it was (`update_block`), and the
forward scan counts whatever that insn sets as live again, even past a
call that clobbered it. Calls and backward fills (`fill_simple_delay_slots`)
run before `fill_eager_delay_slots`, so a marker anywhere after the
target, even in a later loop, can make a dead register look live. chunk_38's
`CModuleMr3::Start`: the Track::HasGates loop's `k = 0` (`$a1`) lost the `bnez`'s
slot to the 0x44 (`$a3`), though `$a1` is clobbered by the call after the
loop. The name loop after that call had `m = 0;` (also `$a1`) before
`if (x)`, which the `beqz` took from before it, leaving its marker.
Written as the `if` body's first statement, the `beqz`'s slot is filled
from its fall-through, by `fill_eager_delay_slots` after the `bnez`'s,
with the same `addu $a1` in it; the `bnez` then takes `k = 0`. 1 aligned
to 0. To find the culprit, cc1 isn't stripped: under gdb (`nix shell
nixpkgs#gdb`), break on `mark_target_live_regs` for the target's insn
uid (`*(int*)(insn+4)`, function name in `current_function_name`) and
print `res->regs` (`*(int*)(res+4)`) after each phase.

**A spilled pointer's `++` in a branch's slot: the default in an `else`
of its own.** chunk_64's `Pose::Blend4` picks each source as `if (dd) se =
ee++; else { se = &e; if (je && *je == i) { se = ee++; je++; } }`, with
`je` spilled (reloaded into `$t9`). The original has `je++` (`addiu $t9,
$t9, 1`) in the inner `bne`'s slot, ahead of `se`'s copy and the spill
store; ours left a `nop` there, the same instructions after it. Written
`if (dd) { ... } else if (je && *je == i) { se = ee++; je++; } else { se
= &e; }`, it compiles to the same instructions and the filler takes the
`addiu` (group D96, 6 to 4 aligned). `je++` written first instead moves
the spill store up with it and lets jump2 cross-jump `se = ee++` into the
other arm. When a reload register's increment should sit in a slot and
doesn't, try the `if` chain's other spellings before the statements'
order.

**A `j`'s slot emptied by the branch before it, refilled in reorg's
second pass.** When an unconditional jump finds nothing to take
behind it (a load, which never goes in a slot, then a branch), it
takes the first insn of its target and is redirected past it. Then
`fill_eager_delay_slots` fills the conditional branch before it from
its fall-through: the load is skipped and
`steal_delay_list_from_fallthrough` takes the insn out of the `j`'s
slot, which stays empty unless the second pass's backward scan finds
something just before the `j`. An insn before the `j` that the first
pass can take wins instead, the `j` keeps its target, and the
insn at the target stays there: if the target is a loop's test that
the loop's own branch falls into, that branch no longer owns it and
keeps a `nop`. To watch it: break on reorg.c's `fill_slots_from_thread`,
`add_to_delay_list`, `delete_from_delay_slot`, `steal_delay_list_from_*`
and `reorg_redirect_jump` (an insn's uid is `*(int*)(insn+4)`, the
function in `*(char**)&current_function_name`). chunk_41's
`MotoBase::AvoidBikes` (group D16b): the original has the stolen `a0 = t` in
the `beqz`'s slot and `at` in the `j`'s, which needs `at` out of the
first pass's reach and inside the second's (not found).

**A conditional branch inverted after sched2: jump2's `x = a; goto l`
rewrite.** jump2 (the `-dJ` dump, between sched2 and reorg) turns `if
(c) goto L; x = a; goto l; L: x = b; ...` into `x = a; if (!c) goto l; L:
x = b; ...` when `x = a` is the insn just before the `goto`, the
conditional jump is just before it, and the first insn at `L` sets the
same register. After reload, "the same register" can be a shared `$v0`,
such as the value an arm stores and the next arm's compare constant. reorg
then puts `x = a` in the inverted branch's delay slot, where the
original has a `bnez`, then a `j` with `x = a` in its slot. Look for it
when sched2's dump has the original's layout and the final code doesn't:
compare `gccdump.sched2` with `gccdump.jump2`. chunk_16's `CobjetMotoHumain::Drift`
(0x266, then the `== 2` test's `li $v0, 2`). Anything between the
conditional jump and `x = a` blocks it, but that leaves the insn there.
What the original had instead is a second note on `x = a` (next entry).

**A const pointer parameter: stores through it get REG_EQUIV notes.**
jump2's `x = a; goto l` rewrite (above) only moves `x = a` when its only
note is a REG_EQUAL/REG_EQUIV of its own value. local-alloc's
`update_equiv_regs` adds a second one, `REG_EQUIV (mem)`, to a
temporary set once and stored once (`b->m_08 = 0x266;`), unless
`memref_used_between_p` finds the store's address aliasing something:
the base register's own equivalence, the parameter's stack home `(mem
(reg 0))`, counts, and since sched1 moves the copy out of `$a0` past
`NOTE_INSN_FUNCTION_BEG` and every call sets `$a0` again, alias
analysis no longer knows the parameter's base, so the two may alias.
Declared `T *const b`, the stack home is `RTX_UNCHANGING_P`
(function.c: `RTX_UNCHANGING_P (stack_parm) = TREE_READONLY (parm)`),
which `true_dependence` never lets alias a store: the temporaries get the
mem note and jump2 leaves the arm alone. chunk_16's `CobjetMotoHumain::Drift`
matched with it (3 aligned off; the original's `bnez`, then `j` with
0x266 in its slot). Try it where jump2 inverted a branch the original
didn't; in a function without calls (where `$a0` keeps its base) the
notes are there already. To see which test failed: under gdb, break on
`*memref_used_between_p` with the init insn's uid (`*(int*)(*(int*)($esp+8)+4)`
on the i386 cc1plus) and read its return; `reg_base_value[regno]` is the
base it found. Group X2 tried `T *const` on each pointer parameter of
every parked function: it finds chunk_05's `TrackPlaceBike` (`Track
*const t`, 13 aligned to 0, the change that matched it in #943, where
the parameter is spilled) and gains 1 or 2 in `CModuleMr3::CameraFollow` and
`Anim::DrawKind0`; nothing else moves.
Worth trying again once a function is close: chunk_30's `CModuleMr3::CameraChase`
didn't move with it at 111 aligned (X2), but at 4 (group D26b) `CModuleMr3
*const o` gave the original's tail: `o + i * 4` copied into `$s7` in the
load delay slot after `lw 0x408` (ours after the store, one `nop` more),
and with it a plain `Vector3 *px = &x;` before the first `Apply30` put
`&x`'s `addiu` just before the `jal VecRotate` (into its delay slot),
which it hadn't done with `o` not `const` (7).
Group D27 tried it again on the 24 parked functions then 60 aligned or
closer (each pointer parameter alone and every pair): nothing moved
closer. Only chunk_48's `TrackSections::WalkToNext` (17 to 18-19 with `pt`, `dist`
or both) and chunk_31's `CamCollider::ProbeFloor` (4 to 6 with `c`) moved, both
the wrong way.

**`beqz` out with an empty slot, then `j` back with a store in its slot:
a stack variable cleared at the loop's top.** A loop whose bottom is
`beqz $v0, out; nop; j top; sw $zero, N($sp)` (rather than `bnez top`
with something in its slot) comes from reorg's `relax_delay_slots`:
`bnez top; j out` is inverted into `beqz out; j top` only while the
conditional branch's slot is still empty, and it stays empty when the
first insn at `top` is a store the exit path could see (reorg never takes
a store from the target thread into a conditional branch's slot). The `j`
then takes the store from its target. So the source clears a spilled
variable as the loop body's first statement, and the store before the
loop's label is the first iteration's. chunk_59's `ScreenList::SetLayout`
(mode 1's `rowfirst = 0;` at the top of each row; still parked, as that
form gives `rowfirst` a register).

**A global's load and its offset as two statements, between stores.**
When the original loads a global pointer early, between two stores, and
keeps it in a saved register to the end (one register more saved than
yours), write the load and the step as their own statements where the
original has them. chunk_04's `Dashboard::DrawNeedle` read the ordering table as
`ot = gOt;` after `p[0] = ...;` and `ot++;` after `p[1] = ...;`:
it took `$s1`, the prologue gained the original's `$s3` and everything
after it lined up (140 to 106 off, and to a match with a few more edits).
`ot = gOt + 1;` as one statement, anywhere, had its load sink to
the use, with no fourth saved register.

**An index GCSE keeps across a join: the code that changes it in an
inline taking its address.** When a test reads `x[i]` and a branch then
sets `i` (a wrap to 0), PRE keeps the test's `i << 2` in a pseudo for
the next `x[i]` after the join and inserts `i << 2` (folded to 0) on the
path that set it (`-dG`: "copying expression N to reg"), where the
original computes `i * 20` again. With the increment, test and wrap in
an inline taking the index and point by address (`t->NextPoint(&ns,
&np)`), the shift isn't carried. chunk_05's `Track::LinePos` (20 to 16
aligned, then 2) and `Track::Seek` (84 to 46, then 32), group D16.

**Stores the scheduler puts before a global's load: the pointer's base.**
sched1 keeps a store through a pointer after a load of a global only
when alias.c can't tell them apart. `init_alias_analysis` gives each
pseudo a base from its first set (`find_base_value`: a symbol in either
operand of a `plus` wins), and two different symbols never conflict, so
`slot = &SndEngine::s_slots[h]` makes the slot's stores free to move above the
serial number's load (the sound engine's `SndEngine::Start`). The base is lost
(0, "anything") when the pointer's first set has none (a constant, a
load) or a later set isn't relative to itself, and when it comes from a
call's `$v0` (the hard register's own base is 0 once resolved); an
argument's copy has an `ADDRESS` base, which conflicts with any global.
Checked by experiment: an inline `SlotAt(i)` returning `0` for `-1`
(its result set twice) puts the loads first, as the original has them,
at the cost of a second test.

- **A loop's counter set before its entry pointer.** When the original
  sets a loop's counter (`addu $a0, $zero, $zero`) ahead of its entry
  pointer and a flag set in the same block (the three have no other
  users there, so sched1 keeps their order), write the counter first:
  `int j = 0; RaceEntry *e = o->m_race->m_entries; for (; j < 5; ...)`.
  With `for (j = 0; ...)` the pointer came first. chunk_34's
  `CModuleMr3::RaceOver`, both entry loops (18 to 15 aligned, group D34).
- **A field's store between a bitfield's: the word stored twice.** When
  the original stores a bitfield word twice in a row (some fields
  cleared, then the next set from the same register, `sw $a0` then `sw
  $v1` to the same offset), another store came between the two
  assignments in the source: flow deletes the first of two stores to
  the same address with nothing between them. chunk_34's
  `CModuleMr3::RaceOver` sets a menu key's `m_a`, `m_b`, `m_c`, then `m_04 =
  3000`, then `m_d`; the scheduler moves the `m_04` store up, the two
  stores of the word stay (group D34).

### Result variables

- **The found path through the common return.** chunk_38's
  `CModuleMr3::ReplayPlay` returns its result from `$s2`, -1 until found: with
  `r = v; func(); return r;` in the loop GCC returned a constant -1 at
  the end; with the found and not-found paths both ending in `break` and
  one `return r;` after the loop, `r` stayed in the register.
- **A return per test.** chunk_38's `CModuleMr3::ReplayRecord` returns 0 from a
  block of its own after two tests: `if (!a) return 0; if (!b) return 0;`
  gave it, `if (!a || !b) return 0;` didn't.
- **Arguments passed through.** A function that calls another with its
  own `$a1` and `$a2` untouched takes them as parameters and passes them
  on (chunk_24's `CModuleGameMenu::OpenMenu`): declared with fewer, the call doesn't
  compile against the callee's real prototype.
- **A stored field read back.** chunk_15's `CobjetMotoHumain::SetFrameTime` stores a
  `short` parameter and computes from the field: `b->m_298 = v; b->m_290
  = (b->m_298 << 12) / 1000;` gave the copy of the value the original
  makes; computing from `v` didn't.
- **The result set after the early return.** chunk_32's `RaceEntry::PassCheckpoint`
  returns 0 at once without a path and otherwise keeps its result in a
  saved register, zeroed in the delay slot of the branch into the body:
  `int r; if (!p) return 0; r = 0;` gave it. With `int r = 0;` GCC knew
  `r` was 0 on the later early exits and returned the constant.
- **Nested `if`s, not an early return.** chunk_20's `ScenePage::GroupList`
  returns its result's register on both early exits (`addu $v0, $s3`):
  `if (a) { if (b) { ... } } return r;` gave it; `if (!a) return r;`
  returned a constant 0. Early exits as `goto out;` to the one `return r;` work as
  well: chunk_72's `Archive::FindEntry` (a binary and a linear search, five
  exits) went from 57 off to 51 with them, each `return r;` having been a
  `j` with a 0 in its slot.
- **Assign the result last.** `r = 1` before the stores made GCC reuse
  `r`'s register for the `1` of `1 << voice`; the original loads `1`
  twice. With `r = 1;` after the stores it matches (`Voice::KeyOff`).
- **`r = 0; if (p) { ...; r = 1; } return r;`** keeps the result in a
  saved register across the call, where an early `return` doesn't
  (`SndEngine::Stop`, `SndEngine::IsPlaying`; `SlotVoice::Start`, where `r` is in
  `$fp` and the failure path jumps to the common exit).
- **A call's result in a variable of its own.** chunk_41's
  `MotoBase::Avoid` copies a dot product out of `$v0` in the next call's
  delay slot, after that call's arguments. Assigned to `s1`, a variable
  set again by a later call, the copy came right after its own call (3
  off); as its own variable (`dot = VecDotFix(&r, &t);`, used only
  by the two tests after) it goes in the slot as the original's. A
  temporary copied into `s1` after the next call had the slot too but
  took another register and an extra move. The same when the variable is
  set again later: chunk_57's `RaceGap::Place` took a text's width from a
  call and raised it to a texture's (`if (width < tw) width = tw;`), the
  two in each other's registers. The call into `sw`, used as it is by
  the code before the max, and `width = sw;` just before the max (not
  where the original's move lands, which was 13) gave the original's
  registers: 10 off to 1, then 0 with two clears swapped.

### Branches

- **`!(A && x) && !(B && x)` as empty arms.** When the original tests
  `A` first and keeps a constant of `A`'s compare in a register for a
  later test inside the body (`c == 2`, then `hit == 2`), and ours tests
  `B` first and loads the constant twice, write the test as `if (A && x)
  { } else if (B && x) { } else { body }`. chunk_18's `CrashBody::Move`
  (group D63, 104 to 99 aligned): that region then matches. De Morgan's
  form (`(!A || !x) && ...`) and `!(... || ...)` compile like the
  original source.
- **Leaves that jump to one store: read the tails against the
  fall-through.** When an `if` tree's leaves each end with `j L` and the
  last instruction (a `+ 1`, a shift) in the slot, with one shared store
  at `L`, the store is each leaf's own: jump2's cross-jumping compares a
  jump's preceding insns with those falling into its label, so every
  leaf shares the store with the last leaf, and a leaf identical to the
  last one for longer shares more (its whole tail). Write each leaf
  with its own store, and order the leaves so the right one falls
  through. Where a leaf rereads a field right after such a join (`sh`,
  then `lhu` of it), the value was stored in each arm of an inline (an
  inline taking the field's address: `SizeTo66(&rc.w, ...)`), so CSE
  can't know it after the join. chunk_65's `Screen::Place` (80 aligned to
  matching, with the fail block as the right neighbour's `else`, and the
  done block's stores in the original's order).
- **Two identical clamps the original keeps whole: an empty asm before
  each copy.** Cross-jumping also compares two jumps to one label. On one
  side a label ends the match but lowers the minimum, so one matching
  insn after a join (`a1 = v1`, then `j`) is enough to merge two arms.
  When the original keeps two identical `CLAMP`-then-copy arms, clamp into
  a temporary and `KEEP_LIVE` it before the copy back (`int t =
  CLAMP30(k, lo, hi); KEEP_LIVE(t); k = t;`) in *both* arms. Each asm
  carries its own source line, so the two never compare equal, and the
  empty asm emits nothing. With it after the copy, the `j` loses the copy
  from its delay slot. In one arm only, the other arm's tail still merges
  into it. chunk_30's `CModuleMr3::CameraFollow` (group D80, 81 to 76 aligned):
  both clamps are then the original's instruction for instruction. Inline
  helpers taking the bounds change the clamp's shape (80-88).

- **A `?:` test kept in a variable, one branch for both arms.** When
  the original computes both arms' comparisons into one register (`blez
  v, L; slt $v0, l, v` in the slot, then `slt $v0, v, l`, `L: beqz $v0`)
  and stores once, write the test as a value: `int past = v > 0 ? v < l
  : l < v; if (past) v = l;`. Written straight in the `if`, jump
  threading gives each arm its own branch and store (four instructions
  more). chunk_42's `MotoAi::Turn`, its lean limit.
- **A clamp's layout: `x < lo ? lo : x > hi ? hi : x`.** When the
  original tests the lower bound, then the upper with the bound set in
  the `beqz`'s delay slot and the value copied in the `j`'s (`slti; beqz
  L, addiu $a3, hi; j L, addu $a3, x`), write the clamp in this order
  with `>` (not `x <= hi ? x : hi`). chunk_15's `CobjetMotoHumain::SuspensionPitch`, three
  clamps (119 to 107 aligned).
- **A clamp whose kept arm is its own test's operand.** `r <= 0x1000 ?
  r : 0x1000` matches expand's "A op B ? A : C" case: it stores `r` into
  the result first, then tests and jumps over the other arm (the copy in
  an earlier delay slot, no `j`). Every spelling of the test folds back
  to it (`0x1001 > r`, `!(r > 0x1000)`). When the original sets each arm
  after the test (`beqz` with one arm in its slot, `j` with the copy in
  its slot), test a copy and keep the other: `int s = r; r = s < 0 ? 0 :
  r <= 0x1000 ? s : 0x1000;` (chunk_10's `CobjetMotoHumain::EngineTorque`, 9 to 6 off;
  chunk_08's `RiderState::AnimFromInput`, its steering's clamp, `t <= 0x1000 ? u :
  0x1000` with `t` a copy of `u`). Where the outer test doesn't mention
  the target, the outer `?:` writes it straight and only the inner arms
  go through a temporary.
- **A `?:` whose test is negated.** chunk_55's `Font::TextSizeKerned` adds a
  glyph's spacing, `Font::s_spacing` unless it is -1, then the font's. The
  original's branch has the `Font::s_spacing` arm's add in its delay slot and
  goes straight to the join; the `f->m_04` arm follows with no jump.
  `x != -1 ? x : f->m_04`, or `x == -1 ? f->m_04 : x`, leave the slot a
  `nop` and end the first arm in a jump over the other;
  `!(x != -1) ? f->m_04 : x` (a permuter find) gave the original's (3 off
  to a match). The negation changes the jumps GCC emits for the test, and
  with them what reorg can fill: when a branch's slot is empty and its
  arms are a load and an add, try the test negated with the arms swapped.
- **A condition tested again inside its own `||`.** chunk_24's
  `CModuleGameMenu::FillEndRace` tests a flag, then a state, and jumps to one of two
  loads that both feed the same code. `if (w->m_304) { t = ...; goto
  time; } if (state == 3) { t = ...; time: ... }` lays the blocks out
  differently; `if (w->m_304 || state == 3) { t = w->m_304 ? a : b; ...
  }` matched, jump threading turning the second test of `m_304` into the
  original's jumps.
- **A switch the original tests in a line.** A `switch` of four cases
  compiles to a binary tree of tests (2 first, then `< 3`, ...). When the
  original tests the values one by one (3, 2, 1, 4), write an `if`/`else`
  chain in that order (chunk_24's `CModuleGameMenu::FillEndRace`, 53 to 16 aligned).
- **An early return written as an `else`.** chunk_24's `CModuleGameMenu::EntryFormatV`
  tests a length, returns if it is 0 and passes it plus 1 to `strncpy`,
  in a branch whose call the other branch shares (cross-jumped). The
  original tests the length in `$v0` and copies it to `$a2` before
  jumping into the shared call. `if (!len) return ent; strncpy(...,
  len + 1)` gives the length `$a2` directly (4 off); `if (d->m_len != 0)
  { strncpy(..., d->m_len + 1); } else { return ent; }` matched: the
  call's read becomes a copy of the tested register.
- **A call after an `if`/`else` whose argument each arm sets: the call in
  both arms.** When the original sets a call's arguments at the end of
  each arm (`addu $a0, $s2, $zero; j L; addiu $a1, $zero, 1` and `...;
  addiu $a1, $zero, 3; L: jal VecShr; nop`), the source called it in
  each (`VecShr(p, 1);` / `VecShr(p, 3);`) and cross-jumping merged the
  two `jal`s; a variable set in the arms and one call after the join
  (`k = 1; ... VecShr(p, k);`) sets `$a0` once after the join. chunk_42's
  `MotoAi::Steer` (group D44).
- **A test of several values as a macro, not an inline function.**
  chunk_36b's `CModuleMr3::RaceReset` branches straight on `k == 1 || k == 2 || k
  == 4 || k == 5 || k == 6` (`sltiu` on `k - 1` for the first two, then
  `beq`s) three times. Written as a `static inline int` returning that
  condition, GCC makes the 0/1 value and tests it (nine more
  instructions); as a macro it branches as the original.
- **`a && !b` is `sltiu`.** chunk_17's `Cockpit::Update` sets a flag
  `k = m->m_2E8 && !(c < 3);` (`slti` then `sltiu $s0, $v0, 1`); as
  `k = 0; if (m->m_2E8) k = (c < 3) == 0;` combine folds the test into
  `xori`. Worth a try whenever one `xori`/`sltiu` differs on a flag.
  The flag set and cleared by a branchless `if` does it as well, in a
  test of its own: chunk_57's `Dashboard::Show` has `if (b->m_2E8) { warn
  = 1; if ((t & 7) < 3) warn = 0; }` (`slti`, `sltiu $s3, $v0, 1`), and
  every expression form (`!(a < b)`, `== 0`, `^ 1`, `?:`) gave `xori`.
  The same for a single flag bit: chunk_02d's `CobjetModel::DrawTree` has `and
  $v0, $s3, 0x2000000; sltiu $a1, $v0, 1` after `vis = 0;` and three
  tests. `vis = !(flags & 0x2000000);` gave `srl`, `xori`, `andi`, and
  `if (!(flags & 0x2000000)) vis = 1;` gave the `sltiu` (the store-flag
  below).
- **`if (x == k) c = 1;` as a store-flag.** GCC's first jump pass turns
  `c = 0; ... if (x == 1) c = 1;` into `xori`/`sltiu` whenever it finds
  `c`'s constant set by scanning back from the test (`reg_set_last`),
  which crosses jumps but stops at a label. An original that branches
  (`bne`, the 1 in a delay slot) had no constant set visible there:
  chunk_32's `CModuleMr3::Draw` gets the branch back with `c = r` where CSE
  only later finds `r` is 0, but the natural spelling isn't found yet
  (an `else`, nesting, `switch`, ternaries and `goto` all give the
  store-flag). As a workaround, `int c = 0; OPAQUE(c);` hides the 0:
  `reg_set_last` meets the asm, and the `if` branches (group D25, 11 to
  8 aligned; the register order is still off there). The spelling found
  in group D25c: an else arm that sets something the then arm sets too
  (the loop's 0x200, `w = 0x200;` in both), see "The same assignment in
  both arms" below.
- **A redundant test kept: the first condition in a local.** chunk_38's
  `RaceEntry::Animate` tests `m_14D` twice in a row (`bnez $v1`, then at the
  target `beqz $v1` with a 0 in its delay slot and `!m_14E` as a
  value): `if (!d->m_14D) ... else if (d->m_14D && !d->m_14E)` came out
  as plain jumps, threaded; `int free = !d->m_14D; if (free) ... else if
  (d->m_14D && !d->m_14E)` keeps both (the permuter's; 84 off to 34).
- **A dead block kept by a flag set to 0.** An `if (show && ...)` whose
  `show = 0` is the only set still compiles its block (GCC 2.91 doesn't
  propagate the constant into the jump); the original keeps the 0 in a
  saved register, ours rematerialises it into `$t1` until the register
  pressure matches (chunk_38's `RaceEntry::Animate`).
- **An equivalent condition, not the obvious one.** When the branches of
  a compound test come out in the wrong order and no order of its
  clauses or nesting of `if`s gives the original's, write the same truth
  table another way: GCC lays out `&&` and `||` as written. chunk_15's
  `CobjetMotoHumain::PitchStep` stops a rate at 0 when its sign changes; written
  `(o < 0 && n > 0) || (n < 0 && o > 0)` it was 3 off (the original tests
  the new value first and falls from one clause into the other's last
  test), as "one is negative and one is positive",
  `(n < 0 || o < 0) && (n > 0 || o > 0)`, it matched. A `tools/sweep.py
  edits` spec with a dozen equivalent forms finds it in seconds.
- **A bit tested against 1.** `if ((flags >> 30 & 1) != 1)` is `sra`,
  `andi`, `beqz`; `if (!((flags >> 30) & 1))` came out as `srl`, `xori`,
  `andi`, `bnez` (chunk_52b's mesh drawers, the face drawn from behind).
- **A call's arguments set in each predecessor.** When the original sets
  a call's argument registers in the blocks that jump to it (one in a
  delay slot, one at the top of the other block) and the `jal` itself is
  the join, the call was written twice, once at the end of each arm, and
  cross-jumping merged the copies from the `jal` on. An inline called
  from both arms does it: chunk_10's `CobjetMotoHumain::GearboxStep` (56 off before).
- **A short field read with `lh` and `lhu`.** A `short` field tested and
  also kept in a local for a truncating store later is read twice in the
  original, `lh` for the test and `lhu` for the local, which is tested
  later as `sll 16` and `blez`. An `unsigned short` local (tested as
  `(short)f0 > 0`) gives that; a `short` local shares the test's `lh`.
  chunk_10's `CobjetMotoHumain::SpinStep`.
- **A flag set in one arm kept as a branch.** `f = 0; ... if (x) f = 1;`
  can come out as `sltu f, $zero, x` (the jump pass makes a store-flag
  of a then-arm that only stores a constant into a register known to be
  0) where the original branches over `addiu f, $zero, 1`. Two
  statements that leave `f` the same (`f--; f += 2;`) keep the branch;
  `f++`, `f |= 1` or the constant stored twice don't. chunk_11's
  `CobjetMotoHumain::SimpleDrive` (139 off with the `sltu`, matched with the rest).
- **A clamp's arm order.** `if (x < lo) r = lo; else if (x <= hi) r = x;
  else r = hi;` compiles to the original's two `bnez`s with `lo` and `hi`
  in their delay slots and `x` falling through (chunk_10's
  `CobjetMotoHumain::LimitDrive`, twice); `else if (hi < x) r = hi;` or a ternary gives
  a `beqz` and the arms the other way round. With a constant bound, the
  middle test as `x <= 0x1000` gives the original's `slti x, 0x1001`
  (`CobjetMotoHumain::EngineSpeedStep`). chunk_15's `CobjetMotoHumain::LeanStep` matched with it (its
  clamp as `else if (q < h) c = q;` was 3 off).
- **A clamp's lower bound negated into the result.** chunk_15's
  `CobjetMotoHumain::PoseParts` negates each bound straight into the result's register
  (`negu $a0, $v1`, the compare, `bnez` to the join with the upper bound
  in the delay slot, the value falling through): `a = -lim; if (x >= a)
  { a = lim; if (x <= a) a = x; }` gives that, where the ternary and the
  `if`/`else if` chain negate into a scratch register and copy it (33 to
  20 aligned with two clamps so written).
- **A clamp's copy in the middle arm.** chunk_08's `RiderState::AnimRide`
  clamps `m_5C` to ±0x555 with the lower bound's block after the rest
  (`bnez` past it, the `slti` of the upper test in its delay slot, the
  upper bound and the copy in the next two). `if (x < lo) y = lo; else {
  y = x; if (x > hi) y = hi; }` gives that; a ternary, the `if`/`else if`
  chain or `y = x;` before both tests put `lo` in the first delay slot
  instead (472 instructions off, a shape change and every register after
  it, to 41). The layout depends on the registers around it: renaming an
  unrelated variable after it brought the old layout back, so try the
  forms again after each register change: once the m_50 clamp before it
  was a ternary, the ternary was the form that gave this layout (11 to 4
  off, `RiderState::AnimRide` matched). A clamp whose result is assigned its
  bound before the test (`y = lo; if (x >= lo) ...`) keeps `y` live
  across the compare, so it can't share the `slti`'s register; the
  ternary sets it in each arm.
- **A constant bound in a saved register.** chunk_10's `CobjetMotoHumain::EngineSpeedStep`
  keeps a clamp's upper bound 0x1000 in `$s3` across two calls, because
  its test is `slt $s3, x`: GCC can't put the constant back into that
  operand, so a `short hi = 0x1000;` local tested as `hi < x` stays a
  register. As an inline's parameter, or folded, it's loaded again
  where it's used.
- **The field read twice, `lh` and `lhu`.** A clamp of a `short` field
  stored back loads it with `lh` for the compares and `lhu` for the kept
  value: the ternary's kept arm is a `u16` local read first (`u16 x =
  b->m_2BC; b->m_2BC = b->m_2BC < lo ? lo : hi < b->m_2BC ? hi : x;`,
  `CobjetMotoHumain::EngineSpeedStep`).
- **A nested `?:` for a range.** A value kept outside a range and 0
  inside, tested with two compares and the value or 0 in their delay slots,
  is `x < lo ? x : x < hi ? 0 : x` (chunk_14's `CobjetMotoHumain::UpdateSpeed`). Written as
  a range test GCC folds it into one unsigned compare; as `if`s it keeps
  the result in another register.
- **Two equality tests, not a range: nested `if`s.** chunk_09's
  `CobjetMotoHumain::Gravity` skips states 5 and 6 with `beq` 6, `beq` 5; `st != 6 &&
  st != 5` became `addiu -5; sltiu 2` (one range test), and so did an
  `else if` chain of the two; `if (st != 6) { if (st != 5) { ... } }`
  keeps the two compares.
- **A case with its own call shapes the compare tree.** chunk_35's
  `CModuleMr3::AiFrame` tests a state for 2 first, then below 3: `case 2:` with
  its own copy of the call that `case 3: case 4:` make gave it; with the
  three cases sharing one call GCC tested 1 first.
- **What the join computes first fills the delay slots.** `reorg` copies
  the first instructions of a join into the delay slots of the branches
  that jump to it. chunk_43's `MotoAi::Accel` computes `len / 2` there
  before loading a field: `if (len / 2 > m->m_278)` gave it; with the
  field on the left, the delay slots stayed `nop`s.
- **A constant compared in a register: `int z = 1; if (z >= n)`.** The
  ordering table's index "1, or the last entry" is `li $a0, 1; slt $v1,
  $a0, $v0` in chunk_51's sprite functions; `1 < n ? 1 : n - 1` (or
  `OT_Z(1)`) is folded into `slti n, 2`. The constant in a variable
  tested against `n` keeps the `slt` (`SpriteDraw`, `SpriteDrawScaled`).
- **One side of a compare in a local, for the load order and `bne`'s
  operands.** chunk_31's `Race::EntryLapProgress` loads `t->m_1F26` before
  `o->m_20` and branches `bne o, t`: `t->m_1F26 == o->m_20` gave the load
  order with the operands swapped, `o->m_20 == t->m_1F26` the operands
  with the loads swapped; `int seg = t->m_1F26; if (o->m_20 == seg)`
  gives both. The same function wanted the distance taken in place
  (`pos -= start; f = (pos << 11) / (n - start);`) and the divisor of two
  divisions in a local (25 off to matching with those three).
  Where the operands' registers are already right and only the loads are
  swapped, the compare written the other way round is enough: chunk_13's
  `CobjetMotoHumain::GroundContacts` tests `gy >= wy` loading the wheel first, which
  `wy <= gy` gives (`slt` unchanged; group D24).
- **An `else if` chain, not one `||`, for addresses built afresh.**
  chunk_41's `MotoBase::Avoid` sets a flag on any of three tests, the last
  a call on two stack vectors whose addresses the original builds again
  (`addiu $a0, $sp, 0x60`) although they're in saved registers from the
  calls before. As one `||` condition GCC passed the saved registers;
  as `if (a) flag = 1; else if (b) flag = 1; else if (c) flag = 1;` the
  addresses are rebuilt as in the original.
- **A value computed before the test, for the delay slot.** chunk_62's
  `AnimChannel::IkSolveTwoBones` tests `sum < d || (sum - 50 < d && flag)`, with `sum -
  50` (into `$a0`) in the first branch's delay slot. Written inside the
  condition, GCC computes it after the branch and fills the slot from the
  taken side instead (one instruction more); computed into a local before
  the `if` (`lim = sum - 50;`), it's an instruction from before the
  branch, which `reorg` takes for the slot.
- **A branch with the `else`'s store in its delay slot.** A test whose
  branch jumps to the join with a constant stored in its delay slot, and
  whose fall-through stores another, is an `if`/`else` with the jumping
  side's store as the `else` (reorg moves that one store into the
  branch): chunk_13's `CobjetMotoHumain::FollowGround`, `if (a >= 200) { if (b >= 0xFC1) k =
  0x200; else k = 0x1000; } else k = 0x200;`. Written as one `&&`, the
  tests came out inverted.
- **A value set before the `if`, cleared in the `else`.** chunk_74's
  `vsprintf` (`StrFormatV`) fills the `"0"` flag's test's delay slot
  from the fall-through (`skip = 1`) and keeps a `j` over the `else`
  (`skip = 0`): `skip = 1; if (*fmt == '0') pad = '0'; else skip = 0;`. As
  `if (...) { skip = 1; pad = '0'; } else skip = 0;`, reorg took the
  `else`'s store into the slot and dropped the jump; set before the `if`,
  or in other orders, it moved other branches.
- **reorg takes insns from after a conditional branch.** A branch whose
  fall-through sets a register the target doesn't read gets that insn in
  its delay slot (`beqz` with `li $v0, 1` in the slot, then a bare `jr`).
  Where the original keeps the `nop` and puts the insn in the next jump's
  slot, an empty `asm` between them stops it: `DELAY_SLOT_BARRIER()` in
  `include/match.h` (chunk_65's `RenderVertex::FaceOnScreen`, `if (...) goto none;
  DELAY_SLOT_BARRIER(); return 1;`).
- **A call's argument copied in each predecessor of a loop's test:
  pin it.** When the original has a loop test's `$a0 = t` in the delay
  slots before it (the branch ahead of the `j` into the loop, the body's
  last branch) and something else in the `j`'s slot, the copy was never
  the test's first insn: with it there, reorg fills the `j` from the
  test and redirects it. chunk_41's `MotoBase::AvoidBikes`: the argument as a
  local pinned to `$a0`, set in the test ahead of the loop (`t->m_enabled
  && (ta = t, o->m_1B4)`) and as the body's last statement, passed to the
  call as is (group D24c, 2 aligned to a match). The pinned register is
  clobbered by every call, so set it again after each one before the
  test.
- **The `else` placed last.** chunk_20's `ScenePage::FindEvent` lays the call
  for kind 5 out after both searches: `if (kind != 5) { ... } else { r =
  ScenePage::FindEventSeq(s, name); }` gave it; `if (kind == 5)` first put the call
  first.
- **`andi`/`bnez` or `xori`/`andi`.** `if (!(f & 1)) { ... }` can come
  out as `xori f, 1; andi 1; beqz`; chunk_21's `Scene::BackOne` tests
  `andi f, 1; bnez`, which `if (f & 1) return;` gave. Inside an `&&`
  chain, `((bits >> k) & 1) == 0` gives `andi`/`bnez` where `!((bits >>
  k) & 1)` gives `xori`/`andi`/`beqz` (chunk_43's `MotoAi::PickLane`, every
  bit test of its mask; 15 to 8 off).
- **A flag set before the other assignment, so the tails don't merge.**
  The same function sets `done = 1` in three branches; with `k = 0; done
  = 1;` in one of them, cross-jumping merged its `done = 1` with another
  branch's and the original's `j` disappeared. `done = 1; k = 0;` keeps
  them apart. The branch whose only statement is `done = 1` is laid out
  last in the original (a `bnez` forward to it): `if (x >= 2) { ... }
  else { done = 1; }` rather than `if (x < 2) done = 1; else ...`.
- **A one-bit flag as `andi`/`sltiu`.** `ok = (f & 8) == 0;` comes out
  as fold's single-bit form (`srl 3; xori 1; andi 1`), `< 1` as `slti`;
  with the mask in the variable first (`ok = f & 8; ok = !ok;`) the test
  is `andi 8; sltiu 1`, the original's in chunk_16's `CobjetMotoHumain::Turn`.
- **Two identical returns kept apart.** GCC merges two `return &X;`;
  chunk_64's `Pose::GetPosition` has the default's address built twice, which
  `return found ? &t[i] : &X;` at the end gave.
- **The block laid out first is the `if`'s.** chunk_26's `CModuleMenu::CheckRaceReturn`
  sets a flag to 0 or 1 after a chain of tests; the original has the 0
  block first, so its source is one condition for 0: `if (a || (b &&
  ...)) x = 0; else x = 1;`. Written as nested `if`/`else`s, each
  assignment came out right after its own test.
- **Two addresses, two calls.** `f(c ? a : b)` with two big objects
  loads the first before the test; chunk_26's `CModuleMenu::Load` builds each
  in its branch (the `lui` in a delay slot): `if (c) f(a); else f(b);`.
- **Tests GCC would merge.** `(f & 0x400004) == 0x400004 && !(f & 2)`
  becomes one test of `f & 0x400006`; the original tests them apart, with
  a load between: nested `if`s (`SndEmitterFrame`).
- **One condition, not two returns.** `Archive::FindEntry` checks the hash range
  with one `if (hash >= first && last >= hash) { ... }`; two early
  `return`s gave the second exit its own copy of the return value.
- **Skip rather than return.** The delay slot filler copies a shared
  `return r`'s move into a branch to it: the original's `bltz` with
  `addu $v0, $v1` in its slot is `if (r >= 0) r += c; return r;`, not an
  early `return r` (`CollSurface::FindFace`).
- **Read the field again rather than keep it.** `Archive::FindEntry`'s binary
  search compares `p->hash` directly; a `h = p->hash` temporary changed
  where the comparison is scheduled.

- **Two arms kept: a constant already in a register.** `o->m_141 = y ?
  -1 : 1;` came out as `1`, then `-1` over it when `y` is set (one branch,
  no `j`). chunk_24's `CModuleGameMenu::ShowCaption` has the two arms (`beqz` to the
  1, a `j` over it after the -1): the call just before passes 1 through
  a variable (`on = 1; f(..., on);`), and with that register holding 1
  GCC keeps the `if`/`else` (the permuter's find).
- **A switch's decision tree.** GCC's tree depends on the case values:
  `HudFeed::Update`'s original tests 1 first, then below 2, which a switch
  on 1 to 3 doesn't give; adding an empty `case 0: break;` does.

- **An empty `case 0` in a switch.** chunk_70's `CardTask::StartupUpdate` tests its
  state with `== 1`, `< 2`, `== 2`: a switch with `case 0: break;`
  besides `case 1` and `case 2`. Without it, GCC tests `== 1`, `== 2`.
- **One return at the end.** The same function sets its result 0 after
  restoring the saved registers: `if (o->m_54) { ... } return 0;`. An
  early `return 0;` set it before.
- **A value chosen in branches, stored once.** `MenuMotosOpen` loads the
  label's pointer and a value in each branch and stores once after them:
  `l = p->m_74; v = p->m_00;` in each branch and `l->m_08 = v;` after.
  The store written in each branch stayed in each branch.

- **The order of a switch's cases is the order of their code.**
  chunk_74's `Dxr::Relocate` tests its cases as 1, 0, 2, 3 whatever the
  source order, but lays the bodies out in source order: `case 0` first
  there.
- **A loop's next value through a temporary.** The same function loads
  the next entry, tests it and copies it: `t = *r; e = t; } while (t !=
  -1);`. Loading into `e` itself tested `e`.

- **Two cases with the same body.** chunk_46's `Sfx::SetOutput` tests
  `== 1`, `< 2`, `== 0`, `== 2`: cases 1 and 2 written apart, with the same
  code, merged by cross-jumping after the tests. `case 1: case 2:` became a
  range test (`bltz`, `slti 3`).
  Written apart they also keep what CSE knew at the test: a label two
  jumps reach ends CSE's path, so `case 0: case 2: p[n].a = 1;`
  recomputes `&p[n]` where the original stores through the pointer it
  read the switch value with. chunk_73's `Card::Update` (412 to 109
  aligned with the next two): the arms written twice where the original
  reuses the pointer, `case 1: case 3:` kept where it recomputes it.
- **Many states that end alike: count each state's instructions.** In a
  big switch whose tails the original shares, the number of instructions
  from each jump-table label to the next (ours against the original's)
  shows which states are too long, before any register diff makes sense.
  In `Card::Update` they were states 3 and 5 (the arms above), 8 to 12
  (`m = f(); if (!m)` reloads the field where `if ((m = f()) == 0)` tests
  `$v0`, and then the states cross-jump from the call on) and 13 (a
  global read twice: volatile, as another chunk declared it).
- **A fall-through written out.** chunk_19's `WidgetList::FocusNext`: `case 1:
  stop = 1;` falling into `case 2:`'s clamp gives the right code but the
  wrong registers in the loop around it (20 off). Case 1 with its own copy
  of the statement and a `break` cross-jumps into the same block, and the
  loop's pseudos come out in the original's order.
- **Two tests GCC would fold, nested.** `v != -1 && v != 0` becomes one
  unsigned test (`addiu`, `sltiu 2`). chunk_56's `RacePanel::SetLapTimes` tests
  them apart: `if (v != -1) { if (v != 0) { ... } else { c[0] = 0; } }
  else { c[0] = 0; }`, the two `else`s merged by cross-jumping.
- **An unsigned index: three equality tests, no `slti`.** chunk_55's
  `Font::DrawKerned` switches over 0, 1 and 2 with `== 1`, `== 0`, `== 2`
  (`beq`, `beqz`, `beq`). On `flags & 0xF` (an `int`) GCC's tree tested
  `== 1`, then `< 2`, then each side; on `(u32)(flags & 0xF)` it knows
  nothing is below 0, and the `< 2` went (41 fewer instructions
  differing, both switches of the function).
- **An empty case shapes the compare tree.** chunk_15's `CobjetMotoHumain::SurfaceGrip`
  switches over 4 and 5 with a balanced tree (`== 4`, `< 5`, `== 5`);
  with only those two cases GCC compared twice, and an empty `case 3:
  break;` gave the tree.
- **An empty negative case for a tree that tests 0 first.** chunk_18's
  `ControlListStep` tests a mode for 0, then below 0, then 1 and 2, the
  bodies after the tests in case order. A `switch` on 0, 1 and 2 tested 1
  first; an `if` for 0 around a two-case `switch` put mode 0's body last.
  `case -1: break;` added to the full `switch` gave the original's tree.
- **An empty case far out of range: a tree instead of a jump table.**
  chunk_46's `SceneSoundVoice::Update` tests its states 0 and 2 to 9 with GCC's
  balanced tree where the same `switch` gave a jump table. An extra
  `case 0xFF: break;` makes the range more than ten times the count, so
  GCC uses the tree, and the case itself is never tested (its code is the
  default's): the tree came out as the original's and the function matched.
- **Empty cases at the end of a switch.** chunk_56's `ModelMesh::Part`
  has a jump table for 1 to 8 whose last two entries go to the end, and
  each case loads the same pointer itself. Without `case 7: break; case 8:
  break;` the table stopped at 6 and GCC hoisted the shared load above
  the jump. chunk_38's `CModuleMr3::RaceEntryControls` switches on a bike's state
  through a table for 0 to 4: with only `case 1` and `case 3: case 4:`
  GCC compared instead; `case 0: case 2: break;` gave the table.
- **Which block comes first.** GCC lays out an `if`'s block before its
  `else`. chunk_38's `PadHandlers::Start` has the restart menu's call first,
  so its condition is the negated one: `if (a != b || (c != 8 && c != 4))
  restart; else retire;`. chunk_32's `CModuleMr3::DrawViewText` clears flags before it
  sets them: `if (a != 7 || !b) clear; else set;`.
- **A case falling into the next.** chunk_32's `Mr3Script::Start` sets its
  result for kinds 1 and 8 to 10 and falls into kind 0's test; with a
  `break` the cases were laid out differently.
- **Sometimes two returns.** Unlike `Archive::FindEntry`, chunk_56's
  `KernTable::Get` returns 3 from two `if`s in a row (`if (x > 224) return
  3; if (y > 224) return 3;`); `||` put the return's block elsewhere.

- **Two copies of one statement, merged halfway.** When the original
  has two copies of a statement's first half that jump into one shared
  second half (cross-jumping merged only the tails), writing the
  statement the same way in both places lets GCC merge it whole. Write
  one copy another way that compiles to the same instructions (nested
  `if`s with the `>=` test first, against an `if`/`else if` chain), so
  the two copies differ in RTL until their tails. chunk_05's
  `Frustum::SetView`: the clamp to `m / 2`..`(m * 2) >> 1` in two branches
  (wave 2).
- **A chain of arms that all store the same globals.** When every arm of
  an `if`/`else if` chain loads two addresses into `$v0` and `$v1` and
  jumps to one shared pair of stores, write both stores in every arm,
  the last arm too: cross-jumping merges each arm's stores into the last
  arm's. Where the last arm sets one global after its inner `if`/`else`
  (`if (f) a = X; else a = Y; b = Z;`), its stores stop being one
  sequence, and an earlier arm whose two inner branches store the same
  second value had those branches cross-jumped into each other instead
  (that value's load shared). chunk_37's `CModuleMr3::SetupRace`: the last arm
  written `if (f) { a = X; b = Z; } else { a = Y; b = Z; }`, 134 to 15
  off; the last 15 were a call's arguments loaded in another order, fixed
  by reading one register argument through an inline returning it
  (`FirstReplaySize(o)` for `o->m_B4[0]`, the permuter's).
  The other way round when the arms jump to *different* points of one
  tail: some arms jump to the last two stores, others to the last three.
  Stores every arm makes last go after the `if`/`else` once (a common
  block, not a cross-jump), and what only some arms share stays in each
  of them for jump2 to cross-jump, which needs the same registers, so
  order those arms' stores alike. chunk_37's `CModuleMr3::PlacesLayout`: `vz = 0`
  and `vx` written once after the three non-split arms, the two arms
  ending in the same `vy` store with their other stores reordered to
  match (27 to 5 aligned). Written in every arm, sched1 had moved one
  arm's `vz` store up into a load delay, so only `vx` cross-jumped.
- **A clamp's upper bound computed past the lower test.** `x < lo ? lo
  : x > hi ? hi : x` computes `hi` only on the second arm; `hi < x`
  instead of `x > hi` compiles another way (chunk_05's `Frustum::SetView`).
- **One call in each branch, merged by GCC.** When the original loads a
  virtual call's offset and function in two branches and makes the call
  once, write the whole call in each branch: cross-jumping merges the
  two calls into one `jalr` and the branches keep the loads, with the
  offset loaded straight into `$a0`. One call through an offset and a
  function chosen in the branches put them in `$v1` and `$v0`. chunk_49's
  `CanimMove::Start` (6 off to matching, wave 3; its `do { } while (0)`
  workaround went with it). A ternary in the argument (`VCALL1(p, 14, i ==
  2 ? 2 : a[i])`) loads the vtable once, before the branch; as two calls
  in an `if`/`else` chunk_27's `CModuleMr3::DisplayOn` matched, and the object and
  the peer moved into the original's saved registers with it.
- **One store in each branch, merged by GCC.** The same for a field set
  to a constant by a chain of tests: when every arm of the original
  loads its constant into one register (`addiu $v0, $zero, 0x333`, often
  in a `j`'s delay slot) and jumps to a single `sw $v0` at the join,
  write the store in each arm (`b->m_4B8.m_08 = 0x333;`), not a local
  stored once after the chain. chunk_16's `CobjetMotoHumain::Drift` (with the
  clamp below, 157 off to 39).
- **A clamp written through the variable it sets.** When two arms'
  clamps jump into one shared block that tests the variable already set
  (`addu $s2, $a3, $zero` in the delay slot, then `slt $v0, $a0, $s2`),
  write `hi = r; hi = hi < 0x800 ? 0x800 : (m->m_13C < hi ? m->m_13C :
  hi);` in both: that gave the shared block, where `if (r < 0x800) hi =
  0x800; else if (m->m_13C < hi) ...` kept each arm's own tests
  (chunk_16's `CobjetMotoHumain::Drift`).

**A test repeated after an `||`: a statement where the paths join.**
`if (hit || b->m_189) { if (hit) A; else B; }` is threaded by jump.c:
from the `m_189` test GCC goes straight to `B` (on that path `hit` is
known 0). When the original tests `hit` again on both paths (`beqz $v1`
after the `m_189` test too), something is computed where the two paths
meet, before the inner `if`: chunk_32's `CModuleMr3::DrawBikes` (group D41) takes
`Vector3 *f = &p->m_F8;` there (the original's `addiu $a3, $t2, 0xF8` in
the second test's slot), the view's pointer `p` read with the outer null
test (180 to 172 aligned, then matched).

**A `while` whose test the original copies before the loop: `if` and
`do`.** When the original tests before the loop and again at its bottom
(two copies of the test, no `j` into the loop) where the `while` is
entered with a `j` to its bottom test, write the copy:
`if (!stop) { do { ... } while (!stop); }`. chunk_42's `MotoAi::Steer`'s
stop search (group D41); its loop also reads the table from the struct
(`t->m_lists`), which the original copies into a register of its own
before the loop.

**A test of a register just set to 1.** When the original sets a
register to 1 (often in a branch's delay slot) and then tests it
(`beqz`), the value came from an inline that returns 1 on both paths:
`if (o->m_78 == 3) { o->m_04++; return 1; } return 1;`, with the caller
breaking out when it returns 0. With a single `return 1` after the `if`,
the test folds away (chunk_48's `TrafficCar::Update`).

**A jump table's targets follow the cases' order.** GCC lays out a
`switch`'s cases in the order they're written, so when the original's
jump table points to the code for case 8 before the code for cases 2 to
4, write case 8 first. The same goes for a compare chain's arms
(chunk_48's `TrafficCar::Update`).

**Two by-value struct arguments in one expression get two slots.** A
struct passed by value is copied to a stack temporary, and that slot is
freed at the end of the full expression. So two calls in one `||`
expression copy their arguments to different slots, and the frame grows
by one struct. In separate `if`s they share a slot. When the original
copies the same struct to two places (chunk_46's `TrackSection::Walk`: a
position at 0x18 and 0x28), the calls are in one expression.

**A conditional expression where an `if` keeps values in registers.**
chunk_48's `TrafficCar::Update` reads a time, adds `now` unless it's -1, and
stores it. Then it reads the object's kind again for the next table
lookup. Written `if (t != -1) t = now + t; o->m_48 = t;`, GCC kept the
kind from before the store. As `o->m_48 = t != -1 ? now + t : t;` it
reloads the kind as the original does. When the original reloads a
field after a join, try the conditional form.

**A field read in each loop rather than through a local.** Two loops that
wrap a distance by the track's length came out with the length in one
register and its copies missing, whether through a local or an inline's
parameter. Reading `tr->m_2C` in each loop's statement gave the
original's two copies, and with them every register of the function
after the loops (chunk_48's `TrafficCar::Update`, 491 off to 129).

**An index where the original's pointer starts after the loop's test.**
When the original sets up a table's pointer after the loop's entry
test (in the preheader), the loop pass made it from an indexed read:
write `tab[k][i]` in the loop, not `p = &tab[k][0]` before it and `*p++`
inside. chunk_48's `Traffic::Spawn` went from 71 off to 40 with it.

**The same call in each arm, not once after the join.** When an arm's
last call loads its first argument after the call before it and the
original reads it first (`lw $a0, 0xB8($s2)` before the name's `addiu
$a1`), the first scheduling pass may be putting it after the constant
arguments: in one block with the call before it, the load depends on that
call (memory) where the constants only have anti-dependences. If the
original's arms end in one call (a join label just before it), the
other branch's call written in each arm puts the next call in a block of
its own; jump2's cross-jumping later merges the two copies back, so the
code has it once. chunk_36c's `CModuleMr3::EndMenuRanked`: the 0xA8 branch's
`CModuleGameMenu::SetTextNamed(..., gMr3Time2Item, buf)` after the `if (run->m_00 == 0x20)`
written in both arms, with `r = 1` after the first vtable call and
`o->m_380 = 0` between the second's entry and its call (52 off to 0,
with GCSE on: chunk_36 cut again for it).

**A constant compared from a register.** Where the original loads a
small constant and compares the other way round (`addiu $a0, $zero, 1;
slt $v0, $a0, $v1`, the constant then shifted in the branch's delay slot
as the result), the constant is a variable clamped in place: `int z = 1;
int n = gOtBuffer->len; if (z >= n) z = n - 1;`. Written as the clamp
macro `OT_Z(1)` (`1 < len ? 1 : len - 1`) GCC folds it to `slti $v0,
$v1, 2` (chunk_70's `CardTask::DrawGaugeAt`, 121 aligned to 117).
- **`xori` then `bnez` for an equality test: the comparison kept in a
  variable.** `if (x == 8)` and `if (!(x ^ 8))` are both `li 8; bne`. The
  original's `xori $v0, $v0, 8; bnez $v0` is a `seq` (`xori`, `sltiu`)
  whose `sltiu` combine folded into the branch: `int champ = gGameMode ==
  8; if (champ && ...)`. chunk_34's `CModuleMr3::RaceOver` (group D14).

- **An arm's own call where the original jumps into the join's.** When
  one arm sets a call's first arguments (`addiu $a1, $zero, 2` in a
  `j`'s delay slot, `$a2` after) and jumps into the middle of the call
  the other arm falls into, the arm made that call itself with
  constants, and cross-jumping merged the two calls' tails. chunk_34's
  `CModuleMr3::RaceOver`: the 0xA8 arm's `i = 3; func(..., 2, 8, 1000, 0, 0);`
  and the other arm's `func(..., i++, 0, 1000, 0, 0);`, where one call
  after the `if` took `i++` and a `k` set in each arm (one instruction
  short, group D34).

### Loops

- **A counter times the stride, for an offset set after the loop's
  constants.** An offset stepped by a constant in the loop (`off +=
  0x330`) is set to 0 with the code before the loop, ahead of the
  invariants loop.c hoists. Written as a counter times the stride (`n *
  0x330`, `n++`), loop.c makes the same running offset of it (a giv), but
  sets the giv's 0 after the constants it hoisted. chunk_38's `CModuleMr3::Start`
  (the off loop: `i = 0`, the 0x42, the race, then the offset's 0).
- **The order the givs' pointers are stepped: a pointer biv stepped
  first.** With `for (i = 0; i < 30; i++) { slot = &arr[i]; ... }` every
  field's pointer is a giv of `i`, and loop.c emits their steps before
  `i++` in its giv list's order. With the element a pointer of its own,
  stepped before the index (`slot = arr; for (i = 0; i < 30; slot++,
  i++)`), the fields' pointers are givs of `slot` and are stepped in the
  other order, the element's own last (in the loop's branch delay slot).
  `i++, slot++` puts the index first instead. `SoundSlot::Collect` and
  `Voice::Collect` (the sound engine, group D1c) matched that way, the inner
  voice loop also as `sv++, j++`. It also lets loop.c reach one field
  through another's pointer: the offsets from a pointer biv are
  constants, which `express_from` needs (`Voice::Reset`'s `sw $zero,
  -6($v1)`, `unk4` through `unkA`'s pointer).
- **Which giv the others combine into: the last one, twice.** loop.c
  runs twice (`-frerun-loop-opt`), and in each pass (`-dL`: "giv at N
  combined with giv at M") a loop's address givs are combined into the
  last one in insn order; in the second pass the first pass's reduced
  register keeps its own insn and the rest combine into the last of
  them. So a packet loop whose original has one pointer for the last
  field it stores and another for all the others had that field's store
  last and the other pointer's field last before it; and a copy of the
  stepped pointer after the stores (`r = pk;` for `ADD_PRIM`, a `mult 1
  add 0` giv) becomes the first pass's target and gets a stepped register
  of its own (chunk_64's `Backdrop::DrawFace`: `r = pk;` between the loads and
  the texture stores, the stores in the order `uv0, uv1, uv2, tpage,
  clut`, gave the original's three pointers in all four loops; with the
  loaded values as block locals it then matched).
- **An array index with a constant in a variable of its own.**
  `&ot[abr + 0x8BE]` is folded into `abr * 4 + 0x22F8` (the multiply
  distributed); an original that adds first and then shifts (`addiu
  0x8BE`, `sll 2`, `addu`) had the index in a variable: `e = abr + 0x8BE;
  ADD_PRIM(&ot[e], r);` (chunk_64's `Backdrop::DrawFace`, 122 to 118
  aligned).
- **Which field's address loop.c leaves out of a combined pointer.**
  Reading five neighbouring `u16`s of a stepped struct pointer, loop.c
  makes one pointer serve three of the four offsets and gives the fourth
  its own: with each value's add in its read (`int u0 = u->m_02 + uv;`)
  the fourth read was left out, whichever field it was, and the adds were
  then scheduled in another order. chunk_38's `FaceAnimSetFrame` matched with
  the five reads into locals first, in the struct's order, and the adds
  after (`u0 += uv; ... c += clut;`): the original's `m_06` pointer for
  `m_02`-`m_06` and its own one for `m_08`.
- **Why a field's address giv doesn't combine: read the `-dL` dump.**
  `tools/try_func.py NAME --cflags=-dL` writes `gccdump.loop` with each
  giv's `mult` and `add`. loop.c's `express_from` combines a giv into
  another only when it can write one's `add` as the other's plus a
  constant; for fields of a struct pointer `r = &f->a[i]` the adds come
  out nested (`(plus (plus f 744) 56)`), and two such forms don't relate,
  so each field gets a pointer of its own ("giv at 250 combined with giv
  at 254" lists the ones that did). chunk_57's `CModuleMr3::ProgressGaugeDraw` is the case
  (its three pointers, one serving three fields: the next point).
  More exactly, `express_from` needs the first giv's add to be a
  constant: any giv whose add holds a register (the array's base `f`,
  or a pointer behind `OPAQUE` added to `i * size`) can't take another.
  A racer pointer stepped by the `for` (`r--`) makes the fields `r +
  const` and the first pass combines them as the original does (the
  field read last takes the others), but in `CModuleMr3::ProgressGaugeDraw` the second
  pass then reduces two of them again off the new pointer (group D26).
- **A giv left unreduced by the second pass: its biv stepped in two
  places.** strength_reduce takes `add_cost` (4 on this target) off each
  giv's benefit for every increment of its biv (`benefit -= add_cost *
  bl->biv_count`) and reduces a giv only if `lifetime * threshold *
  benefit >= insn_count` (`-dL`: "giv of insn N not worth while, X vs
  Y"; threshold is 62 in a loop without calls). When the original keeps
  two fields off a pointer the first pass reduced (`lw 0x28($t3)`, `lb
  0x33($t3)`) and ours makes one of them a pointer of its own in the
  second pass (combined, two DEST_ADDR givs of benefit 3 are worth it with
  one increment), the original's pointer was stepped in two places: each
  path to the loop's end with its own `r--` (cross-jumping merges the
  tails afterwards, so the original shows one step). chunk_57's
  `CModuleMr3::ProgressGaugeDraw` (group D70): the racer drawn through `skip: r--;
  continue;`, the racer not in the race through an `r--` after its `if`;
  the first pass's three-field giv is then `3 * 62 * (9 - 8) = 186`
  (reduced), the second pass's two `2 * 62 * (6 - 8)` (left), the
  original's three pointers (78 to 55 aligned with the registers after
  it). With three steps nothing is reduced.
- **A loop the loop pass never saw.** When the original recomputes
  `x + i * 16` and `&table[i]` from the counter on every pass, with
  nothing hoisted, although loop.c would strength-reduce them, the loop
  was written with a label and a `goto` (`if (n) { next: ...; if (++i <
  n) goto next; }`): without the loop notes loop.c skips it, and its
  references aren't weighted by loop depth either, which moves the saved
  registers too. The boot executable's `WorkBuf::DecodePicture` (BS pictures):
  128 aligned to 91 with that alone (32 now); its inner `for` loop stays
  a loop, strength-reduced like the original's.
- **A counter decremented at the top of the body.** When the original
  starts a loop's counter in two steps (`addu $s0, $v0, $zero; addiu $s0,
  $s0, -1`) and adds 1 back after the loop where nothing reads it, the
  counter was decremented at the top of the body (`k = strlen(s); for (i
  = 0; i < 3; i++) { k--; ... }`): loop.c moves the decrement to the
  loop's end and makes up the first pass before the loop and the last
  after it. Written as `k = strlen(s) - 1; for (...; i++, k--)` it's one
  instruction, and the loop's registers shift (chunk_17's
  `Cockpit::Update`, 183 off to 66).
- **A second induction variable, or one derived from the counter.**
  When the original sets up a value stepped with the counter (`y` by 10
  in `$s0`) *after* the loop's hoisted constants, it was derived from the
  counter (`i * 10 + 0x5B` at each use) and strength-reduced by loop.c,
  which puts the new register's start after the hoisted insns. A
  variable of its own (`for (i = 0, y = 0x5B; ...; i++, y += 10)`) is
  set before them (chunk_29's `Track::DrawRecords`, 52 to 48 aligned).
- **One element pointer stepped, not an index from the base.** chunk_31's
  `Race::SortPlaces` reads a dozen fields of each of five bikes. Written as
  `&r->m_2E8[i]` each time, GCC's loop pass made a pointer for every field
  (320 off); one pointer stepped by the element's size (`k = (Rank31 *)((u8
  *)k + 0x568)` in the `for`) gave the original's three (227 off, then
  150 with the rest of its notes).

- **Several loops over one list, its head tested once: `do`/`while`
  inside one `if`.** chunk_26's `ModuleRunner::Frame` walks the same list four
  times; the original tests the head once (the branch skipping all four
  loops) and no loop tests its node on entry. `if (all) { n = all; do {
  ... } while ((n = n->m_next)); ... }` gave it; `for` loops tested the
  node again before each.
- **A count tested after a search loop: `if (k) do { ... } while
  (--k);`.** When the original's loop test of the count jumps straight to
  the not-found result (`i = -1`) and the call's exit (a `break`) still
  tests the count after the loop, write the loop as a `do`/`while` with
  the decrement in its test under one `if`. As `while (k && !f(...)) {
  ...; k--; }`, CSE after the loop pass knows `k` nonzero on the call's
  exit and drops the test there, or (through a flag) the loop's test can't
  be threaded past it (chunk_04's `CollFace::FindIn`, 1 off to matching).
- **A loop GCC doesn't rotate: `while (1)` with the bound tested
  first.** When the original keeps a search loop's bound test at the top
  (`bltz` before the body, a `j` back to it at the bottom) and indexes the
  array afresh each pass, write `i = n - 1; while (1) { if (i < 0)
  break; ...; if (found) break; i--; }`: GCC leaves that loop as written.
  As `for (i = n - 1; i >= 0; i--)` it was rotated (the test moved to the
  bottom, a pointer stepped), and a `goto` loop came out worse (chunk_60's
  `ScreenList::Find`, from 13 off).
- **A loop entered at its body: `do`/`while`.** chunk_38's loops over
  the five bikes jump into the body and test the count at the top of the
  next pass: `i = 0; b = r->m_2E8; do { ...; b++; } while (++i < 5);`
  gave that layout, a `for` didn't. A `continue` in it skips the `b++`,
  as in the original's `CModuleMr3::ReplayCheck`, whose "no time" path counts on
  without moving to the next bike.
- **A loop whose test does the work: `while (a, b, cond)`.** When the
  original jumps into a loop at a block that loads the next element and
  calls something before its test, and the test branches back to the
  body (the other exits being tests at the body's top), the work is in
  the `while`'s condition: GCC puts a `while`'s test after the body and
  enters with a jump. chunk_41's `MotoBase::AvoidBikes` walks the bikes ahead
  with `while (p = b->m_30, d = Track::Gap(t, at, &p->m_1B4), d <=
  t->m_38) { if (d < -0x1FFF) break; ... }`; written as `for (;;)` with
  the test at the top, the loads came first and the branches the other
  way (85 off to 23, with the call's arguments in locals).
  The work can be an inline too: chunk_05's `Track::Seek` searches the
  track's points forward or back, each loop jumping into its point test
  with the step laid out first; `while (tab = t->m_sections, p = *pt,
  !InGateSpan(t, tab, s, p, to)) { ...step... }`, the test an inline returning
  0 or `to < b`, gave that layout (18 opcode runs to 11). As a statement
  expression (`while (({ ...; !in; })))`) the flag is made a value
  (`sltiu`) before it's tested.
- **A field stored before the pointer is copied.** chunk_45's
  `SceneSoundSet::Start` links free nodes into a list in a loop: `nd->m_next =
  prev; nd->m_0C = 0; prev = nd;` matched; with the clear after `prev =
  nd;` the loop pass made a pointer of its own for the field, stepped
  with the node's, which the original doesn't have (44 off).
- **Indexed afresh, for a pointer per field.** chunk_49's
  `Traffic::FreeCar` searches for a free entry, wrapping at the end; the
  original steps one pointer for the entry and one for its flags word and
  resets both on the wrap. Written with an entry pointer stepped by hand
  there was one pointer; indexed each time (`(&b[i])->m_80`, `return
  &b[i];`) the loop pass reduced both as the original. A field read twice
  gave the second register its copy (`start %= p->m_30; n = p->m_30;`,
  the original's `addu $t0, $v1, $zero`). chunk_74's `KeySeq::Feed` is
  the same: four `addiu $tN, $a1, 4/8/12/16` before the loop and five
  `addiu ..., 0x20` at its end are the fields' pointers of `s[i].m_xx`;
  written `for (...; i++, s++)` with `s->m_xx` it was 94 of 100 off,
  with `s[i].m_xx` 13 (and 0 after two register fixes).
- **The element and the next one's address.** chunk_64's `Anim::LinkParents`
  keeps the element and its successor (computed early, in a delay slot):
  `Chan64 *c = p++;` at the top of the loop. Stepping `c++` at the bottom
  gave pointers to the fields instead.
- **Stores through `p[1]` after the step, for the fields' pointers.** When
  the original walks a short vector's `vy` and `vz` with two pointers and
  stores `vx` at `vy - 2`, and GCC keeps the element pointer itself for
  `vx`, write the stores at an offset: the pointer starts at the last
  element, steps down first and stores through `out[1]` (`out--; f(...);
  out[1].vx = x; out[1].vy = y; out[1].vz = z;`). No store is then at the
  pointer itself, and the loop pass reduces the fields as the original's.
  chunk_51's `CanimVertex::Start`, `CanimVertex::KeepState` (5 off to 0) and
  `CanimVertex::ApplyKey`, whose source side reads `from[1]` after `from--` in
  the call's arguments.

- **A found case's return out of line.** chunk_31's `Race::RankOf`
  returns the index from the end of the function, the loop's pointer
  decrement in the test's delay slot: `if (*p-- == k) goto found; ...
  return -1; found: return i;`. `return i;` in the loop placed the return
  inline, and `break` merged the two returns.
- **The order of the increments.** chunk_31's `Race::FreeBikes` increments
  its counter before the bike pointer and the pointers GCC derives from
  it; `i++; b++;` at the end of a `while` matched, where `for (...; i++)`
  put the counter last.

- **A `goto` into the branch after the loop.** chunk_48's `TrackSections::FindPointBehind`
  leaves its loop for the branch below when a value is negative, without
  the test after the loop: `if (r < 0) goto back; ... } while (t >= 0 &&
  ...); if (t < 0) { back: ...`. A `break` needed a copy into `t`.
- **A loop GCC won't rotate: `goto`.** chunk_46's list search tests the
  node at the top and loops back on "not found":
  `next: if (n) { found = ...; n = n->next; if (!found) goto next; }`.
  chunk_65's `RenderVertex::DrawEdges` draws a polygon's edges, then the closing
  one, with a count from `n - 1` that isn't tested on entry: `n--; do {
  ...; p++; } while (--n);`.
  chunk_32's `Mr3Script::Start` jumps to its test first and steps the index
  just before it: `goto test; next: i++; test: if (i < n) { ...; if (!r)
  goto next; }`; `for`, `while` and `while (!r && i < n)` copied the
  test before the loop.
  `while`, `do`/`while` with a `break`, and self tail recursion all came
  out rotated.
- **A search with its bound at the top and its result at the bottom.**
  chunk_24's `ModuleRunner::Post` tests `i < 8` at the top of each pass and
  loops back while nothing's found: `while (!t) { if (i >= 8) break; ...
  }` (with `t` 0 on entry GCC drops the first test of `!t`). A `goto`
  loop gave the layout but no hoisting of the loop's constants; `for
  (;;)` and `do`/`while` came out rotated.
  The same layout comes from `while (!found && n)`: chunk_26's
  `ModuleRunner::Remove` and `ModuleRunner::Add` test the node at the top and the
  flag at the bottom, and matched so; `while (n && !found)` put both
  tests at the bottom.
- **Empty constructors' loops.** A static object whose arrays' elements
  have empty constructors leaves count-down loops with nothing in them
  (chunk_46's `SfxStaticInit`). Written `i = 63; do {} while (--i !=
  -1);`, GCC folds the first decrement into the constant; with the
  array's (dead) pointer stepped inside, `do { q += 4; } while (--i !=
  -1);`, it doesn't.
- **Load before the loop what the original loads before it.** A value
  read inside the loop's condition (`*(int *)key == names->name`) was
  loaded after the loop's first test; `k = *(int *)key;` before the loop
  matches (`Dir::SetGroupVolume`).
- **Scan a table as a struct array** with a plain `for` and the global
  re-read each time, when the original reloads it after every call:
  `for (i = 0; i < dir->count; i++) if (!f(name, &dir->entries[i])) return
  dir->entries[i].value;` (`Dir::Find`). Byte offsets and a `do` loop
  had the increment and the offset add in other places.

- **Jumping into a loop.** The original can enter a loop in the middle,
  skipping its first test. GCC only does that itself when it can prove
  the test; when it doesn't, write the jump: `goto body; test: if (n ==
  0) goto done; body: ...; if (more) goto test;` (`SndEngine::WaitQuiet`).
- **Two tests, at the top and at the bottom.** A loop that tests its
  count on entry and its exit condition at the end, `top: if (j < n) {
  ...; j++; if (o->m_3D == -1) goto top; }`, is a `goto`: a `while` with a
  `break`, a `for` with both tests and a `do` were 27 to 48 instructions
  off (`Cobjet::SetLods`).
- **A `goto` loop isn't a loop to the loop pass.** It hoists nothing out
  of one. Constants the original keeps in registers across such a loop are
  locals set before the label (`CobjetList::FreeSlot`, `CobjetList::FindParentIndex`).
- **A multiply or divide by a constant done in a register.** When the
  original multiplies by a constant with `mult` (`addiu $a2, $zero, 0xB33;
  mult $a1, $a2`) or divides with `div` by a register holding 500, where
  GCC would use shifts or the inverse's multiply, the constant reached the
  operation as a variable at expansion: a local set before
  (`lin = 0xB33;`) or an inline's parameter (`RandomBelow(500)` returning
  `rand() % n`). CSE propagates the constant afterwards, but a `mult` or
  `div` already expanded stays (chunk_46's `BikeSoundB::Update`).
- **A constant fold can't reassociate: an inline call returning it.**
  `(b << 16) | ((g << 8) | 0x64000000) | r` is folded at the tree level
  into one that ors the constant into `b << 16` first; the original ors
  it into `g << 8` (`or $v1, $v1, $s6` after `sll $v1, $v1, 8`). A local
  set to the constant fixes the order but, set in several places of a
  loop, it's no longer hoisted (the original keeps 0x64000000 in `$s6`);
  `static inline u32 NoFold(u32 k) { return k; }` called in its place fixes
  both: fold sees a call, and after inlining it's a constant's pseudo,
  set once, which the loop pass hoists. chunk_55's `Font::DrawEditing` (a
  sprite's colour written in eight places), from 388 off to 66 with the
  next one.
- **`len > z` and `z < len` compile differently.** The ordering table's
  `z < len ? z : len - 1` with `z` 1 became `slti $v0, $len, 2; beqz`;
  the original sets 1 in a register and compares it (`addiu $v1, $zero,
  1; slt $v0, $v1, $a0; bnez`), its `* 4` in each arm. Written `len > z`
  in an inline taking `z`, it matched everywhere (chunk_55's
  `Font::DrawEditing`: 319 off to 66). As a macro (fold sees the constant)
  or with `z < len`, it didn't.
- **A load the original never uses.** A `lw` whose register is
  overwritten before any use (chunk_46's `BikeSoundA::Update` reads the bike's
  speed and drops it) survives when its value fed something removed only
  after life analysis: `sp = r->m_110; if (sp < 0) sp = 0;` with `sp` never
  used again kept the load where a plain unused read was deleted.
- **A constant compared with a variable.** A `switch`'s case values are
  literals and stay in the loop; compared with a loop-local constant
  (`kind == two`) the `2` is hoisted with the others (`CobjetList::ResolveTextures`).
- **Hoisted in order of first use.** The loop pass hoists a loop's
  constants in the order its statements first use them; a loop-local
  constant declared in the innermost block, where it's used, lands in
  the original's place (`int v = (dir & 0xF) << 8;` after the id test,
  `Seq::TurnLinks`).
- **A call in the loop's condition.** GCC copies a `while` loop's exit
  test before the loop, unless it contains a call: `while (n && (r =
  f(g, v), g++, !r))` keeps the original's test-at-the-top layout, the
  comma placing `g++` after the call (`CollFace::FindIn`).
- **Empty loops count from one more.** `i = 10; while (i--);` compiles to a
  count from 9 with the decrement first: the original's constant is one
  less than the source's (`CobjetStaticInit`).
- **Loop shape under 2.91.66.** 2.91.66 keeps an up-counting `i` and walks
  the fields with separate pointers where 2.95.2 makes one count-down
  pointer. A loop compiled the "wrong" way is a hint to check the
  compiler before reshaping it (see above).
- **`(&a[i])->field`, not `a[i].field`, when the original walks the
  fields with pointers.** GCC's loop pass hoists an invariant (here the
  array's address) only when it saves enough: roughly, the number of
  times it's computed times its lifetime against the loop's size. Written
  `a[i].field`, the address is computed once into a register that's then
  reused, which isn't worth hoisting in a long loop, so no field gets its
  own pointer and the loop indexes `i * 16 + a` every time. Each
  `(&a[i])->` computes the address anew: hoisted, and every field becomes
  a pointer stepped by the element size, as in the original
  (`Voice::UpdateAll`, `Voice::StopAll`; `VOICE(i)` in
  `include/langimg/sound.h`). Outside loops too, it changes the order
  of the address's terms: `(&w->emitters[i])->flags = 1` (`SndWorldTakeEmitter`). `--cflags=-dL` shows which case you're in
  (`not desirable` / `not worth while`).
- **A constant set before the loop, a pointer walking it.** chunk_31's
  `Race::MakeBikes` sets -1 before the pointer for a one-element loop
  counting down: `s8 none = -1; s8 *p; for (i = 0, p = r->m_1E2B; i >= 0;
  i--) *p-- = none;`. Indexed (`r->m_1E2B[i] = -1`) GCC added the index
  each pass; with the literal or the local set in the body, -1 was
  hoisted after the pointer.
- **Constants set inside the loop.** A constant the original holds in a
  saved register across the loop (`-1`, `1`, `0xFF`) is one GCC hoisted
  out of it. Written as a literal it may stay in the loop, or be hoisted
  later than the original's; as a local set at the top of the body
  (`s8 none = -1;`, `int bit = 1;`, `u8 end = 0xFF;`) it's hoisted
  first, before the addresses, in the original's order
  (`Voice::StopAll`, `Voice::UpdateAll`, `SndEngine::Play`, `SoundSlot::KeyOff`).
  Its type matters: the chain's terminator compared with a `u8` note
  field only matched as `u8 end` (`SoundSlot::KeyOff`). chunk_20's
  `ScenePage::GroupsInit` passes 1 and -1 to a call in a loop from saved
  registers: `int one = 1; int none = -1;` at the top of the body.
  chunk_38's `CModuleMr3::RaceEntryStep` compares its kind with 3 and then 1, the 1
  set in the first `bne`'s delay slot in `$a0`: `int one = 1;` declared
  before the kind (and `kind == one`) gives that, and with `$a0` reused
  the prologue copies the parameters in the original's order.
- **An element's address once.** Where the original computes
  `&slot->voices[n]` once, uses it twice and passes it on, write it so:
  `sv = &slot->voices[n]; sv[0].unk1 = x; sv[1].unk1 = x; f(..., sv);`
  (`SndEngine::Play3D`, `SndEngine::Play`).
- **The step's order.** A loop over the bikes with a pointer and a count
  increments the pointers first: `for (i = 0; i < 5; b++, i++)`;
  `i++, b++` put the count's `addiu` first (chunk_33's `CModuleMr3::EndCrashes`).
- **A second value stepped in the body.** Where the original reloads the
  loop's bound before the count's `addiu` and steps a second value in the
  branch's delay slot, the second step is a statement of its own after the
  call, not in the `for`'s step: `for (i = 0; i < g->m_04; i++) { f(g, j);
  j += st; }` (chunk_59's `ScreenList::Make`, 141 to 4 off).
- **A count and an end per loop.** chunk_33's `CModuleMr3::CountEntries` counts
  over the same five bikes twice; with one count and one end pointer for
  both loops, the first loop's two registers swapped; with a second
  count and a second end they took the original's (the function matched
  with the constant below).
- **Two counts through an inline function.** chunk_37's
  `CModuleMr3::StoreEntryOrder` counts the same bikes twice, by kind, and copies each
  count out of one register: an inline function taking the run and the
  kind, called with `o->m_378` each time, matched.
- **Count-down copies behind a test.** The same function copies with a
  count going down to 0 behind a `blez`: `if (n > 0) do { ... } while
  (--n);`. `for (k = 0; k < n; k++)` kept the count going up (`slt`). Its
  last loop, a `blez` on `4 - n` and a `bgez` at the bottom, is `k = 4 -
  n; if (k > 0) do { ... } while (--k >= 0);`.
- **A loop counter of its own.** A counter later reused for something
  else (a call's result) swapped a loop's two registers; a separate
  variable matched (chunk_37's `CModuleMr3::ResetEntry`).
  chunk_29's `Race::PostModules` (12 off to 2 with the counter its own,
  then matching): one `i` for four loops kept the last loop's counter and its
  two strength-reduced pointers in the reverse of the original's
  registers; `int j` for the last loop gave them.
- **A constant subtracted from a register: CSE forgets at the loop's
  label.** `x -= 0x6487E` is always `addu` of `-0x6487E` (fold, then CSE,
  turn `x - C` into `x + -C`, `U` suffix or not). The original's `subu`
  from a register set in the loop's preheader is a variable set just
  before the loop, inside an `if` that repeats its test: `if (x > pi) {
  int t = pi * 2; while (x > pi && i < 100) { x -= t; i++; } }`. CSE
  knows `t` (and folds `pi * 2` into `lui`/`ori 0x6487E`) up to the loop's
  label, not past it, so the body keeps `x - t`. For the same reason the
  original's later loops have `negu` and `sll` of `pi`: past the first
  loop's labels CSE no longer knows it (chunk_17's `CobjetMotoHumain::UpdateObject`).
  When the constant fits an immediate (a short angle's 2 pi, 0x6486), a
  `t` set before the loop is folded into an `addiu` all the same: write
  the product in the body instead (`b->m_72 -= sp * 2;`). The body's block
  doesn't know `sp`, loop.c hoists the product, and the CSE pass after the
  loop folds it to 0x6486 in the preheader, leaving the `subu` with its
  register (and, there, the angle reloaded at the loop's top as the
  original does; chunk_17's `CobjetMotoHumain::UpdateObject`, 4 off to matching).

**A pointer copied into another saved register before a loop** (`addu
$s2, $s6, $zero` in the preheader, with `$s6` still used after the loop)
is a field the loop names by its struct, not through the outer pointer:
the loop moves `&p->m_n2` out into a pseudo of its own, and the CSE pass
after the loop finds it equal to the outer `n2` and makes it a copy. With
`n2` itself in the body there's no copy (chunk_05's `TrackPlaceBike`: its
two walks along the track went from 37 opcode runs to 30, the first walk
matching). The inlines in the body taking `&p->m_n1` also give the mix of
a folded first field (`lw 0x14($s1)`) and the others through the copy.

**Pointers walking arrays: index them instead.** When the original's
loop pointers start at `(o + 0x43C) + i * 4` (the base's `addiu` first,
then an `addu` with the scaled index first) and step down each pass,
the source indexes the arrays (`o->m_BC[i]`, `&o->m_49C[i]`, `i--`) and
the loop pass strength-reduces them into pointers. Written as pointers
(`q = &o->m_43C[i]; ... *q--`), GCC adds `i * 4 + 0x43C` to `o`; a base
pointer local (`b = o->m_43C; q = &b[i];`) gives the original's two
instructions with the `addu`'s operands the other way round. chunk_27's
`CModuleMr3::DisplayOn` (with the call above, 75 off to matching).
The same goes for stepped pointers that the original spills: stack slots
updated at a loop's bottom (`lw $t3, 0xB4($sp); addiu $t3, 4; sw`) are
loop.c's givs, spilled; a user pointer stepped by hand (`Pl32 **pv =
o->m_43C; for (...; j++, pv++)`) is a variable with a slot of its own,
and its start can be shared with a later loop's `&o->m_43C[j]` by GCSE.
chunk_32's `CModuleMr3::DrawBikes` (group D41): its two loops' `pv` and `pk`
written as `o->m_43C[j]` and `o->m_BC[j]`, 92 to 24 aligned, and the
earlier waves' register troubles (`j` in a saved register where the
original spills it) went with them. Its bikes' loops then took the
original's increments with `b++, i++` for `i++, b++` (the givs are
stepped in the order of the increments).

**A table read once though the loop stores through pointers: declare
it `const`.** When the original loads a global table's entry before a
loop (`lw $v0` in the test before the loop, `addu $t8, $v0, $zero` in the
preheader, `$t8` compared each pass) and GCC reloads it in the loop's test
because the body stores through `int *` parameters, the table is `const`:
loop.c only hoists a load that can't alias the stores, and GCC knows that
only for a read-only object read directly (`extern const int T[];` and
`T[k]`, an `ARRAY_REF` of the declaration). Through a cast pointer
(`*(const int *)((const u8 *)&T + (k << 2))`) the load stays in the loop
(chunk_49's `Traffic::PatternSpan`, 49 off to 39 with this alone). The same
reasoning would let a const table's load be scheduled across a store.

**The index added before the table's address: declare the table small.** (The same small-or-split
choice as under "Unsplit addresses" above, seen from an array's index.)
An `ARRAY_REF` of a global array loads the array's address (`lui`/`addiu`)
before it computes the index, when the address isn't a valid memory
address by itself; the original's `sll` of the index first, then the
address, `addu` of the two, is what GCC does when the address is valid:
when it takes the array for `-G` small data. Declare the array with a size
that fits (`extern const int T[2];` under `-G8`, whatever its real size):
GCC then forms the sum with the index already in a register, and the
address is still `lui`/`addiu` since maspsx only uses `$gp` for the
symbols it is told about. A cast pointer gives the same order but loses
`const` (above). chunk_49's `Traffic::PatternSpan`: its count table, 8 off to 4
with this; `[3]` or `[16]` stays at 8. A table too big for that (an array of
structs) is declared as 8 bytes of `u8` and indexed through a cast to its
real type (`&((BikeSoundSet(*)[2])gBikeSoundSets)[k][bk]`): chunk_46's
`BikeSoundA::Update`, 16 off to 3. The same declaration also keeps a table's
whole address in one saved register for two uses (`lui $s5; addiu $s5`
after a join, then `addu $v0, $v0, $s5` twice), where the full-size array
gave a `lui` in each branch's delay slot and an `addiu` at each use:
chunk_22's `SceneKeyPress` and `SceneKeyBack` matched with `extern int
gSceneKeyTakenArr[2] __asm__("gSceneKeyTaken");` (37 and 97 off before). In a
struct table read at a large offset (chunk_24's `CModuleGameMenu::FillResultPages`, the slots
at 0x15B0 of an 8-byte-declared alias) it gives the index-first order but
GCC still folds 0x15B0 into the base (934 off to 540).

**A store's constant materialized before the loads it follows.** When the
original sets a constant's register first (`lui`/`ori` at the top) but
stores it after a load (`lw` then `sw`), the store comes after the load
in the source and the constant is a local set first (`int m = 0x7FFFFFFF;
... s = ids[0]; *lo = m;`). Written as `*lo = 0x7FFFFFFF;` before the load,
the load depends on the store (`lo` may alias the table), and after it,
the constant is built late. chunk_49's `Traffic::PatternSpan`, 4 off to matching.

**Signed loads of shorts mean int arithmetic.** When the original reads a
short struct's fields with `lh` (or `lhu` then `sll`/`sra` 16) to
subtract them and store the result back into a short, the difference was
an int: `t.x = c.x - a.x` is done in 16 bits from `lhu` loads. Read
into an int variable first and the other value subtracted after (`int x1
= c.x; ... x1 -= a.x;`), the loads are signed and come in the variables'
order (chunk_50's `CanimMove::AngleTangents`, 104 off to matching).

**One table read written three times, no local.** chunk_48's
`Traffic::Spawn` passes a kind's section (`kk`, read from a table by the
loop's index) to a call and indexes two more tables with it. With `kk`
a local, the loop pass met the store `buf[i] = o` and the table read in
another order and swapped the two strength-reduced pointers' saved
registers; with the read written out at each of its three uses (a macro,
`KIND48(k, i)`), CSE still makes one load of it, and the pointers come
out in the original's registers (8 off to matching). The permuter found
it.

A loop whose test of a count comes at the top of the body every pass,
with a flag tested at the bottom (`beqz $s2, top`) and nothing tested
before the loop, is `while (!done && i < n)`: GCC rotates the loop on the
flag, known 0 on entry. With `while (i < n)` and `if (done) break;` it
copies the count's test before the loop (chunk_37's `CModuleMr3::RaceEntryFindSection`, 75 off
to 0).

A count over the five bikes whose loop compares the bike's pointer from
before its decrement with the first bike's (`addu $v0, $v1, $zero` in the
body, then `bne $v0, $a2, top` with the decrement in the delay slot) is an
explicit pointer loop, `b = &r->m_2E8[4]; do { ... } while (b-- !=
r->m_2E8);`. Written with a counter (`for (i = 4; i >= 0; i--)`, or `do
... while (i--)`), even in an inline function with a counter of its own,
GCC keeps the counter and its `bgez` (chunk_36b's `CModuleMr3::RaceReset`).
But count before keeping a shape that only matches locally: there the
pointer loop lacks the original's copy of the run's pointer before it, and
every later register shifts (802 off); with the counter, one instruction
more, the rest lines up (412 off).

**A row's offset added inside the loop.** When the original's loop
pointer is the struct at the row (`r + i * 0x40`, set up as `addu $t2,
$a0, $zero` among the other loop pointers) and the field's offsets are
added in the inner loop's setup (`addiu $a1, $t2, 0x1A8`), the element was
cleared through an inline that takes it: `m_splits[i][j].Clear()`, a
`RaceSplit` method setting both fields. The inline's `this` is the
element's address, which GCC builds as the race plus the row and column,
then the array's offset, so the outer loop reduces `r + i * 0x40` alone.
Written out, `m_splits[i][j].m_time = -1` folds the offset into the giv
(`r + 0x1A8`) and the row isn't reduced (78 off); so did a row pointer, a
reference to the row, the pointer stepped and a flat index. Before #1617
the match was `char *row = (char *)r + i * 0x40;` then `((RaceSplit *)(row
+ 0x1A8))[j]`. chunk_31's `Race::ResetTimes`; CModuleMr3::RaceStart
clears its rows with the same method.

**A field reloaded at a loop's top.** A wrap loop on a `short` field
(`while (b->m_72 > sp && n < 100) b->m_72 -= t;`) can carry the stored
value across the back edge in a register (`addu $v1, $v0` after the
`sh`), where the original reloads it with `lhu` each time round. Written
through a pointer to the field (`short *a = &b->m_72; while (*a > sp &&
n < 100) *a -= t;`) the reload comes back. chunk_17's `CobjetMotoHumain::UpdateObject`
(34 to 20 off); the pointer's own register and a folded constant are
left, so it's a step, not the original's form.

**A table row indexed afresh each pass: one pointer bumped between its
words.** When the original rebuilds a row's address from the counter in
each pass (`sll $v0, $s0, 3` in the back branch's delay slot, then
`addu` a hoisted base and `lw` at 0 and 4) where GCC strength-reduces
the two reads into two walking pointers (an extra saved register and a
bigger frame), read the row through one pointer bumped in between:
`int *e = tab[n]; int x = *e++ - 0x20; int y = *e + 0x20;`. `e[0]` and
`e[1]` (or `tab[n][0]`, `tab[n][1]`) are still reduced. chunk_33's
`CModuleMr3::DrawSlipstream`, 46 to 13 aligned with that and two other edits.
The same when an inline's row index becomes a constant: chunk_35's
`RestartRacer` clears `o->m_378->m_54[n].m_t[j]` with `n` 1 or 0, and GCC
strength-reduced `j * 4` with the row's offset folded into the counter
(`addiu $a0, $zero, 0x20`, then `+ 4`); the original reloads `m_378` and
indexes from `j` in each pass (`sll $v0, $a1, 2`). A row pointer read
in the loop's body (`u32 *tt = o->m_378->m_54[n].m_t; tt[j] = -1;`) gives
that (`CModuleMr3::LapRestart`, 55 to 2 aligned with the edits below).

**A test another one implies: an `if` of its own.** `if (tm > 0 && tm !=
-1)` loses its second test (GCC folds it away; `tm > 0` already rules
out -1). The original keeps it (`blez`, then `addiu $s3, $zero, -1; beq
$a1, $s3`, with the -1 reused for a later argument): `if (tm > 0) { if
(tm != -1) { ... } }` does (chunk_35's `CModuleMr3::LapRestart`, which also got
two saved registers back in order from it).

**A copy at the loop's exit that uses the loop's hoisted address: in
the condition.** When the code after a `while`'s test (rotated to the
bottom, the loop entered with a `j` to it) stores through a register the
loop hoisted (`&t->m_08` in `$s3`), that code is in the loop: written
after the `while` it gets the address again from the spilled `t`. In the
condition, `while (k = -1, f(...), !g(...) || (VecCopyL04(&t->m_08, v),
0))`, it stays at the test, inside the loop notes; branches in the body
that copy and leave the same way can each copy for themselves, as
cross-jumping merges their stores (chunk_04's `CollPos::Move`, 73 to 29
aligned).

**Where a loop constant is declared sets loop.c's hoisting order.** The
movables leave the loop in the order their sets appear in the body: a
pointer to a constant table declared at the top of the body
(`s8 *tab = (s8 *)0x1F8003D0;`) is hoisted before a constant stored in a
later branch (`p[0] = 0x09000000`), declared in the block that uses it
(near the body's end) after it. Set from a base pointer of the enclosing
block (`(s8 *)(sp + 0x3D0)`, `sp` itself a constant) rather than from the
literal, the indexed adds also keep the pointer as their first operand
(`addu $v1, $t6, $v1`); from the literal they swap. **Case:** chunk_63's
`Anim::DrawKind1` (Group 4ah).

**The order of the reduced givs' inits: the latest giv in the body goes
first.** strength_reduce emits each reduced giv's init before the loop in
its giv list's order, and record_giv prepends, so the list (and the
`giv at N reduced to` lines in `-dL`) runs from the body's end to its
start. Givs of one address are combined into the latest of them that is
replaceable (combine_givs walks the same list), so a giv's init goes where
its latest use in the body puts it; a use whose address CSE or GCSE
folds into an earlier one's register isn't a giv of its own. The steps
are emitted in the same order, before the counter's increment. To move one
init earlier, add a later use of the same address that the reduced
register then serves, in a form GCSE doesn't fold: chunk_68's
`MenuConfigurationShow` (2 aligned to matching, group D20f) set `$s7`'s `s + 0xC0`
after the `0xE0` slot's address; `Flag68 **c0 = s->m_C0;` before the loop
and a dead `dead = (int)&c0[i];` in the first arm (both givs add the same
register; `found += dead;` after the loop keeps it through CSE, flow deletes
it after loop) made the `m_C0` giv the later one and its init the earlier.
The use has to fall between the givs whose order it fixes: in the third
arm, after the `m_B0` and `sel` givs' last uses, it went before theirs too
(2 to 4).

**Stores through copies of one pointer: `do { } while (0)`s around
them.** A run of stores where the original copies a pointer (`addu $a1,
$a0, $zero`) and stores through each copy, with no loop in sight.
**Read first (group D100 of issue-58):** for `TrickMsg::Place` none of
what follows was the answer. Plain array stores (`h->m_08[i] = v;`, no
inline, no `do`) give the original's copies of the row by themselves;
the inlines were there only to stop `lhu` narrowing of the int reads,
and a volatile source pointer (`volatile Box57 *w`) does that instead,
matching the function. Before reaching for loops around stores, try
the plain stores and fix the narrowing another way.
chunk_57's `TrickMsg::Place` stores five fields of one row with the row in
`$a0` and three copies; its two arms with the stores grouped
`do { 08; 04; } do { 10; do { 18; 1C; } }` and
`do { 08; do { 04; do { 18; 1C; } } }` went from 23 to 12 aligned (a
script tried every nesting of up to three or four loops per arm; inline
helpers taking the row, plain or nested, lose the copies). It isn't
loop.c, as first thought (group D28): `-dL` calls every one of those
loops "phony" and leaves them alone. The copies come from three things
(group D28b):
- each inline call's pointer parameter is set twice (`d = h + 2i; d +=
  off`), so CSE doesn't merge the parameters, and every store keeps its
  own `h + 2i` (combine moves the offset into the address);
- after reload, `reload_cse_regs` turns each of those sums into a copy
  of a hard register that still holds the same value (the lowest
  numbered: the 0x04 parameter's `$a1` from the 0x08's `$a0`). Once that
  register has been loaded with something else, the next copy is taken
  from a copy (`TrickMsg::Place`'s 0x10 parameter, `$v1` from `$a1`,
  because the 0x10 value's load into `$a0` came first);
- the loop notes are scheduling barriers: in sched1's dependences every
  insn after a `do`'s `NOTE_INSN_LOOP_BEG` depends on the first insn
  after it, and the last insn before an inner `do` is depended on by
  everything after. The nesting decides which sums can move ahead of
  which loads, so it decides which register still holds the row when
  `reload_cse_regs` gets there, and which registers local alloc gives the
  parameters.
So to have a store use a copy made earlier, its pointer has to be a
twice-set variable set earlier, in the same block. A local `q = h + 2i;
q += 8;` set after the first store in the first `do` and used by the
0x10 store gives the original's shape (`addu $t0, $v1` right after the
first load, the 0x08 store through the row and the 0x10 one through the
copy), but local alloc gives `q` `$t0` (`$a0` to `$a3` are taken over
its longer life), which moves every global after it (55 aligned).

**Dead loads before a loop: `KEEP_LIVE` on the value.** chunk_48's
`TrackSections::WalkToNext` has `lw $t2, 0x138($sp)` (the stack parameter `x`) and
`addiu $v1, $zero, -1` after its first call that nothing reads. `KEEP_LIVE(x);`
just before the init loop gives the first (reload loads the parameter for
the asm's operand into `$t2`, as the original's); `KEEP_LIVE(-1)` gives
the second in `$t1`, and pinned (`register int m asm("$3") = -1;
KEEP_LIVE(m);`) in `$v1`: 17 to 1 aligned, with the walk by an index
(group D28b). Probably not the original's source: where these dead
loads come from is still unknown.

**Keeping a constant pointer live without a load: a `"g"` operand.**
`KEEP_LIVE` takes its operand `"r"`, so for a pointer set to a symbol
(`p = D_800C66EE;`, a pseudo whose value reload can rematerialise)
reload loads the symbol again for the asm: two extra instructions
(chunk_31's `CamCollider::ProbeFloor`, `lui`/`addiu $t6` at the asm). The same
empty volatile asm with `"g"` (`__asm__ volatile("" : : "g"(pz));`)
accepts the symbol itself: no instruction, and the pointer still counts
as used after the loop, so loop.c makes a giv of its own for the first
loop (from the spilled pointer, as the original) instead of
strength-reducing the pointer itself from a hoisted copy (8 to 4
aligned, 53 to 6 off by position, group D58). It is `KEEP_LIVE_G` in
`match.h`. The function matched (group D60) with the second loop reading
both offsets from `const` aliases of the tables (`extern const signed
char D_800C66EC_c[] asm("gCamProbeOffsets");`, unchanging reads that sched2
moves over the stores) and with pointers of its own to them set from the
same aliases before the loop (`qz = (signed char *)D_800C66EE_c;`), all
four pointers under `KEEP_LIVE_G` after it. The asm alias's symbol is
`"*D_800C66EE"`, not `"D_800C66EE"`, so a pointer set from the plain
name is a different constant to CSE; set from the alias, CSE gives the
loop's giv the pointer as its base, a spilled pseudo that reload loads
through `$t6` as the original does, where it was a block-local pseudo
in `$v0`. With `ox` also read through its alias (`lb ox` no longer
conflicts with `found`'s spill store in sched2) the body's order is the
original's (1 to 0 aligned).

**A sum's last steps in a variable set twice.** For a depth index built
as `z + a + b + c - d` then masked, where the original keeps the first
adds in the mfc2'd `z`'s register, the subtraction in a register of its
own and the mask back in the first one: `z += a; z += b; y = z + c; y =
(y - d) & 0x1FF;`. One expression, `z +=` throughout or the subtraction
as its own statement each tie a different pair (chunk_63's
`Anim::DrawKind1`, 120 combinations swept, Group 4ah). Its twin
`Anim::DrawKind1Lit` had the sum in one expression (`ot + ((z + b -
sub.m_10) & 0x1FF)`), every step in the pinned `z`'s `$a3`; `int y = z
+ b; y = (y - sub.m_10) & 0x1FF;` gives the original's `$v1`/`$v0` and
`$v1` (group D62, 31 to 11 aligned). Worth checking in a twin whenever
one of them has a form that the other lacks.

**A stack array's address hoisted: the loop has to be short.** When the
original keeps a local array's address in a saved register through a
loop (`addiu $s5, $sp, 0x10` before it, `addu $v0, $s5, $s4; sb ...,
0($v0)` in it) and GCC folds it into the store (`addu $v0, $sp, $s4; sb
..., 0x10($v0)`), loop.c judged the move "not desirable" (`-dL`): an
invariant used once is only moved when `threshold * savings * lifetime`
reaches the loop's count of real insns, `threshold` being about 28 for
a loop with a call. So the loop's RTL was shorter in the original:
the sound engine's chunk_01's `SndWorldFrame` has two passes over the emitters,
the first calling `SndEmitterFrame` for those with flag 0x10000, the
second for the others; written as two calls in an `if`/`else`, with
`&w->emitters[i]` at each use, the inner loop was 39 insns and the
address stayed in the store. One call under a ternary condition (`if
(!pass ? flags & 0x10000 : !(flags & 0x10000))`) and the emitter taken
once into a local (`SndEmitter *e = &w->emitters[i];`) shortened it,
and the address went into a register (12 off to matching; either change
alone doesn't do it). Count the insns of the loop in the dump (`Loop
from A to B: N real insns`) before reshaping.

**A list walk's call argument in both of its branches' slots: pin it.**
`for (s = first; s; s = s->m_next) f(s, -1);` puts the argument's copy
(`addu $a0, $s0`) first in the body, under the loop's label: the guard's
`beqz` can't take a labelled insn from its fall-through, so it takes the
next block's first insn, and the `bnez` copies the body's first insn and
skips it (one insn more than an original with the copy in both slots and
the label on the `jal`). The copy has to come before each branch, which
only a register variable gives: `register Seq *a asm("$4"); s = first; a
= s; if (s) { do { f(a, -1); s = s->m_next; a = s; } while (s); }`.
chunk_36c's `CModuleMr3::RaceReset` (`Seq::ResetLinks`, group D20e): 1148 built to
1147, every instruction after it back in place.
The same pin removes a copy after a counted loop when the next call
takes the same argument: the original's `bgez` has the loop's copy of
`o` in its slot and the call after the loop a `nop` in its own (it
finds `o` already in `$a0`, the slot executing on the way out too);
`for (i = 2; i >= 0; i--) f(o, i); g(o);` copies `o` into `$a0` again
in `g`'s slot. `register T *a asm("$4"); a = o; for (...) { f(a, i); a
= o; } g(a);` leaves `g` nothing to set. If the copy before the loop
is then hoisted by the scheduler over a store whose pointer the
original keeps in `$a0`, pin that pointer to `$a0` too (it ends the
hard register's life before the copy): `CModuleMr3::RaceReset`'s
`CModuleMr3::ClearPlace` loop (group D20g, 25 to 24 aligned).

**A pointer sum's operand order: add as integers.** For `p + i` C puts
the pointer first whichever way it's written (`i * 44 + p` too), and
the `addu`'s result takes the first operand's register when both die
there. When the original adds into the index's register (`addu $v0,
$v0, $a1`, the base in `$a1`), cast the pointer to an integer and write
the index first: `(u16 *)(e->unkE * sizeof(SndNote) + (int)SndEngine::s_notes + 4)`
(the sound engine's chunk_01's `SndEmitterFrame`, 3 off to matching).
The other way round, an array index of 32-byte records (`row[pt]`, the
`sll` by 5 then the `addu`) puts the shifted index first; where the
original adds into the row's register (`addu $v1, $v1, $v0`, the row in
`$v1`), address the field as bytes with the pointer first:
`((u8 *)row + (pt << 5))[0xE]`. chunk_43's `MotoAi::Lean` reads two
such rows; that form in both gave the original's `addu`s and, with
`CLOBBER_REG` (below) and nothing else, the match: the pins group D20c
needed for the last block's loads were no longer needed (group D20d).

**A variable stepped and masked in place.** `serial++; serial &=
0x3FFFF; w->unk1CC8 = serial;` keeps the serial number in one register
for its handle's shift and the stored value (chunk_01's
`SndWorldNewEmitter`, 18 off to matching); `w->unk1CC8 = (serial + 1) &
0x3FFFF` or `serial = (serial + 1) & 0x3FFFF` give the masked value a
register of its own and the registers around it change.

**Which of a `while`'s tests go to the bottom.** stmt.c's
`expand_end_loop` rolls the loop's head to its bottom up to the last
conditional jump to the loop's end (or to the `&&`'s drop label, its
`alt_end_label`) within 30 insns, and an unconditional jump to the end
(a `break`) counts only when it's the first exit found. `while (X && Y)`
is expanded as "if (!X) goto drop; if (Y) goto body; drop: goto end", so
only `X` is rolled: the bottom tests `X` and jumps back to `Y` at the
top. `while (X && Y && Z)` rolls `X` and `Y`, and then jump.c's copy of
them before the loop and the bottom are the same code, which the last
jump pass cross-jumps (the loop entered with a `j` to its bottom). An
`if (c) break;` or an `else break;` early in a `do`/`while` body is an
exit too, so the body up to it goes to the bottom. A loop written with a
label and `goto`s isn't rolled at all: the original's top (both tests
before the loop) and bottom (both tests, the second jumping back into
the body) of the sound engine's `Dir::Compare` came out as written
(`if ((ca = *a) == 0 || *b == 0) goto done; loop: ... if ((ca = *a) !=
0 && *(const u8 *)b != 0) goto loop;`, 19 to 14 off aligned, the
original's 45 instructions). `-dr` (the RTL as expanded, before jump.c)
shows what was rolled.

- **Stack addresses hoisted out of a loop: the code in place, not an
  inline.** An inline's frame addresses passed to its calls are
  substituted at integration (each built fresh at its call); written in
  the caller, each `&local` argument is a pseudo, and with
  `-fmove-all-movables` loop.c hoists every one of them (spilled when
  registers run out). chunk_43's `MotoAi::Ground`: its turn's matrices in
  place give the original's frame, slots and instruction count (443 to
  337 off by position, group D34), but hoist every address where the
  original hoists only some; which ones it keeps fresh is open.

- **A per-row copy of a stepped value, spilled: a product the inner loop
  hoists and the outer loop reduces.** When the original keeps an outer
  loop's stepped offset in a saved register and also stores it to a stack
  slot at the inner loop's entry, reloading the slot in the inner loop
  (`sw $s7, 0x18($sp)` before the inner loop, `lw $s4, 0x18($sp)` at each
  use), the copy is loop.c's: write the offset as the product, not a
  stepped variable (`py = z->m_14 - h2 + y * h2;`, no `oy += h2`). The
  inner loop is optimized first and hoists the invariant `y * h2` into a
  pseudo of its own set before it; the outer loop then strength-reduces
  that product into a giv (the saved register, stepped by `h2`) and the
  hoisted pseudo becomes a copy of the giv, which global alloc leaves
  without a register. Rows stepped by hand (`oy += h2`), `oy = y * h2` per
  row, or a row-local copy (`int cy = oy;`) are all folded and keep no
  copy. chunk_61b's `SceneLayer::Draw`, its fading grid (group D39, 101 to 86
  aligned with a greedy sweep after it).

### Temporaries and folding

- **A sum fold would reassociate, through an inline.** `h - (x + 8)`
  is folded to `(h - 8) - x` at the tree level, so the original's `x + 8`
  (a loop invariant hoisted before the loop, then subtracted) never
  exists. An inline `a - b` called as `Sub(h, x + 8)` keeps it: inlining
  is done on RTL, after fold. chunk_59's `ScreenList::SetLayout` (172 to
  107 aligned, and the original's frame).
- **A register copied where the source has a constant: the variable was
  already that constant.** CSE keeps `x = 0` as a constant, even when
  another register is known to be 0, unless `x` itself is already known
  to be 0 there: then the insn would be a no-op, and CSE writes it as a
  copy of another register of the class instead (the first one in the
  class's order, not `x`). So an original `addu $a0, $t0, $zero` that
  clears a flag from another flag's register points at a redundant
  clear: the flag cleared at its declaration and again before its loop.
  chunk_59's `ScreenList::Place` (16 to 8 aligned): `int need1 = 0; int need2
  = 0;` at the top, and `if (!all) { need1 = 0; ...search... } else {
  need1 = 1; }`, the second section written the same way. Two things
  must hold. The clear must come before any other constant set on the
  path (`i = 0` set after it, the copy is from `i` and disappears), and
  `need1 = 1` must not be before the test: written as `need1 = 1; if
  (!all) { need1 = 0; ...` (or `if (all) need1 = 1; else { need1 = 0;
  ...`, which jump.c turns into that, as the else arm starts by setting
  `need1`), `need1` is 1 at the clear. With `need1 = 1` in an else after
  the search, reorg still puts it in the test's delay slot (from the
  branch's target), as in the original.
- **A clamp whose copy is in the branch's delay slot.** chunk_06's
  `Particles::Emit` has `slti $v1, $v0, 0x1000; bnez $v1; move $v1, $v0`
  (in the slot), then `li $v1, 0x1000`. The slt result and the clamped
  value share a register, so the copy was the branch target's insn and
  reorg took it into the slot. That needs `if (a >= 0x1000) c = 0x1000;
  else c = a;` to reach reorg as written. jump.c rewrites it, though: it
  makes the copy first, or the constant first if the else arm holds an
  asm. A ternary folds to a `MIN_EXPR`, which tests `<= 0x1000` (`slti
  0x1001`). An `OPAQUE(c)` after `c = 0x1000` in the then arm keeps the
  if/else (`bnez` to the copy). Reorg still fills the slot from above
  first. It takes the copy only when the insn before the `slti` can't
  move, as in the original, where the `slti` overwrites the register
  that insn reads (group D69). Group D79 kept it: with the `abs` before
  it as three variables set once (`int sg = a >> 31; int u = a ^ sg; s
  = u - sg;`, where `s = a ^ sg; s -= sg;` sets `s` twice), sched1 sinks
  the three to just above the test, below the copy of `pos` before them,
  whose last store's base is the register the `slti` overwrites; the
  clamp then came out as the original's (41 to 32 aligned with the copy's
  first value pinned to `$v1` and a `KEEP_LIVE` on the parameter for its
  saved register).
- **A loaded value scaled in place.** When the original's `lb` and
  `sll` share a register and the loads that index it come in another
  order than the build's, read the field alone, scale it in its own
  statement and combine after: `int v = t->a[i].b[j][k].m_06; v *= 8; v
  = (m->m_2A0 * 2 + v) / 3;` (chunk_42's `MotoAi::Turn`, 29 to 8
  aligned; `* 8` in the read's statement, 11; `v * 8` in the sum, 23).
- **A value split into more statements to raise its priority.**
  chunk_52b's `Model::DrawCopies` computes each position's offset from the
  camera, `(pp->vx - cx) >> 5`, for the next copy while the GTE turns
  this one, so `x`, `y` and `z` live across the whole loop. As one
  expression each, global alloc gives the loop's pointers the low
  registers first and the three get `$t8`, `$s1` and `$t7`. As `x =
  pp->vx; y = ...; z = ...; x -= cx; ...; x >>= 5; ...` each has two more
  references in the loop (refs weigh by loop depth), their priority
  passes the pointers' and they take the original's `$t1`, `$t0` and
  `$a3` (101 to 28 off; `tools/regprio.py` shows the priorities).
- **Bit-fields read into locals before they're used.** chunk_18's
  `CrashBody::Move` unpacks three signed 10-bit fields and stores each
  times 4. The original extracts all three (`sll`/`sra` pairs) before it
  scales any. `int x = p.x, y = p.y, z = p.z;` then `u->vx = x * 4;` and
  so on gives that. Each field read at its store (`u->vx = p.x * 4;`) is
  extracted and scaled one by one (172 to 156 aligned, both blocks
  matching).
- **`a - (a - b)` kept: update the inner `a` in place, copy the outer
  first.** Combine folds `size - (size - y)` to `y` however the inner
  `size` is spelled (a temporary, a copy, a pointer read, an inline). The
  original's `addu $v1, $a3, $zero`, `subu $a3, $a3, $a2`, `subu $v1, $v1,
  $a3` is a copy taken before the inner variable is changed: `int t =
  size; int r = t; t -= y; r -= t; size = r;`. Combine can't move the copy
  of `t` into the last subtraction across `t`'s own update, so nothing
  folds (chunk_65's `Vrm::Load`, 27 to 23 off aligned from this alone).
- **A call's result in a statement of its own.** `int t =
  TrackMemSize(e) * 281 / 256;` put the multiplication's last `addu` in
  `$v1`, and `t` kept it; the original's is in `$v0` (the call's result
  register). Written `int t = TrackMemSize(e); t = t * 281 / 256;` it
  is in `$v0`, and the global loaded after `t` is added could no longer
  take `$v0` and be scheduled early (chunk_28's `RaceSlots::Start`, the last
  10 off; `-dS` showed the first scheduling pass already in the
  original's order, the difference being registers only). `tools/sweep.py
  split` splits at the last operator (`t = f(e) * 281; t /= 256`, which
  doesn't do it): try the split right after the call by hand.
- **An index's `- 1` kept out of the address: pass it to an inline.**
  `ot + (a + b - 1)` folds the `-1` into the scaled address (`sll`, then
  `addiu -4`); the original's `addiu -1` before the `sll` is an inline
  taking the base and the index (`OtAt52(u_long *ot, int z) { return ot +
  z; }`): the argument is computed whole before the inline scales it.
  chunk_52's `Display::DrawArea`. A `(int)(a + b - 1U)` does the same, but
  says nothing.
- **`x - (y + c)` kept whole: a narrowing cast.** fold rewrites `ch -
  (punct + 0x1F)` as `ch - 0x1F - punct` before the RTL is made; the
  original adds first (`addiu $v0, $a1, 0x1F; subu $v0, $a3, $v0`). `ch -
  (short)(punct + 0x1F)` keeps the sum (a `(u16)` too; no extension comes
  out, `punct` only ever being set to small constants); `(u32)` or
  `(int)` casts don't, and a temporary or `punct += 0x1F` gives the sum
  `punct`'s register. chunk_72b's `Card::CharToSjis`.
- **Sums of shorts sign-extended: through an int.** `s.x = a.x + b.x`
  with short fields is narrowed by the front end to a 16-bit add (both
  operands promoted shorts, the result truncated), so no extensions come
  out even where the shorts are in registers. When the original
  sign-extends each operand (`sll`/`sra` 16 before every `addu`), the
  sum went through an int: `int x = a.x + b.x; s.x = x;`. A product
  stored to a short and read back for the next sum is then CSE'd from
  its register, extended. chunk_50's `CanimMove::Curve` (33 pairs).
- **A constant minus a ternary is folded into both arms.** `x = 0x800 - (c
  ? a : b);` compiles as `c ? 0x800 - a : 0x800 - b`, the constant loaded
  in each arm; the original's `addiu $a0, $zero, 0x800` before the branch
  and one `subu` after it came from `x = 0x800; x -= c ? a : b;`. A ternary
  in its own statement (`t = c ? a : b;`) instead merges two identical
  arms (`lean * 8` both ways) that the original keeps. chunk_08's
  `RiderState::AnimRide` (`p->m_4C`, 61 to 56 in the op-level count).
- **One variable reused for every temporary is one long pseudo.** GCC 2.x
  gives a variable one pseudo for all its assignments, live from the first
  to the last: a clamp's `x` reused through a long function sat in `$t0`
  where the original has `$a0` and `$v1` at each use. Ten separate
  variables took the original's registers (`RiderState::AnimRide`, 1021 to 853
  instructions differing).
  chunk_12b's `CobjetMotoHumain::GroundDrag` matched the same way: one `Motor *mo` set in
  four branches sat in `$a3` in all of them, where the original has a
  different register in each; a block-local pointer per branch took
  them (27 off to 0). chunk_14's `CobjetMotoHumain::Landing`: a quotient in `f`,
  which the function reuses for a clamp much later, was global and took
  `$t0` ahead of the motor; in a variable of its own it stays local to
  the block, keeps its numerator's register as the original's, and the
  motor gets the original's `$t0` (27 to 4 aligned, with the second
  divisor in its own variable too).
- **Half of a busy variable's uses moved to a dead one.** When every
  register after some point is one along from the original's, look for
  a high-priority variable that takes a register early (`regprio.py`'s
  list, first rows) and split its uses: chunk_07's `Particles::Draw`
  computed the width as `w = MULSHIFT(...); w = scale * (d->m_a[0] + w)
  >> 15;` (14 references, ahead of `d`). With the `MULSHIFT` into the
  far colour's `c`, dead by then, `w` drops to 6, `d` gets the
  original's register and the saved registers come out in the
  original's order (the particles in `$fp`, `cz` spilled): 195 to 172
  aligned. A new variable for it was worse (221): the dead variable's
  earlier uses keep its own priority up.
- **Assignments repeated in each branch give a pointer more uses.** The
  other way round from the above: when the original keeps a pointer in a
  saved register that the build spills (and a busier variable gets the
  register instead), writing its copies into each branch, as
  `if (x < 0) { a0 = &an[5]; an2 = &an[2]; a2 = an2; a1 = an2; } else
  { ...the same with &an[3]... }`, rather than once after the `if`, raises
  its priority. chunk_08's `RiderState::AnimRide` got `$fp` for `an2` that way
  (853 instructions differing to 399; the permuter's two copies under a
  dummy `if` showed it).
- **A pointer read once, its `+ 1` written at each use.** When the
  original loads a global before a loop, adds to it just before the loop
  test (in another block) and keeps the sum in a late stack slot (after
  the loop's hoisted values), the source read the global into a local and
  wrote the sum at each use: `ot = gOt;` then `ADD_PRIM55(ot + 1,
  p)` in the loop and after it. GCC's global CSE computes `ot + 1` once
  where every path needs it, a new pseudo. With `ot = gOt + 1;` the
  sum is computed at the load; with `gOt + 1` at each use, the
  stores through the packet pointer kill the load and it's done in the
  loop (chunk_55's `Font::DrawKerned`).
- **Where the constant offset goes in an address.** `lhu $v0, 0xD8($a0)`
  after `addu $a0, table, index` is the offset folded into the load; GCC
  did that for a scale read into a local first (`int sc = t->m_D8[c].a;`),
  and computed `table + 0xD8` then added the index when the same read was
  a `MULSHIFT` operand (chunk_44's `MotorConfig::ApplySetup`). For an array of words
  the index can also come first: `((u32 *)a)[k + 2]` gives `(k * 4 + 8) +
  a`, `&a->m_08[k]` gives `(a + 8) + k * 4` (chunk_50's `CanimSide::SetPrims`,
  as its sibling `CanimSide::Start`).
- **A constant multiply spelled so GCC expands it the original's way.**
  `(x << 13) + (x << 12)` in the original is `x * 0x3000`, but GCC
  expands `x * 0x3000` as `(x * 3) << 12` and the two written shifts pick
  other registers. `(x << 12) * 3` gives the original's code (chunk_02b's
  `CobjetModel::DrawModel`, 20 off to 0): the `* 3` expanded as a shift and an add
  of the shifted value.
- **A constant loaded twice: the store last.** When the original loads the
  same constant twice, once for a field and once for the result
  (`addiu $v1, 1` for `t->m_08 = 1`, then `addiu $v0, 1` to return 1), the
  field's store is the function's last statement: stored earlier, GCC
  shares one register between them. chunk_45's `ReplayInput::SetControls` (22 off to
  0, with the other stores in the original's order too).
- **A constant shared with a test, across calls: a local set twice.**
  When a value is tested against a constant (`if (k != -1)`) and the same
  constant is stored after some calls, CSE reuses the test's register
  for the store, and that register then lives in a saved register across
  the calls; the original loads the constant again at the store. A local
  set only once to it is CSE'd the same way; a local that another arm
  (or the return) sets too isn't: `v = -1; ... p->m_44 = v;` with `v = j;
  func(o, v, k);` in the `else`. chunk_37's `CModuleMr3::ShowFinish` (54 off to
  0, the permuter's).
- **A shift into a new variable.** When the original's `sra` writes
  another register than its source (`sra $v0, $v1, 8`), the shifted value
  is a variable of its own: chunk_07's `SkidMarks::Cull` matched (17 off)
  with `sx = x >> 8; sy = y >> 8;` (and `int ny = -sy;` for a `negu` into
  a new register), where `x >>= 8` kept each in place.
- **An earlier loop's index for a new value.** chunk_05's `Track::LinkRing`
  keeps the gap search's previous index in `$a2`; a `prev` of its own took
  `$a1` (3 off). Reusing the sort loop's `i`, dead by then (`i = last; for
  (j = 0; j < n; j++) { ... &list[i] ...; i = j; }`), matched: one pseudo
  for both lives changes the order global allocation picks it in. Try each
  dead local of the same type in turn when a short-lived value is one
  argument register off.
- **One variable for two values in turn.** When the original keeps a
  call's result where it was computed and puts the next sum in another
  temporary, the source may reuse one variable for two values one after the
  other (chunk_15's `CobjetMotoHumain::LimitStep`: `l = f() >> 3; if (l + 0x80 < a) { l =
  g(); ...`); with two variables the sum reused the first value's register.
  chunk_67's `Matrix::RotationY` puts a scale into the variable that held the
  maximum it was computed from (`mx = 0x1000000 / ((ax + az + mx * 2) /
  3);`): with a variable of its own, every register after it was one off
  (30 differ; the permuter's find).
- **A field read again in each expression, the result stored once.**
  chunk_67's `VecNormalize` normalises each component with `if (0x3FFFF
  >= ABS67(v->x)) r = (v->x << 12) / len; else r = v->x / l; v->x = r;`:
  through a local copy of the field GCC moved a constant's `ori` into the
  first load's delay (the original loads it before), and with a store in each branch the join's store came out twice.
- **A flag as a conditional expression.** chunk_13's `CobjetMotoHumain::FollowGround`
  matched with `big = l ? (f || l > len + 0x2000) : 0;` where `l && (...)`
  and `if`s gave the length and the flag each other's temporaries.
- **Packed fields read in the original's order.** When the original
  extracts bitfields of one word in an order other than the one it stores
  them in (chunk_62's coordinates: y, z, then x, stored x, y, z), read them
  into locals in that order first (`y = q.m_y; z = q.m_z; x = q.m_x;`),
  then store; written as three `d->vx = q.m_x << 2` statements GCC
  extracts them in store order.
- **Which factor carries the shift.** chunk_65's `CameraLens::Update`
  multiplies `t` by `a` doubled, the shift on `a` (`sll $a1, $a1, 1;
  mult $a2, $a1`): `t * (a << 1)` gave it; GCC moved the `* 2` of `t *
  (a * 2)` onto `t`.

- **A vector operator: read, then operate in place.** chunk_68's
  `v += a` and `d = a - b` load the first operand's three fields, then
  the second's, before any arithmetic. That's `x = a->vx; y = a->vy; z =
  a->vz; x -= b->vx; ...` and then the stores; `d->vx = a->vx - b->vx`
  interleaves the loads, and six locals take other registers. On
  `SVECTOR`s the locals are `int`, not `short` (`SVecAddTo`).
- **Fresh locals for a value read back at the end.** chunk_64's
  `Backdrop::Matrix` reads a vector back after a call and stores it into a
  matrix's translation after setting the identity: three new block locals
  for it matched; reusing the function's `x`, `y`, `z` (dead by then)
  moved every register from the function's first product on (93 off).
- **A difference in two statements, for an argument's register.**
  chunk_49's `Traffic::NearestAhead` keeps its first argument in `$a0` through a
  loop and puts a distance in `$a3` (the last argument's, dead by then):
  `int d = e->m_38; d -= w->m_30->m_208;` gave it; `int d = e->m_38 -
  w->m_30->m_208;` put the distance in `$a0` and copied the argument to
  `$t4`. A sweep splitting each `x = a op b;` of a parked function into
  `x = a; x op= b;` in turn is cheap.
- **`x - 1 - w` folds to `x - (w + 1)`.** GCC adds the two subtrahends
  first (`addiu $v1, $a2, 1; subu $t2, $s3, $v1`). An original that
  subtracts in source order (`addiu $v1, $s3, -1; subu $t2, $v1, $a2`) is
  `x0 = x - 1; x0 -= w;`: chunk_03's `CobjetText::DrawItem` went from 154 to 87 off
  with it. Don't take `x - (1 - w)` for it because it scores better: that
  ends in an `addu` and means something else.
- **Each step its own statement, for a long function's registers.**
  chunk_62's `AnimChannel::IkSolveTwoBones` (a two-bone solver, 361 instructions, eight
  values spilled) keeps every coordinate in one saved register from load
  to store: `dx = c->m_54.vx; dx <<= s; dx -= bx;`, `rx *= h; rx >>= 12;
  rx += px;`, `dx >>= s;` before its store. Each expression written whole
  (`dx = (c->m_54.vx << s) - bx`) added a temporary and moved the
  registers, some of them by a whole run (6 to 320 off per site).
- **A pointer variable stops constant folding.** `base + (a * 0x200 +
  0x820)` assigned to a pointer variable keeps `0x820` added to the
  index; inline, GCC folds it into the load's offset (`0x82C(...)`). Then
  `t += i; return t->field;` (rather than `t[i].field`) adds the index
  into the pointer's register (`SndNote::Rate`).
- **A constant added in place, late: the base variable set again.**
  When the original computes a base early (`addu $s1, $v0, $t5`, live
  across calls) and adds a struct's offset to it in place just before
  the stores (`addiu $s1, $s1, 0x2584`, then `sw ..., 0($s1)`), a
  second pointer set from it (`p = base + 0x2584`) gets folded back by
  CSE into the stores' offsets (`0x2584($s1)`), as the base's value is
  still in its table. Add the constant to the base variable itself and
  copy it after: `pa += 0x2584; p = (Particle *)pa;`. The old value is
  gone, so CSE can't fold, and the copy, set after the call and not
  crossing one, isn't raised above it. chunk_06's `Particles::Emit`
  (group D81, 16 to 10 aligned). A dead reassignment of the base
  (`pa = 0;`) stops the fold as well but loses its base for alias
  analysis: loads of the stack no longer pass the stores.
- **A block-local temporary keeps a subexpression apart.** `Archive::LoadFile`'s
  `{ u32 margin = size - 0x1400; d = dest + ((unpacked - margin) & ~3); }`:
  written inline, GCC reassociates it to `unpacked + 0x1400 - size`; the
  same temporary as a function-wide variable changed the frame.
- **Which quotient first.** For `ratan2((z << 12) / len, (x << 12) / len)`
  GCC divides `z` first; the original divides `x` first. Assigning that
  one to a variable before the call orders them: `x = (x << 12) / len;
  angle = ratan2((z << 12) / len, x) - 0x400;` (`SndListenerPlace`,
  `SndEngine::PlaceFrom`).
- **Keeping a sum apart from a call's result.** `f() - (angle + 0x400)`
  is reassociated to `f() - 0x400 - angle`; the original adds first and
  subtracts after the call, which `-(angle + 0x400) + f()` gives
  (`SndEngine::PlaceFrom`).
- **A sum in both arms, its load hoisted.** chunk_08's `RiderState::AnimRide`
  loads `p->m_50` before the `m_59` test (into the register the rest of
  the function's `m_50` reads use) and adds 0x1000 in each arm (reorg
  moves the identical first insn into the branch's delay slot).
  `x2 = p->m_50 + 0x1000;` before the `if` is one sum, and `x2 = p->m_50;
  p->m_50 = x2 + 0x1000 - in->m_534;` in each arm is reassociated to
  `x2 - (m_534 - 0x1000)`. `x2 = p->m_50; if (in->m_59) p->m_50 = x2 +
  (0x1000 - in->m_534); else ...` matches: GCC hoists the two arms' loads
  into one before the branch, and the parenthesised constant minus the
  field becomes the original's add then subtract.
- **A constant that cancels: in a local.** `n = f() - 16; ... g - 16 - n`
  is folded to `g - (n + 16)`, and CSE, which knows `n` is `r - 16`, makes
  that `g - r`: the call's result `r` then lives on in a saved register.
  The original subtracts 16 and then `n` (`addiu -0x10`, `subu`), which
  the margin in a local gives (`int m = 16;`, `n = f() - m;`,
  `g - m - n`): the tree folder doesn't know `m`'s value, and the RTL
  passes don't reassociate the two subtractions (chunk_28's
  `RaceSlots::Start`, 71 off to 65; an inline returning `g - 16` worked the
  same).
- **An inline that takes the struct.** `w->emitters[i].flags &= ~1` folds
  the field's offset into the emitter's (`0x21C`); the original computes
  the emitter's address (`0x20C`) and reads the field through it, which an
  inline taking the emitter gives (`ClearEmitterFlags`, `SndWorldGiveEmitter`).
- **Read the field into a local first.** A flag word updated by a
  condition, `f = e->flags; if (c) f |= X; else f &= ~X; e->flags = f;`,
  loads once before the test where the inline form loads in each branch
  (`Changed()` in the sound engine's chunk_01; `SndWorldNewEmitter` with
  `old = e->flags`).
- **An inline function and egcs's global CSE.** 2.91.66 runs a global
  CSE with partial redundancy elimination (`-fgcse`): a field read before
  a branch and again after it can be loaded once before the branch and
  reloaded only in the branch that makes a call. `CobjetModel::DrawModel` reads
  `m_3C` that way when the distance is an inline function (`CameraLod`)
  and the caller tests `o->m_3C` before and after; written in place, the
  load wasn't shared. The inline's result went through one more register
  in the original: `d = n >= 2 ? CameraLod(&pos) : 0; lod = d;` (found by
  the permuter).
- **A byte store of -1 before the `int` -1: CSE doesn't share it.** CSE
  finds a constant for a `QImode` store in a wider register that holds
  it, but not the other way round. chunk_38's `BikeControls::Combos` starts
  `best = -1; ... e->m_0D = -1;` (an `s8`), and GCC stored the byte from
  `best`'s register; the original loads its own -1 for the `sb`. With the
  store first, `e->m_0D = -1; best = -1;`, the byte's -1 is a register
  of its own, and the scheduler still puts `best`'s load first (from 57
  aligned instructions off to 15).
- **A field read twice, `lh` and `lhu`, by GCSE.** After a clamp
  (`if (f > 0x1000) f = 0x1000;`), the original loads the field twice
  before the clamp's branch, `lh` for the test and `lhu` for a copy that
  the clamp's side sets to 0x1000 too. That's GCSE making the next
  statement's read available on both paths; a local copy (any type)
  gives one load. Written through the field, with the field on the
  right of the next test, `if (b->m_2BE > b->m_2BC) b->m_2BE =
  b->m_2BC;`, matched; `b->m_2BC < b->m_2BE` gave the same loads but
  read 0x2BE later (chunk_10's `CobjetMotoHumain::MatchEngineSpeed`).
- **`+=` on the field for the register.** `n = o + x; b->f = n;` then a
  test on `n` put the sum in `$v1`; `b->f += x;` and the test on `b->f`
  (CSE gives the stored value) put it in the original's `$v0` (chunk_15's
  `CobjetMotoHumain::PitchStep`).
- **A multiplication written as shifts.** `x * 0x3000` is `(x * 3) << 12`
  to GCC; the original's `(x << 12) + (x << 13)` (and `<< 14`, `<< 15`
  for `0xC000`) is written so (`CobjetModel::DrawModel`, `CobjetModel::DrawPrim`).
- **A `mult` by a constant: the constant in a local.** chunk_33's
  `CModuleMr3::DrawCrouch` multiplies by 0xB33 with `li` and `mult`; `x * 0xB33`
  became shifts and adds, `sc = 0xB33; ... x * sc` a `mult` (the function
  is parked for its registers). chunk_09's `CobjetMotoHumain::Gravity` the same with
  -196, the local declared in the block that uses it (`int k = -196;`).
- **A constant compared with a field: the constant in a local set
  before the field's read.** When the test's field and constant have each
  other's registers (the constant, shorter-lived, is local alloc's first),
  the original loaded the constant first: `int two = 2;` a few statements
  above the test, `if (b->m_58 == two)`. chunk_14's `CobjetMotoHumain::Landing` (3
  off to 0); where it is set matters (see "Keep an address out of a
  branch's delay slot").
- **A constant in the result's own register: set it first, then or
  into it.** When the original loads a constant into the register of the
  variable it ends up in (`lui $t4, 0x6400` then `or $t4, $v0, $t4`,
  where `$t4` is a global `col`), the source set the variable to the
  constant and then changed it in place: `col = 0x64000000; col |= v >>
  8;`. `col = (v >> 8) | 0x64000000;` puts the constant in a temporary
  (local alloc can't tie a temporary to a global pseudo). When the
  original ors into the other operand's register instead (`or $v1, $v1,
  $a0`, the constant in `$a0` loaded first), give both operands locals
  set before the stores: chunk_55's `Font::Draw` (group D9b, 29 to 20
  aligned with the two, each in a `do { } while (0)`).
- **A constant compared in a loop.** chunk_33's `CModuleMr3::CountEntries` loads the
  1 its loop compares with before zeroing the count; `one = 1;` written
  there and compared with (`== one`) matched, a literal 1 was loaded after
  (the permuter).
- **`li` then `slt` for a signed `>` with a constant: the constant in a
  local.** `x > 0x3243` gives `slti x, 0x3244` and the branch inverted;
  the original's `addiu $v0, $zero, 0x3243; slt $v0, $v0, x; beqz` comes
  from `lim = 0x3243; if (x > lim)`, set just before the test (set at the
  top, the `li` is scheduled early into another register). chunk_09's
  `CobjetMotoHumain::YawFromHeading`, which with the shift after its `MULSHIFT` written as its
  own statement (`a = MULSHIFT(...); a <<= 4;`, the permuter's find) then
  matched.
- **`do { } while (0)` around statements.** Twice the permuter's whole
  fix: around `i = 0` before a loop (`CobjetList::FreeSlot`, its order against
  the loads) and around a loop's body (`CobjetList::ResolveTextures`, its registers: the
  statements inside count as one loop deeper). chunk_38 (was chunk_39) has two more:
  around a search loop written with `goto`s (`BikeControls::FindKey`), where it
  keeps the counter live on the found path (GCC then undoes the `i--` it
  took into a delay slot, as the original does), and around a whole
  function's body (`PadHandlers::Start`, its registers). chunk_29's
  `CModuleMr3::CameraChooseMode` has one around its last `if`/`else`. chunk_33's
  `CModuleMr3::InitShadows` has one around a loop body's first three statements (a
  vector copied to the stack, a store, a call taking the copy): without
  it, the copy's address was hoisted out of the loop and kept on the
  stack; an inline function in their place didn't help. chunk_23's
  `Scene::PlaySound` has one around its last test and call (the -1 it
  compares with and a table pointer take the original's `$v1` and
  `$a3`), and chunk_32's `Mr3Script::Update` one around the test inside a
  `goto` search loop (the node in `$a0`). A workaround; say
  so at the use.
- **`o++; o--;` to make a pointer new.** chunk_38's `MotoBase::ResetDrive` (a
  run of stores through `o`, a vector zeroed through its address, then
  constants) matched only with `o++; o--;` after the vector, the
  permuter's find: `o` is then a new value for the stores after it, and
  the scheduler no longer loads the next constant above the vector's
  stores. A copy of `o`, an inline function for the first part and `do
  { } while (0)` didn't do it. A workaround; say so at the use.
- **A result in a new variable for a local register.** chunk_35's
  `Race::DistanceSq` squared its second difference in place (`dy *= dy;`),
  and `dy`, live across the clamp's branch, kept the register
  global-alloc gave it (`$v0`); the original's square is in `$t1`. `t =
  dy * dy;` is a new pseudo that lives within one block, which
  local-alloc gives `$t1`, freeing `$v0` for the next test (4 off to 0).
- **A pointer chosen by `if`/`else`, then one copy: two copies.**
  chunk_17's `CobjetMotoHumain::UpdateObject` copies one of two vectors: the original
  loads the first word through the bike (`lw $v1, 0x330($s0)`) and the
  pointer in each branch, then shares the rest after a `j`. That's two
  inline copies, `if (!b->m_58) VecCopy(d, &b->m_330); else VecCopy(d,
  &b->m_33C);`, whose tails GCC cross-jumps; a `?:` for the source
  pointer computed it first and loaded all three words after.
- **A second pointer against cross-jumping.** Two identical statement
  runs that end at the same label are merged into one; the original's
  separate copies came from a second pointer for the loop
  (`CobjetList::FindIndex`).
- **A clamp cross-jumped into another: the same types.** chunk_10's
  `CobjetMotoHumain::ClutchStep` clamps a `short` field in two branches, and the
  original merges the first clamp into the last. With the first written
  on a `short` local the two differed by a sign extension and stayed
  apart; as an `int v` stored to the field and compared as `(short)v`,
  the code is the same and GCC cross-jumps it (25 to 11 off).
- **The position summed in locals, then stored.** chunk_06's
  `Particles::Step` adds the speed into locals (`x += vx; y += vy; z +=
  vz;`), then stores the three, and changes the speed in its local before
  its store (`vy -= g >> 12; p->m_vel.vy = vy;`); written as
  `p->m_pos.vx += vx` the loads and stores interleaved.
- **The table's address at each call.** chunk_23's `Scene::BindScript`
  inlines a lookup eight times; passed a local `t = &s->m_74`, GCC kept
  one copy of the address where the original keeps two (in `$s1` and
  `$s3`); written `&s->m_74` at each call, it matches.
- **A value tested twice, a field read again.** `Cobjet2dVFonts::Draw` keeps the
  prim in `$a0` and a copy in `$a2` for its second call: `page = prim[1];
  if (o->m_page) page = o->m_page ? o->m_page : prim[1];` and the calls
  taking `o->m_prim` again, not `prim` (found by the permuter; each half
  alone doesn't). The same brought `CobjetModel::DrawPrim` from 94 to 42.
- **A test repeated after its own branch: a ternary, then an `||`.**
  When the original tests a flag (`beqz` with one value in its slot) and
  right after tests it again (`bnez` with the other value), the value was
  picked by a ternary and the flag tested again in the condition that
  follows: chunk_35's `CModuleMr3::BikeEffects`, `id = m->m_58 ? 5 : 6; if (m->m_58
  || kind == 1) call(id);` (an `if`/`else if`/`goto` chain tests it once;
  99 to 88 aligned).
- **A stack address rebuilt at each call: pass it through an inline.**
  When the original builds `addiu $a2, $sp, 0x38` for one call and
  `addiu $a0, $sp, 0x38` again for the next where ours keeps `&d` in a
  saved register (local alloc's pseudo, which takes a register the others
  then miss), the two calls were one inline taking the address
  (`Xform35(mat, &h, &d)` for `VecRotate(m, in, out);
  VecAdd(out, m->t);`): the inlined parameter is the address
  itself, built at each use. A `Vec35 *pd = &d;` local gets a register or
  a stack slot instead. chunk_35's `CModuleMr3::BikeEffects` (33 to 17 aligned with
  the next fix in the same block).
  When the original keeps a value set between those two calls (`&m.t`
  built just before the second one), make it two one-call inlines with
  the value set between them: `RotateVec(&m, &w, &v); mt = &m.t; AddVec(&v,
  mt);`. In one two-call inline, sched1 moves the set above the first
  call. chunk_41's `MotoBase::PlaceColl` (matched with this, a pointer for
  `&out` set early and used once so its register is born there, and the
  next item).
  The same inline also puts the arguments first: when the original builds
  the call's stack addresses (`addiu $a1, $sp, 0x60; addiu $a2, $sp,
  0x50`) before the input vector's stores (the last in the delay slot),
  where ours stores first, the two calls written in place were the
  inline (chunk_43's `MotoAi::Lean`, `Xf43(&r, &s, &o)` for two calls
  each in a `do`: 34 to 31 aligned).
  When the original's last argument of the first call is a global's copy
  (`addu $a0, $s0, $zero` in the delay slot) and ours sets it first, pass
  the global as the inline's parameter: chunk_52's `Camera::SetGteMatrix`
  matched with the three calls as `CompView(gViewMatrix, m, &t); s = &t;`
  (5 off to 0), where a local read of the camera before them, in a
  `do { } while (0)` or not, scheduled `$a0` ahead of the other arguments.
- **A matrix filled by columns.** When the original stores a 3x3 matrix
  in an order like `m[1][0]`, `m[0][1]`, `m[2][0]`, `m[0][0]`, ...,
  which no row order gives, try the source by columns (`m[0][0]`,
  `m[1][0]`, `m[2][0]`, `m[0][1]`, ...): the scheduler interleaves the
  constant stores with the computed ones, starting from the source order.
  chunk_41's `Yaw41` (7 aligned to 0).
- **An inline is inlined only after its definition.** Used before it's
  defined, GCC calls it (`VecZero`, `Track::Update`): define inlines at
  the top of the file.
- **Chained assignments store the innermost first.** `a = b = -1` stores
  `b`, then `a` (`FrustumInit`).
- **Through an inline function.** A value returned by an inline function
  can survive where the same constant written inline is folded: in
  `SoundSlot::FreeAll`, `ClearFlags(&f, 1)` keeps `~1` in a register as the
  original does, where `f &= ~1` becomes `andi 0xFFFE` (found by the
  permuter; that function still doesn't match otherwise). An address
  through an identity inline (`static inline T *Id(T *p) { return p; }`)
  stays in a register for the stores through it, where `&o->a[i].f`
  written out folds the field's offset into each store (`sh $v1,
  0x14($a0)`, then `addiu $a0, $a0, 0x14` for the rest). chunk_62's
  `Anim::SetPose` matched with two (the permuter found the first). Its
  struct copy also needed the source read through a pointer, all three
  fields into locals before the stores: the original then reads the first
  field from the stack and the other two from the registers just stored.

- **A load whose value is never used: a volatile read.** GCC deletes a
  load into a register nothing reads; the original keeping one
  (`lw $v0, 0x1E08($v1)` and nothing reading `$v0`) had it through a
  volatile lvalue, `*(volatile int *)&o->m_378->m_1E08;`. Where the
  scheduler puts it is then decided as for any statement (a
  `do { } while (0)` kept the next call's argument loads after it).
  chunk_38's `CModuleMr3::RaceEntryControls` was 4 instructions short without it.
- **Parameters copied into locals: the order decides the saved
  registers.** `Bike38 *b = b_p; Own38 *o = o_p;` puts `b` in `$s0` and
  `o` in `$s1`; the other order swaps them (chunk_38's `CModuleMr3::RaceEntryControls`,
  9 off to matching).
- **A parameter copied late stays in its argument register.** When the
  original copies a parameter into a saved register only past a test
  (`beqz $s3, ...; lbu ...; addu $s1, $a1, $zero`), the source copies it
  there: `if (!f) return; h = f->m_00; s = str; if (s) ...`. The
  parameter's own pseudo, with no call before the copy, is given `$a1`
  and its entry move is deleted. chunk_55's `Font::Draw` (157 to 147
  aligned).
- **Two block-local pointers' registers swapped: count their uses.** Local
  alloc orders a block's pseudos by uses over life (`regprio.py --local`
  lists both), and sched1, which runs before it, decides the lives: an
  argument's pointer set just before its move, the first argument's set
  first. With equal uses the shorter life wins. When the source is
  otherwise right, one more use of the other pseudo flips them; for a
  pointer only read by an asm, splitting the asm in two (the same
  instructions, the operand in each) is that use. chunk_52b's
  `Model::DrawCopies`'s light matrix (a workaround, commented: 10 off to
  matching).
- **How a subtraction is associated.** `x - 10 - y` folds to
  `x - (y + 10)`; `x - (10 + y)` gives the original's `addiu -10`, `subu`
  (`HudFeed::SlotShown`).
- **A parameter reused.** `n = 32 - n; return (int)(v << n) >> n;` puts
  the shift in the parameter's register, as chunk_65's bit stream does
  (`BitStream::Read`).
- **An offset folded into the load.** `(&a[i])[1]` loads at `a + 4*i + 4`
  with the 4 in the offset; `a[i + 1]` computes `i + 1` first
  (`ReplayInput::Play`).

- **A large constant subtracted through a local.** `d -= 0x6487E` is
  folded to `d + -0x6487E` (`lui 0xFFF9; ori 0xB782; addu`); the
  original's `lui 6; ori 0x487E; subu` came from `int k = 0x6487E; d -=
  k;` in that branch (`d += 0x6487E` in the other branch stays a
  literal, and reorg shares the `lui` in the branch's delay slot). The
  constant in one local for both branches was hoisted above the test.
  chunk_09's `CobjetMotoHumain::UpdateAngles`.
- **Divided in place.** `x0 /= 4096;` keeps the quotient in the
  variable's register (`sra $a2, $v0, 12` with `$a2` the dividend's);
  `c0 = x0 / 4096` gave a new register and a copy. chunk_06's
  `Frustum::ScanSpan`.
- **`-a + b` for the loads' order.** `b->m_3A0 - b->m_39C` as an
  argument loads `m_3A0` first; the original loads `m_39C` first, which
  `-b->m_39C + b->m_3A0` gives (same `subu`). chunk_09's
  `CobjetMotoHumain::UpdateAngles`.
- **`short` locals for `lh` and `lhu` + `sll 16`/`sra`.** When a run of
  halfword fields is scaled in place and the original loads some with
  `lh` and others with `lhu` followed by a sign extension (`sll 16; sra
  14` for a times 4), read each into a `short` local and store it back
  computed (`short x = p->m[0][1]; p->m[0][1] = x << 2;`). The local is
  an HImode register: where combine can fold the extension into the
  load it is `lh`, elsewhere it stays `lhu` and the extension joins the
  shift. `p->m[0][1] <<= 2;` gives `lhu`/`sll`/`sh` throughout. chunk_17's
  `Cockpit::Draw`, the nine elements of a matrix (226 to 195 by
  position).
- **A constant kept with its base: sum it in a local.** `x = g->m_04 + 2
  + i * g->m_08;` is reassociated by fold into `(m_04 + i * m_08) + 2`,
  the `addiu` on the product. The original adds the constant to `m_04`
  first (`lw; addiu; mflo; addu`): `{ int b = g->m_04 + 2; x = i *
  g->m_08 + b; }` keeps it there. chunk_27's `CModuleMr3::Attach` (with the
  five stores in the original's order, 81 to 67 aligned).
- **A chained assignment unchained, the constant written twice.** `o->m_EC
  = o->m_E8 = 10000;` gives the 10000 one pseudo live across both stores,
  and it takes the register the first vector's address needed.
  `o->m_E8 = 10000; o->m_108 = 0; o->m_EC = 10000;` (the second store
  after the zero) has the original's registers and order: chunk_38's
  `MotoBase::Reset` matched from 4 aligned. The 24 orders of the chained
  form and the constant in a local had all stayed at 4; a 90-minute
  `-j4` permuter run found the split (with a junk `unsigned long` temp
  holding the chain's value). Try it on any near miss with a chain of
  stores of one constant.

**An index added before a struct's base: an integer sum, then the same
variable.** chunk_35's `CModuleMr3::LapRestart` clears a row of 8-byte pairs at
the race's 0x1E8, computing `sll $v0, j, 3`, `addu $v0, $v0, $race`,
`addiu $v0, $v0, 0x1E8` and storing at 0 and 4. `&race->m_1A8[n][j]`
and `row[j]` add the base first. One integer sum `(j * 8 + (int)race +
0x1E8)` gives the order, but CSE folds the base into the stores
(`sw 0x1E8($v0)`). What matched: `q = (RaceSplit *)(j * 8 + (int)race);
q = ((Race *)q)->m_1A8[n];`. With the index first, local alloc ties the
sum to the index's register (it ties to the first operand that dies).
Reassigning the same variable makes CSE's `(plus t 0x1E8)` invalid, so
the `addiu` stays.

**A register-to-register copy of a shifted value.** When the original
computes a value in place (`addiu $a1, $zero, 0x1000`, `sllv $a1, $a1,
$v0`) and later copies it into the variable the rest reads (`addu $t2,
$a1, $zero`), the source shifted into a variable that is dead after the
copy, and the copy is a statement of its own just before the first use.
chunk_62's `Anim::DrawKind0` reuses the shift count: `sh = 0x1000 << sh;`
with `scale = sh;` just before `w = (scale >> 8) * ...` (163 to 148
aligned, and the top block's other registers with it). A block-local copy
(`{ int s0 = 0x1000; s0 <<= sh; scale = s0; }`) is folded by combine and
loses an instruction; copying from other variables read 154-172 (Group
D71d).

**A sum the original keeps in the addend's register.** chunk_62's
`Anim::DrawKind0` last loop adds the depth bias and subtracts the sub-table's
base in `$v0`, b's register (`addu $v0, $a1, $v0`; `subu $v0, $v0, $a0`),
while z's `mfc2` is `$a1`: `b = z + b - sub.m_10;` with `b` tested gives
that (148 to 138 aligned); `z += b; z -= ...` keeps the sum in z (Group
D71d).

### Pointers and locals

- **A global's address in a saved register for some uses and built again
  for others: a pointer variable for the first.** chunk_24's
  `CModuleGameMenu::FillResultPages` (group D48, 113 to 108 aligned): the
  original passes `$s2` (`&gTextWork`, there for a later call's stack
  argument) to `IntToStr` and clears the buffer through it, but builds
  the address again (`lui $a3`) for the next call's register argument.
  Written `&gTextWork` everywhere, a constant loaded straight into an
  argument register or folded into a store's address is never looked up
  in `$s2`. `char *buf = &gTextWork;` for the two that use `$s2` puts the
  address in a pseudo, which then shares the register. Read the asm for
  which uses come from the register and which are built in place.

- **A field pointer that keeps a register for its later reads, folded
  for its first: set it in the block before.** chunk_43's
  `MotoAi::Ground` (group D88) reads a position's `vx` at `0x64($s1)` but
  its `vz` at `0x8($s2)`, with `$s2 = &m->m_64` in the `bnez`'s slot.
  CSE folds the first read through a pointer (a bare register address)
  into the base and offset; the second, `pos + 8`, is then the pointer's
  only use, and combine folds it too when the pointer's set is in the
  same block. Set before the `if (!p)` (in the block that ends with the
  branch), the pointer survives: combine works within a block. The
  `bnez` then keeps the set in its slot and stays a `bnez` round a `j`
  (the `d = 0` arm first), where the folded form's empty slot let reorg
  invert it into a `beqz`. A `register ... asm` pin alone changes
  nothing (CSE still folds the hard register's reads); `OPAQUE` keeps it
  but costs the reads' scheduling.
- **A pointer copied right after its load: read the member at every
  use, no local.** When the original loads a member pointer (`lw $a2,
  0x5A0($s0)`), copies it at once (`addu $a1, $a2`) and reads one field
  through the copy after a branch's join, the source most likely read
  `b->m_motor->...` each time. CSE folds the reads before the join into
  the first load. The read after the join is one CSE doesn't reach, and
  GCSE finds it fully redundant: it copies the first load into a register
  of its own and reads through that. Reads after stores on one path
  (a draw block) are partially redundant instead, and PRE reloads them
  at the end of that path, in the order the expressions appear. A local
  (`mo = b->m_motor;`, reloaded in the draw block) gives none of this:
  CSE reads through `mo`, and a copy written in the source is folded
  back. chunk_15's `CobjetMotoHumain::PoseParts` (15 aligned to a match, with the
  clamp and block-local forms in docs/matching/issue-16-langimg-chunk15.md).
  Chunk_16's `CobjetMotoHumain::Drift` is the same case: with every arm's motor
  read that way the copies and their roles are the original's (22 to 18
  aligned, then 3 with the ratio copied back into its variable); and
  `CobjetMotoHumain::Turn` 241 to 205 with all six `m = b->m_motor;` dropped (group D8,
  docs/matching/issue-17-langimg-chunk16.md). A local dropped in one arm
  only can be worse: two arms that end the same way are cross-jumped
  until both read through the member (CobjetMotoHumain::Drift's arm 2 alone, 23).
  Group X1 swept it (each pointer local set once from a member access,
  written out at every use) over the parked functions: chunk_13's
  `CobjetMotoHumain::GroundContacts` 67 to 56 aligned (`b->m_nextState`), chunk_35's
  `CModuleMr3::EntryGateTime` 28 to 25 (`o->m_race`), chunk_63's `Anim::DrawKind1Lit` 87
  to 86 (`a->m_model`), chunk_32's `CModuleMr3::Draw` 12 to 11 (`o->m_C4`); 59
  others no closer.
- **A global's address in a pointer local of its own, then the index
  added.** When the original's `lui`/`addiu` of a table comes earlier than
  ours (before stores that come before it in the source), take the
  address in its own statement: `imgs = &CModuleMr3::s_slipstreamImage0; p = imgs + n;`
  instead of `p = &CModuleMr3::s_slipstreamImage0 + n;`. The address is then a pseudo of its
  own, which sched1 can place among the earlier stores. chunk_33's
  `CModuleMr3::DrawSlipstream` (6 aligned to matching; found by the permuter).
  `p = &CModuleMr3::s_slipstreamImage0; p += n;` does not do it (8 aligned).
- **Each loop on a pointer of its own, the shared one set after it.** A
  stack slot that takes a register's value at a loop's exit (`sw $t6,
  0x48($sp)` after the loop, the loop stepping `$t6`) is a variable
  assigned the loop's pointer there, not the pointer itself: a spilled
  pseudo has no register anywhere. chunk_52b's `Model::DrawCopies` fills the
  scratchpad in two loops and keeps the end in that slot; written with
  one `d` through both loops, `d` took a saved register for the whole
  function (226 off). With `e` for the first loop, `d = e;`, `f = d` for
  the second and `d = f;` after it, the loops and the slot are the
  original's (103 aligned to start the rest from).
- **A pointer's copy in a loop: take the address in the loop's body.**
  When the original reads a struct through a copy of a pointer it holds
  in a saved register (`addu $a1, $s7, $zero` before the loop, then
  `lw 0x8($a1)` in it), declare the pointer inside the loop from the
  expression it came from: `for (...) { Grid27 *h = &p->m_30; ... h->m_04
  ...}`. loop.c hoists the invariant `p + 0x30` into a new register and
  CSE's pass after the loop makes it a copy of the outer `g` computed from
  the same expression. `Grid27 *h = g;` is propagated away, and
  `p->m_30.m_04` folds into one offset. With the loop's references off
  `g`, `g` also drops in the allocation order. chunk_27's
  `CModuleMr3::Attach` (56 to 19 aligned).
- **A loop counter of its own, to move a pseudo out of a saved
  register.** chunk_27's `CModuleMr3::Attach` keeps `&o->m_BC` in `$fp` across
  two loops and spills three locals to make room; with one `i` for both
  loops our `bc` got a lower register and the locals stayed in saved
  ones. Counting the second loop with a new variable (`n`) left the first
  loop's `i` live across the later loops' calls (as the original's `$s0`
  is), which changed the global allocation enough to give `bc` `$fp` and
  the original's frame and spills (116 to 81 aligned).
- **A field read through its pointer chain again, so it is loaded
  again.** When GCC reuses an earlier load of `m->f` (a hoisted `lhu`,
  sign-extended at each use) where the original reads it again, read it
  as `b->m_motor->f` at that use: the extra pointer load isn't merged
  with `m`'s across the stores in between, and the field is loaded again
  with `lh`. chunk_16's `CobjetMotoHumain::Turn`, the clamp's bound (252 to 244
  aligned).
- **Field addresses spilled to the stack: C++ references.** When the
  original computes a dozen addresses of one struct's fields at the top
  of a block (`addiu $t0, $s0, 0x34; sw $t0, 0x14($sp)` ...), tests the
  fields through the struct's register and stores to them at the end
  through the spilled addresses, the source declared references:
  `int &k34 = k->m_34;` and so on, in the stores' order. GCC keeps each
  reference as a pointer, folds the reads into the struct's offsets and
  needs the pointers again after the calls (chunk_24's `CModuleGameMenu::Frame`,
  the menu's keys cleared after a frame: thirteen addresses in the
  original's order and stack slots).
- **The base added to the index's register: an int sum.** When the
  original scales an index into a struct array in one register and adds
  the table's base to it (`sll $a2, $v0, 2; addu $a2, $a2, $v0; sll $a2,
  $a2, 2; addu $a2, $a2, $v1`), where `&t->m_28[i]` adds the scaled index
  to the base's register (`addu $t1, $t1, $v0`), write the sum as ints
  with the index first: `(Sec49 *)(i * 20 + (int)t->m_28)`. The other
  order and the `char *` sum give GCC's usual form. chunk_49's
  `Traffic::MakeWay`, 41 off to 3: the one register moved five others.
- **A narrow parameter's argument from an `int` local.** When the
  original passes a step of -1 or 1 to a callee taking an `s8` with a
  `sll`/`sra` by 24 at the call (the constants built as `lui $v1, 0xFF00`
  in the branches), the local is an `int`; an `s8` local is known to be
  extended and goes as it is (chunk_48's `TrackSections::WalkToNext`, 33 to 24
  aligned, with the original's length).
- **Bytes read through their word's address.** When the original reads a
  colour's first byte through `(k * 4 + 8) + a` and the next two through
  `a + k * 4` with offsets 9 and 0xA (two pointers stepped per polygon),
  the source reads `((u8 *)&a->m_08[k])[j]`: the `+ 1` and `+ 2` fold
  into the field's offset and the `[0]` keeps the word's address.
  `a->m_08c[k][j]` on a byte array gives one pointer (chunk_50's
  `CanimSide::BlendPrims`, 170 to 58 aligned).
- **A tested value stored as read.** `if (a->m_18 == 0x40) p->m_12 =
  a->m_18;` stores a constant 0x40 (CSE knows the value on that path);
  when the original stores the loaded register (`lb $v1; bne $v1, $t8;
  sh $v1`), read it into a local first: `int c = a->m_18; if (c == 0x40)
  p->m_12 = c;` (chunk_50's `CanimSide::BlendPrims`).
- **The first word through the base, the others through a pointer: an
  inline's parameter.** When the original keeps `&o->m_C4` in a saved
  register but reads its first word as `0xC8($s3)` (the object) and the
  next as `4($s4)`, the address was an inline's parameter set from `o +
  0xC8` in the same block: CSE folds the offset-0 access into the
  object's and leaves the others on the parameter, and the loop hoists
  the parameter into the saved register. Pass the address itself to the
  inline (`KeepLastFrame(o, &o->m_AC.m_04, &o->m_C4.m_04)`), not a pointer local
  set before the loop, whose accesses all go through the pointer
  (chunk_46's `ReplayPath::Play`, 123 aligned to matching with the rest of
  its write-up).
- **Every word folded: one offset-0 pointer per access.** The other way
  round: when the original keeps a frame address in a saved register for
  its calls but stores its fields `sp`-relative (`sw $zero, 0xC4($sp)`..
  with `&m` in `$s2`), and the inline reaches them through a pointer CSE
  knows (`m->t[1] = 0` stays `0x18($s1)`), store through a pointer set to
  each field's address in turn: `long *t = m->t; *t = 0; t = &m->t[1]; *t
  = 0; ...`. Each store is then an offset-0 access and folds; the address
  also loses those references, which can change its register (chunk_18's
  `CrashBody::Move`, group D78: `&m` from `$s1` to the original's `$s2`).
  Three separate pointers instead were much worse there.
- **A spill's store shows where the variable is set.** GCC stores a
  spilled pseudo to its stack slot right after the instruction that sets
  it. chunk_09's `Motor::SetUpshifts` spills the gears' pointer after the
  loop's first test, so the original sets it there: `x = 0; if (x >=
  top) return; p = m->m_upshift; for (; x < top; ...)` (with `p` set
  before the `for`, its store was before the `blez`, 3 off).

- **An array read through a cast pointer.** chunk_33's `CModuleMr3::DrawView`
  reads a player's flags as `((u32 *)o->m_488)[i]`, which adds `i * 4`
  to the object as the original does (`addu $v0, $v0, $s1`); as
  `o->m_488[i]` (`int` or `u32` field alike) the `addu`'s operands came
  out swapped. The same with pointer arithmetic: chunk_36's
  `CModuleMr3::WrongWay` reads a slot's vtable as `(o->m_C74 + k)->m_0C[5]`
  (offset plus object); `o->m_C74[k].m_0C[5]` added them the other way.
  When no pointer form puts the offset first, an integer sum does:
  chunk_60's `IdTable::Ref` takes a reference's address as
  `(Ref60 *)(i * 4 + (int)o->m_08)` (`addu $a2, $a3, $v0`); `i + o->m_08`,
  `&o->m_08[i]`, `&i[o->m_08]` and a `u8 *` sum all gave the array first.
- **The address summed again for the return.** The same function returns
  `&o->m_items[k]` after linking the new item, not the item's pointer it
  stored through: the original reloads `m_items` after the list's stores
  and adds the offset again (`lw $v0, 0xC($t0)`, `addu $v0, $v0, $a3` in
  the `jr`'s slot). Returning the local `t` gave a copy of it (28 of 76
  instructions off from that alone).

- **A global read once for two tests.** chunk_32's `CModuleMr3::DrawViewText`
  compares `gSettingsSplitMode` with 1, then the player with the same value
  after a call: `(m = gSettingsSplitMode) == 1` and `i == m`, `m` a local of its
  own (reusing another local changed the registers throughout).
- **Elements through the array, not a local pointer.** The same
  function's loop over three cameras reads each as `o->m_3B8[k].f`
  (`addu $a1, $s0, $v0`, offset first); a local `Cam32 *c =
  &o->m_3B8[k];` swapped the `addu`'s operands.

- **A pointer to a field's array walks the loop.** `int *sel =
  m->m_A9C->m_08.m_18;` before a loop and `sel[i]` inside it gives the
  original's pointer to `+0x20`, kept in a register and stepped by 4;
  the struct pointer kept instead (`src->m_08.m_18[i]`) was spilled and
  indexed each time (chunk_68's `MenuConfigurationShow`).
- **Through the struct, not a pointer to its array.** `MenuConfigurationPadType`
  computes `d + 0x114` in both branches and indexes it; a local `int *p =
  d->m_114` gave the same address with the operands of one `addu`
  swapped, and writing `d->m_114[i]` everywhere matched (found by the
  permuter).
  chunk_20's `ScenePage::FindEvent` too: a local `e = &s->m_40[i]` swapped the
  operands of the element's `addu`; `s->m_40[i].m_04[0]` and the others
  written out matched.
- **Take a pointer before the null check.** `Archive::Open`'s
  `e = arc->entries;` before `if (arc)`: GCC computes it in the delay
  slot of the check, as the original does.
- **A global stored through a pointer, for its `%hi` before the call.**
  The card reads store `open`'s result to a global whose `%hi` the original
  builds before the call (in the delay slot of the call before) and keeps
  in a saved register for the later reads: `int *fd = Card::s_readFd; ... if
  ((*fd = open(path, 0xC001)) >= 0)` gives it; `if ((Card::s_readFd[0] =
  open(...)) >= 0)` built it after the call (chunk_72's `Card::FileRead`,
  `Card::FileWrite`, chunk_73's `Card::FileReadAll`; 3 off to 0).
- **A string's address before a call.** chunk_70's `MenuStartDraw` keeps
  a string's address in `$s0` across the call that makes the first
  argument of the next call: `char *s = D_800C94DC; int h = f(...);` then
  `g(h, s, ...)`. Nested (`g(f(...), D_800C94DC, ...)`), GCC computes the
  address after the call.
- **A local cleared, filled, and copied.** chunk_70's `MenuDataStaticInit`
  fills a table of 15 name and value pairs, each through one local:
  `memset(&e, 0, sizeof(e)); e.m_00 = name; e.m_04 = v; table[i] = e;`
  (the copy through the stack). A constructor taking the two values
  loaded them before the `memset`.
- **Pointers into a table, read again on return.** chunk_74's `stricmp`
  folds both characters through a table and, when they differ, loads both
  again for the result: `x = &T[c]; y = &T[*b++]; if (*x != *y) return *x
  - *y;`. Its `strnicmp` matched only with the character a `short` (the
  permuter).
- **A global read through a pointer, for its load's place.** chunk_32's
  `CModuleMr3::DrawTimeLeft` passes a font (`gRaceFont3`, a plain `int`) and a
  pointer global's field to a call; the original loads the pointer
  global first, GCC loaded the font first. `int *font = &gRaceFont3;
  f(*font, ...)` put it second (the permuter's find).
- **The index shifted before it's added: a byte offset in a local.**
  chunk_29's `CModuleMr3::CameraBody` shifts `i` and adds it to `g + 0x474`: `int k
  = i << 2; u8 *b0 = (u8 *)g->m_474; p = (T **)(b0 + k);`. Written
  `g->m_474 + i`, GCC added 0x474 to the shifted index; with the shift
  inline (`b0 + (i << 2)`) the add came before the shift.
- **A table's address after its index.** chunk_46's tables are read with
  the index's shift before the address's `lui`. That's GCC with the
  address as one `la` (`-mno-split-addresses` code), which this chunk
  isn't; here it came from declaring the table a scalar (`extern short
  Sfx::s_volumes;`) and indexing by bytes (`*(short *)((u8 *)&Sfx::s_volumes +
  (i << 1))`). The same scalar declarations put two vtables' and an
  array's addresses in the registers the original loads them into
  (`Sfx::StopRace`, `SfxStaticInit`). chunk_37's tables too:
  `(&gGameEntryOrder)[n++]` (`CModuleMr3::StoreEntryOrder`), and, in a product, only by
  bytes after the other factor: `o->m_3C4.pad * *(int *)((u8
  *)&gRacePicAspects + (i << 2))` (`CModuleMr3::ShowPlace`).
- **Why the scalar declaration works: the object's size.** With split
  addresses, GCC splits the address of a global bigger than 8 bytes
  (`lui` into a temporary, `addiu` into the target, each free to move).
  For a global of 8 bytes or less, a small-data candidate under `-G8`,
  it emits the `la` macro: both halves in the target register, together,
  and never in a delay slot (a `jal` then a `nop`, with the pair just
  before it, is the sign). A big object loaded that way is declared as
  an `int` and cast where used (chunk_28's static objects and save
  blocks).
  An 8-byte `SVECTOR` table's entry works the same way: chunk_02c's
  `CobjetAngles::Cache` writes `(&gCobjetAnglesSmall)[i] = *v` through `extern SVECTOR
  gCobjetAnglesSmall asm("gCobjetAngles");`, which puts the index's `lw` before the
  `la` as the original; through the array, the split `lui` went first (2
  off). It went the other way too: chunk_02c was cut out of the unsplit
  Cobjet file for this, and the file joined again when its three functions
  that only matched unsplit (`CobjetAngles::Clear`, `CobjetAngles::Cached`,
  `CobjetModel::DrawTree`, an entry of the cache's tables and of the matrix stack
  each) were written through such declarations (cobjet.h's
  `gCobjetAngleObjectsSmall`, `gCobjetAnglesSmall`, `gCobjetMatrixStackSmall`):
  split, the whole file matches as one object.
  chunk_02's `FaceSetTexturePage` too (`extern int gFaceTextures;`, read
  `*(int *)((u8 *)&gFaceTextures + (v << 2))`); there the next table's
  address, wanted first, is taken into a local before that read
  (`u8 **tab = Vrm::s_table;`, then `tab[i]`).
- **Tables named for their last entry.** chunk_31 walks the five bikes
  from the last, and the tables beside them too, so splat named those
  tables for the fifth entry (three fields of one 8-byte table:
  `gGameLastSeat`, `D_800D5E69`, `D_800D5E6C`). Declared scalars and indexed
  from there, `(&D_800D5E69)[i - 4]`, they give the original's pointers,
  starting at the symbol and stepped down (`Race::SetupSeatBikes`).
- **Addresses of locals in pointer variables.** chunk_31's
  `CamCollider::Slide` passes four local vectors' addresses to calls. The
  original keeps them in saved registers, set before the calls that need
  them; `Vec31 *pn = &n;` (and `pa`, `pb` set together before the dot
  product's call) matched. The permuter found it.
- **A table read through an inline.** `TrackPathPoint::Edges` reads the sine and
  cosine of one angle and computes the entry's address twice (`t + i`, `i
  + t`); the permuter found an inline (`TableCos(a)`, `TableSin(a)`) gives that.
  Read straight into two locals, `int s = T[i].m_02; int c = T[i].m_00;`,
  matched `TrackPathPoint::Ahead`, where both use one address.
- **Block-local structs share a stack slot.** `ReplayPath::ReadFrame` zeroes a
  vector and an `SVECTOR` in the same 8 bytes of stack: two blocks, each
  with its own local.
- **An object's member each time, not a local.** The same function passes
  `o->m_08` (the bit stream) to every call; a local copy put one call's
  argument in another register (found by the permuter).
- **A pointer to a local.** `CdlFILE *fp = &file;` passed to
  `CdSearchFile` keeps `&file` in a saved register (`Archive::Open`). The
  same for an address the original computes once, early, and keeps:
  `facing = &l->unk14;` before the call that comes between
  (`SndEmitterFacingVolume`), `pv = &v;` before the first call (`SndEmitterPlace`,
  found by the permuter), `p = &d` for a vector filled and then passed
  (`SndEngine::PlaceFrom`).
- **Initialise after the call.** Locals the original sets to 0 only
  after a call (in caller-saved registers) are assigned there, not in
  their declaration, which would keep them in saved registers across it
  (`Voice::Status`). And the other way round: a result counter the
  original zeroes before a call is declared before it, `int n = 0;
  SoundSlot *slot = f(handle);` (`SndEngine::Play3D`), and a result set to 0
  at its declaration stays in a saved register across a call where `r = 0`
  after it doesn't (`SndWorldLoadBank`).
- **Declaration order sets stack slots.** GCC 2.91.66 gives locals stack
  slots in their declaration order, so two locals swapped in the frame are
  declared the other way round: `Cobjet::GetAngles`'s `b`, then `a`.
  The same for spilled registers: chunk_62's `AnimChannel::IkSolveTwoBones` spills
  eight locals through `$t2`, at 0x10 to 0x2C in the order they're
  declared (the base's three coordinates, the child, the offset's three,
  then the height); with the height declared before the offset it took
  0x20 and moved the others up.
  chunk_10's `CobjetMotoHumain::HitWall` spills a flag and a pointer set before any
  of its calls (0xB4, 0xB8): declared flag first, as the original's slots.
- **Except a small local whose address is taken: it comes last.** A
  struct that fits a register (4 bytes, or 8 aligned to 8) and whose
  address is taken is first a pseudo (`ADDRESSOF`); its stack slot is only
  given once the address is known to escape, after every other local has
  one, whatever the declaration order or block. chunk_64's
  `Pose::Blend` has a zeroed `Pack64` (4 bytes) and an `Ent64` (8 bytes,
  aligned 2, so `BLKmode` and given its slot at its declaration) as
  defaults; the original has the `Pack64` at 0 and the `Ent64` at 8,
  GCC gave the `Ent64` 0 and the `Pack64` 8. Declaring the `Pack64` as
  `Pack64 z[2]` (8 bytes, aligned 4: `BLKmode` too) gave the original's
  frame and the match; any other declaration order or block didn't move
  it.
  The other way round, chunk_56's `Shadow::Init` has its colour (four
  bytes, its address passed to four calls) at 0x40, above the calls'
  returned 0x1C-byte temporary at 0x20; as `u8 col[4]` (`BLKmode`, its
  slot at its declaration) it took 0x20 and moved every copy's offsets.
  A struct of four `u8`s with `__attribute__((aligned(4)))` (`SImode`,
  so an `ADDRESSOF` pseudo) goes after the temporary: 51 aligned to 15
  (group D19; a plain four-`u8` struct is aligned 1 and `BLKmode`, which
  is why group D3b's try didn't move). Then two register pins matched it.
- **Locals in separate blocks share slots.** Variables declared in two
  sibling blocks can get the same stack slot; the original's frame shows
  where: `CobjetModel::DrawTree`'s matrix and its two vectors, both at `0x10`.
  Declared at function level they need a bigger frame.
- **A slot held below a later block: declare it mid-block.** In C++ a
  declaration in the middle of a block gets its slot there, after the
  statements above it have used and freed theirs, and keeps it to the
  block's end. chunk_02d's `CobjetModel::DrawTree` reuses 0x10-0x2F for its matrix
  products and the camera's vectors, then has the draw's copy vector at
  0x10 and the child's offset vector at 0x20 still taken when the child
  block's saved matrix and position go to 0x30 and 0x50 (here the matrix
  took the freed 0x10). `Vector3 tpos; Vector3 v;` declared once, after the
  matrix is set up and before the draw, in the block that runs to the end,
  gave the frame (and the vectors' uses in the draw branches and the child
  block are the same variables); 103 aligned to matching with the copies
  below.
  chunk_30's `CModuleMr3::CameraChase` was 0x10 short with the vectors declared at
  the top of their blocks: the original has two vectors at 0x80 and 0x90,
  over the turn's matrix `o1` (gone by then) and under the next block's.
  `Vector3 a, x;` declared right after `o1`'s block, in the block that
  runs to the end, gave the frame and every slot (111 to 81 aligned; with
  the copies below and two old `do`s dropped, 42; group D26).
  The copies there: a struct assignment of a 12-byte vector loads and
  stores through `$t` registers (the block move's), where the original
  has three loads into `$v0`, `$v1`, `$a2`; an inline doing the three
  loads into locals and then the three stores (`VecCopyL30`) gives those,
  and an instruction fewer when the same loaded words go on to a second
  copy.
- **A copy stored by name, read back through a pointer.** Where the
  original loads three words into registers, stores them to a stack
  vector off `$sp`, then reads the second and third back through
  `addiu $v1, $sp, 0x10` (the first kept in its register) to store them
  elsewhere, it is `x = m->t[0]; ...; v.vx = x; ...` followed by an inline
  copy taking pointers that reads all three into locals before its stores
  (`VSet02d(&o->m_pos, &v)`). A plain struct copy is a `lw`/`sw` block
  through `$t1`-`$t3`; the inline's copy with the reads interleaved with
  the stores was worse (chunk_02d's `CobjetModel::DrawTree`).
- **Which blocks free their slots (C++, GCC 2.91.66).** A block's locals
  are freed at the end of an `if` statement (its body's locals are free
  for the statements after it) or of a block at the function's top level,
  but a plain block nested in another keeps its slots until that parent
  ends: wrapping it in another pair of braces changes nothing. An inline
  function's locals are freed the same way, with the block the call is
  in: called inside a long-lived block, each inlined call takes new slots
  and a helper with its own matrix grows the frame. To keep one
  local alive under later ones, as chunk_17's `CrashBody::Start` keeps its
  aim matrix at 0x10 while three later matrices reuse 0x40, nest the
  earlier blocks in a block that runs to the end and pass the later
  locals into inline helpers rather than declaring them there.
- **An inline function's frame is one slot (C++, GCC 2.91.66).** When an
  inline function is integrated, all its locals get one stack temporary
  of its whole frame (laid out inside as the function's own), taken at
  the call and freed, whole, at the end of the statement. Measured with
  test functions: two inline calls in a row don't share (the second's
  64-byte frame doesn't fit the first's 32), but a block after the call
  reuses the freed frame (a `MATRIX` declared first takes the 32 bytes two
  `Vec`s had). And a frame is one request, so it skips a small free
  remnant a local of the same size would take: chunk_18's
  `CrashBody::Move` puts a short vector and two vectors (40 bytes) at 0x80,
  in three freed scratch vectors, past an 8-byte hole at 0x48 that a
  plain `SVECTOR` declared there takes. In a plain block of new slots
  only some are freed at its end (`{ V a, b; } { V n, m; }` puts `m` at
  0x30, past `b`), so a frame reused whole is a sign of an inline.
  chunk_42's `MotoAi::Turn` has three: a branch's pitch (`SlopeAngle`,
  two vectors) whose slot a quaternion and a vector at 0x40 and 0x48 then
  take, and an unused half step (`Half42`) whose vector the two matrices
  at 0x50 and 0x70 reuse above a vector kept from before them.
- **How a freed slot is reused: sizes, not bytes (C++, GCC 2.91.66).**
  Block locals are temporary slots (`assign_stack_temp` in function.c).
  A new slot records the size asked for: 12 for a `Vector3`, though it
  takes 16 bytes of frame. An inline's frame asks for its frame size,
  which is already rounded (16 for one `Vector3`, 32 for two). Freed
  slots next to each other are combined and their sizes added. A request
  takes a free slot of exactly its size first, else the smallest bigger
  one, and splits that only when 8 bytes or more would be left. The part
  taken counts as 16 (rounded to 8), so the last vector put in a freed
  region can take its whole remainder. chunk_30's `CModuleMr3::CameraFollow`: a block of
  `MATRIX t; Vector3 s, res, w;` leaves 68 over 80 bytes, and the next
  block's fourth vector got the last 20, 0x80-0xA0, which moved every
  later block's locals up 16 bytes. With `w` an inline's local (16 bytes,
  not 12) the total is 72, the fourth vector leaves 8 bytes at 0x90 (too
  few for the next `Vector3`, enough once combined with the next block's
  freed slots), and every slot came out as the original's. The other way
  round, a remainder of exactly 8 is taken by the next 8-byte local
  (an `SVECTOR`), and an unused `SVECTOR` declared before it keeps it at
  the original's new slot past the region. To read the slots of a
  compile, run `cc1plus` with `-g`: each local's `.def` line has its `.val`,
  the offset from the frame's top (add the frame size for the `$sp`
  offset), so a probe declaration (`Vector3 zz;`) placed anywhere shows
  what is free there (group D80b).
- **An inline's pointer to its own local never gets a register.** At
  integration, integrate.c records a pseudo set to a frame address
  inside the inline (`Vector3 *pb = &b;`) as a constant equivalence, and
  substitutes the address at each use: every call is given `addiu $aN,
  $sp, off` again, and jump deletes the set as dead. chunk_18's
  `CrashBody::Move` (group D65): `-da` shows `FallStep`'s `pb` already
  folded into `VecMulTo`'s and `VecShrTo`'s arguments. The original keeps
  sp+0x20 in `$s3` across both calls, so its pointer was set in the
  caller's own RTL (or came out of something opaque: `OPAQUE(pb)` gives a
  register). A pointer the caller sets (`pe = &e`) is kept.
- **A constant stored through the loop's hoisted address.** In a loop
  whose locals' addresses are hoisted (and spilled), a vector set to `{0,
  0x1000, 0}` whose 0x1000 goes through the address (`lw $t4, 0xCC($sp)`,
  `sw $t1, 0x4($t4)`) and the zeros off `$sp` is set through an inline
  taking its address (`VecSet42(&up, 0, 0x1000, 0)`); field by field all
  three go off `$sp` and the address isn't hoisted (chunk_42's
  `MotoAi::Turn`, with the next item 816 off to 294).
- **A shifted quotient as an index: `addiu 0xFFF; sra 13` then `addiu
  0x800`** is `T[(x / 4096 >> 1) + 0x800]`; written `T[(x / 4096 +
  0x1000) >> 1]` GCC keeps both shifts and the add (chunk_42's `SlopeAngle`).
- **An inline's struct result: write it through a pointer.** An inline
  returning a `MATRIX` by value (`r = SpinM(o);`) copies twice, its own
  local into the return slot and that into `r`; the original's one copy
  from a slot past `r` into `r` is an inline writing through a pointer
  (`SpinM(&r, o)` doing `*d = m;`). Returned by value into a declaration
  (`SVECTOR d = Angles(m);`) it is one copy, from the inline's slot just
  past `d`. A helper whose two blocks share a slot (`{ Vec d, rc; ... }
  { MATRIX n; ... }`, `n` over `d`) is a macro: as an inline its blocks
  take separate slots. chunk_18's `CrashBody::Contact`.
- **An inline's arguments are set before its body: a pointer meant to be
  set after the inline's first call.** Integrating an inline copies each
  argument into a pseudo ahead of the body, and an argument that isn't a
  constant address (a caller's `dv = &d`, or `*pdv = d` through a
  `Vector3 **`) keeps that copy: it is set before the body's first call
  and crosses it, so sched and reorg put it in that call's delay slot.
  Where the original sets it after the call, make the call from the
  caller through a one-call inline (`SpinRotation(&r, o);`, so `&r` is still
  built fresh), set the pointer after it, and pass it in. Its shorter life
  also raised its local-alloc priority over the neighbour it was swapped
  with (chunk_18's `CrashBody::Contact`, case 0's `dv` and `c`, group D74). The
  same block's helper split in two inlines called in two blocks (`{ Vec
  d, rc; t = PivA(&r, &c, &d, &rc, dv); } { MATRIX n; PivB(o, &r, &n, t);
  }`) shares the slot as a macro does while keeping `t` and `dv` in saved
  registers.
- **Addresses held in registers of their own: pointers set at a block's
  top.** Where the original keeps four stack vectors' addresses in four
  saved registers through a chain of calls (`VecMulTo(&a, ..)`,
  `VecShrTo(&b, &a, ..)`, ...), ours reused two registers, each address
  set before its first call. `Vector3 *pd = &d, *pc = &c, ...` declared at
  the block's top (in the order that gives the original's registers) sets
  them all there and the chain uses them. chunk_18's `CrashBody::Contact` tail,
  with `MATRIX *m = &o->m_60` for the translation's copies as field
  stores through `m` (the original's `0x14($s5)`); with the default case's
  pivot split (alone 215: `o`'s register moved), 105 to 75 aligned.
  The same for a matrix's translation: copied in with `VecCopyL18((Vector3
  *)m->t, v)` the `t` address is a pointer of its own (spilled and
  reloaded in chunk_18's `CrashBody::Move`); an inline storing the three
  fields through the matrix (`SetT18(&o->m_114, v)`) keeps `0x14($s4)`..
  off the matrix's address, as the original's (group D74, 96 to 67). And
  a pointer to an inline's local kept in a register across its calls is
  the caller's, set through a `Vector3 **` (`*pb = &b;`, then `*pb` at
  each use): the inline's own pointer gets integrate's constant.
- **An inline's parameters take its frame when one is a struct.** With a
  by-value `MATRIX` among its parameters, all of an inline's parameters
  are laid out in its frame as their incoming argument words, pointers
  too: `Pivot(o, r, c)` put `o` at the frame's start and `r` 4 bytes in,
  and `(o, c, r)` put `r` 8 bytes in (chunk_18's `CrashBody::Contact`, where the
  original's matrix is at the slot's start: not a by-value parameter).
- **A buffer in a local array, not returned by an inline.** An inline
  that fills its own buffer and returns it (`char *n = Name(fmt, item);`)
  hands the caller a pseudo. A loop after it keeps that pseudo in a saved
  register, and every other register in the function moves. A block-local
  `char n[0x40]; sprintf(n, fmt, item);` passes a constant address that
  the loop recomputes (`addiu $a1, $sp, 0x28`) and still takes the freed
  temporary's slot. chunk_21's `Scene::Frame`: 79 to 7 off.
- **Scalars and arrays take different stack slots (C++, GCC 2.91.66).**
  A block's array (`int v[4]`) takes a freed temporary's slot when it
  fits (the slot an inline's frame or a struct copy left behind). A
  scalar whose address is taken (`int a, b, c, d;`, `Hook21 *h;`) gets a
  new slot past everything so far, in declaration order. chunk_21's
  `Scene::Frame` passes the colour zone's four values by address: as
  `int v[4]` they went to 0x18 over the light's freed copy; as four ints
  they went after the hook pointer, as the original's do (0x6C to 0x78),
  and the frame came out at the original's 0xC0. A buffer that's reused
  across cases (0x18) while the scalars declared after it get new
  slots is an inline's frame. Here an inline returns a pointer to its
  own `char` buffer, and the caller uses it in the statements after.
- **A frame too big by a block's matrices: an inline.** chunk_43's
  `MotoAi::Ground` builds a turned matrix from three angles (three
  `MATRIX` and three `SVECTOR` locals) in the middle of a loop body; as
  a block of the body its locals took new slots past the freed ones
  (frame 0x140), as an inline taking the result matrix (`Turn43(m,
  &f)`) they're one slot of the inline's frame, as the original's 0x130.
- **Frame addresses computed at each use: calls through an inline taking
  pointers.** When the original passes `&r` and `r.t` as fresh `addiu ..,
  $sp, ..` at each call but keeps another local's address in a saved
  register, the calls are an inline's. chunk_65's `Backdrop::Draw` makes a
  matrix product and turns the translation (`MatMul(a, b, o);
  VecRotateGte(b->t, o->t); VecAdd(o->t, a->t);`, CompMatrix's
  steps): written out, GCC put `&r`, `r.t` and `&m` each in a saved
  register; as `Comp65(pm, &cam->m_00, &t)`, with `MATRIX *pm = &m` passed
  in and used again for the next product, only `pm` is (357 to 46 off).
  A one-call inline does it too: chunk_18's `CrashBody::Move` passed `&m`
  (sp+0x30) to `MatRotationSV` (0x800372E8) from the pseudo it later uses for
  another local at the same slot; through `RotationOf(&m, &o->m_10)` the
  call gets the address fresh, as the original's (134 to 110 aligned,
  group D61), and the product's `VecRotateGte`/`VecAdd` through an
  inline taking `o` (`m_80.t` built inside) another 6.
- **One term of a sum through an inline.** When the original copies an
  address from register to register between loads of the same array row
  (`addu $v1, $a3, $zero`, then `lh ..($v1)`), one of the loads is in a
  small inline taking the object and the index: chunk_29's `TrackMemBudget::Length` reads
  `m_spareCounts[k] * 31` through `SpareCountScaled(k)`, written second in its sum, and
  matched both its callers. Which term and where decides the copies; try
  each.
- **A difference of two fields through an inline: its loads aren't tied
  to the result.** Written in place, `span = o->m_6A - o->m_6C;` loads
  `m_6A` straight into the span's saved register (`lh $s0` ... `subu $s0,
  $s0, $v0`); through `YawSpan(o)` both loads go to temporaries (`lh $a1`,
  `lh $v1`, `subu $s0, $a1, $v1`), as the original's. chunk_61's
  `TrackCam::Update` matched with three such inlines in one case (the span,
  the turn `o->m_6C + (span * (s + 0x1000) >> 13)`, and the lean's
  quotient), from 19 off with the same code written in place; each
  inline moved a few registers, found one at a time after a permuter run
  suggested the lean's.
- **A constant multiplier in a local.** GCC folds `x * 0xC00 >> 12` to
  `x * 3 >> 2` (shifts and adds); the original's `mult` by a register
  holding 0xC00, shared by two products, is `int k = 0xC00;` and `x * k
  >> 12` (chunk_18's `CrashBody::Move`).
- **`new[]` and `delete` in C++ chunks.** An empty loop counting down to
  -1 after `__builtin_vec_new` is GCC's loop over the elements for an
  empty constructor: give the class one (`Buf63() {}`, chunk_63's
  `Anim::UseScratchMatrices`). A test for 0 before `__builtin_delete` is in the
  source for a struct without a destructor: `if (s) { delete s; }`
  (`Anim::RestoreMatrices`).
- **A post-increment tested as a byte.** An `lbu`, the `+ 1` stored, and
  the old value masked with `andi 0xFF` before its compare is a
  post-increment tested unsigned: `(u8)b->m_40++ < 7` (chunk_34's
  `CModuleMr3::EntryLapDone`); with the old value in a `u8` local the mask goes.
- **One result, one exit.** When the original keeps a function's result
  in a saved register across calls and returns it from one place, write
  it with one `int r` and nested `if`s, not early returns (chunk_34's
  `CModuleMr3::EntryPassGate`). Where nesting is awkward, `goto done;` to a last
  `done: return r;` does the same: chunk_04's `CollFace::FindNearFace` (a search
  through three loops) had `return r;` where `r` was still -1, and GCC
  returned the constant there and laid out the exits its own way; with
  the gotos every exit went through the original's `addu $v0, $s7,
  $zero` (191 to 59 off, then to a match). Keep as a `return` an exit
  the original leaves with the copy in its branch's delay slot.
- **Arguments passed through.** A result in `$t0`-`$t3` where GCC puts
  it in `$a0` can mean the function has parameters it hands on unchanged
  to a call, so `$a0`-`$a3` stay live until then: chunk_55's
  `Font::DrawText` was declared `(void)`, but chunk_22 calls it with four
  arguments and it passes them to `Font::DrawKerned` (whose asm reads all
  four). Declared with them and passing them on, it matched (from 3 off).
  Check other files' prototypes and call sites of a parked function, and
  the callee's first instructions for `$a0`-`$a3` reads.
- **Declare what a callee returns.** A call whose result is unused still
  changes the code around it with the callee's declared return type:
  chunk_18's `CrashBody::End` matched only with `CollPos::Move` declared
  `int` (it returns `$s2` in `$v0`), and chunk_42's `MotoAi::SetHitVelocity` only
  with `VecAddTo` declared `void`, as `include/langimg/cobjet.h` has
  it, not returning a pointer (the permuter's find). Check the callee's
  last instructions before trusting either. The original's callers didn't
  always see the definition's type: chunk_12's `CobjetMotoHumain::Move` matched only
  calling `VecSubTo` (which returns its first argument) as `void`.
  When the shared header or the definition can't change, declare a `void`
  alias of the same symbol for that file, `void VecSubToV(...)
  __asm__("VecSubTo");`, and call that.
  A function pointer counts the same: chunk_28's `RaceSlots::Start` calls a
  vtable entry (`v->m_64(obj + v->m_60, n)`) whose result it ignores;
  declared `void (*m_64)(void *, int)` the function's pointer took `$a2`
  and the object `$a3`, declared `int (*m_64)(...)` they took the
  original's `$v0` and `$a2` (as chunk_28's `RaceSlots::End`).
  An `int` return also moves the registers right after the call even
  when unused: chunk_70's `CardTask::SaveUpdate` takes `$v1` (not `$v0`) for the
  values loaded after its `printf` (`printf`) and chunk_73's
  `Card::RequestSave`, `Card::Erase` and `Card::RequestFormat`, all `int`; declared
  `void` it was 16 off. The C-defined vector helpers count too:
  chunk_68's `VecAdd` (`v += a`) returns `v` and chunk_67's
  `VecRotate` returns its output (`addu $v0, $a2, $zero`); chunk_41
  had both `void`, and declared as they are `MotoAi::UpdateMatrix` and
  `MotoAi::Slope` matched (a constant the original keeps in `$v1` was in
  `$v0`). The PsyQ library's own count too: `ApplyRotMatrixLV` returns its
  output (`VECTOR *`), and chunk_65's `World::SetAnchor` matched only with it
  declared so (the words loaded after the call took `$v1` and `$a0`, not
  `$v0` and `$v1`). A sweep of a chunk's `void` prototypes against the C
  definitions' return types finds these. The asm-only helpers count as
  well: chunk_67's `VecRotate` and `VecRotateGte` end with `addu
  $v0, $a2` and `addu $v0, $a1` (their output), and declared so in
  `cobjet.h`, chunk_09's `CobjetMotoHumain::MatrixFromAngles` matched (2 off: a constant built
  before the call in `$v0`) and chunk_06's `Frustum::Transform` went from 48
  to 35 (wave 2). Read the callee's last instructions for an `addu $v0`.
  The other way round counts as much: chunk_38's `MotoBase::UpdateVelocity` and
  chunk_51's `CanimVertex::Update` matched only with chunk_68's vector helpers
  (`VecShrTo`, `SVecAddTo`, which return their destination)
  called through `void` aliases. A script that flips each callee's return
  type in turn (an `__asm__`-labelled alias, non-`void` to `void` and
  `void` to `int`) for every parked function of a range is cheap and
  found both (the second wave's group 3), and the permuter a third
  (chunk_38's `RaceEntry::CrashEnd`, through an existing alias the first sweep
  skipped).
- **A call with no declaration.** cc1plus 2.91.66 only warns about a
  call to an undeclared function ("implicit declaration of function `int
  f(...)'") and compiles it as returning `int`, so parked C can carry one
  unnoticed. chunk_29's `CModuleMr3::CameraBody` called `Matrix::RotationY` that way;
  declared `void`, as the other chunks have it, it matched (6 off to 0
  with the change below). Compile a chunk with `-D NON_MATCHING` and read
  the warnings.
- **Declare what a callee takes.** As with return types, a prototype
  with the wrong number of arguments changes the caller: chunk_24 passed
  `k` to `CobjetAngles::Clear`, which takes nothing (chunk_02b's definition),
  and kept `k` in another register for it; declared as defined,
  `CModuleKeep::Start` matched. The other way round, a prototype with fewer
  arguments than the definition leaves out a value the original passes.
  The near-miss then reads as "a value in `$a1` where we have another
  register" or "the original loads a field we never use". This was the
  case for chunk_52's `Display::BeginFrame` (`OtBufferBase::SetPackets` takes the buffer's
  size too) and chunk_34's `CModuleMr3::EntryLapDone` (`CModuleMr3::PlayerHudLayout` takes the
  bike's index). Both matched once the argument was declared and passed.
  A sweep of every chunk's prototypes against the definitions' parameter
  counts finds these. And when a library function's real prototype
  returns something the original's didn't (`memcpy`), a second declaration
  returning `void` with an asm label (`void memcpy20(...)
  asm("memcpy");`) calls the same symbol (chunk_20's `Scene::Begin`).
- **An index as a byte offset.** An `addu` whose operands come out the
  other way round (the array's address second) is an index scaled by hand:
  `*(int *)((char *)q + (n << 2))` (chunk_24's `ModuleRunner::Post`, chunk_04's
  `Seq::Step`). It can also order two addresses: chunk_33's `CModuleMr3::Message`
  passes an object from an array and a table's entry, and builds the
  table's first; indexed, GCC built the object's first and every register
  after it moved.
- **Two locals in one stack slot: a union.** When the original writes a
  value of one type over a slot it just used for another (a vector, then
  a short vector read back), declare the two as a union, before the
  locals that come after them in the frame (chunk_30's `CModuleMr3::CameraPath`).
- **Arguments passed through.** A function that keeps a register it never
  sets (the original uses `$a3` for its object where yours uses `$a2`) may
  take an argument it only passes on: chunk_44's `HudItem::Draw(o, a)` hands
  `a` to its virtual call, and `HudSprite::Draw` passes its own on to it.
- **A conditional pointer through a temporary.** When the original builds
  a pointer in a scratch register on one branch and copies it to its saved
  register at the join (`addu $v1, $t1, $v0` then `addu $s3, $v1, $zero`),
  with the scratch register zeroed in the other branch's delay slot, write
  it through a temporary: `x = 0; if (k >= 0) x = &r->m_2E8[k]; b = x;`.
  Set the temporary to 0 where the original zeroes it, after the statement
  before it (chunk_24's `CModuleGameMenu::FillChamp`).
- **An object through a macro, not a local.** Two values loaded together
  (an object's flags and its current item) that land in each other's
  registers can come back by reading the item through the macro each time
  (`CUR21(s)->m_08`, `s->m_A80`) instead of a local `c = s->m_A80`. CSE
  still loads it once, but its pseudo is allocated after the flags'
  (chunk_21's `Scene::Frame`).
- **Copy a parameter into a local.** Two saved registers swapped between an
  argument and a local can come back with `T *o = o_p;` at the top
  (chunk_35's `CModuleMr3::UpdatePlaces`, chunk_45's `HudText::FirstUnused`).
- **A constant argument through an inline function.** When the original
  loads a comparison's constant before the loop's other values, the loop
  may be an inline function taking it as an argument (chunk_31's
  `CountKind(1)`).
- **An index's byte offset added to the base.** `(T *)((i * 5 << 4) + (u8
  *)base)` (chunk_44) or `((j << 5) + (u8 *)row)` (chunk_41) where `base[i]`
  adds the other way round. Two reads of a reloaded table at the same
  offset plus a constant, `p[o + 0x20]` and then `p[o + 0x21]`, fold the
  offset into the first sum's register and read the second from it
  (`addu $s0, $s0, $a1`, `lbu 0x21($s0)`); `*(p + o + 0x20)` adds the
  offset to each freshly loaded base instead (`addu $v0, $v0, $s0`, `lbu
  0x21($v0)`), as chunk_69's `BdVitesseUpdate` does (66 to 52 aligned).
- **Unsized symbols for block copies.** A short string or struct copied
  from the data through a register (`lui`/`addiu` into `$t3`, then
  `lwl`/`lh`/`lb` from it) is a symbol declared without a size: with one
  (`extern short D[2];`), GCC loads straight from the symbol instead.
  chunk_56's `RacePanel::Setup`, `RacePanel::SetRacers` and `RacePanel::SetSpeed` matched
  with `extern short D_800C8AC0[];`.
- **A chunk without split addresses.** When a function's addresses are
  `la`s the scheduler never moves (`lui` and `addiu` together, never in a
  delay slot), try `--cflags=-mno-split-addresses` in `tools/try_func.py`;
  if every matched function of the chunk survives it, set it in the
  chunk's `_CFLAGS` (chunk_54). Where one function needs split addresses
  (a `lui` in a delay slot), the chunk can't take it (chunk_58, 71, 72).
- **One variable for a run of constant stores.** When the original loads
  each constant into the same register just before its store (`li $v0, 6;
  sw; li $v0, 14; sw; ...`), and GCC loads the next one early into another,
  store them through one variable reassigned each time (`v = 6; o->a = v;
  v = 14; o->b = v;`): its reassignments keep the scheduler from hoisting
  the next load (chunk_51's `Display::Defaults`).
- **`delete[]`, not `__builtin_vec_delete`.** Freeing arrays one after
  another, chunk_28's `CModuleMr3::Stop` matched with `delete[] (u8 *)p`;
  calling `__builtin_vec_delete(p)` directly put the reloaded pointer
  after each call in `$v1` instead of `$v0`.
- **A retry as a `goto`, with the label's first statement in the jump's
  delay slot.** When the original jumps back to the top of a block with a
  `j` whose delay slot repeats the block's first instruction (and the
  same instruction also comes just before the block), the source is a
  label and a `goto`, with that instruction as the label's first
  statement: `reorg` copies it into the backward jump's delay slot and
  retargets the jump after it. As a `for (;;)` GCC hoisted addresses out
  of the loop instead (chunk_38's `CModuleMr3::RaceEntryHitWalls`, `top: pa = &a;`).
- **A store that makes GCC read a global again.** GCC 2.91.66 doesn't
  think a store to a struct field can change a plain scalar global, so it
  reuses a global's loaded value across such stores; after stores through
  a plain `int *` it reads the global again. When the original reloads a global
  right after copying it somewhere, write the copy's destination as an
  `int *`: chunk_61's `TrackCam::Update` copies the camera's position
  (three small words) into the camera through `int *` and then reloads
  them as the original does. chunk_51's `SpriteDraw` updates a
  texture's page through `u16 *tp = &t->tpage;` for the same reason: the
  packet pointer (a global) and the page are read again after it.
- **Loads into locals, then the sums, for a call's arguments.** When the
  original loads all of a call's operands (three angles and a pointer)
  before adding them, write the loads as locals and the sums as `+=`
  statements before the call; summed inside the argument list, GCC loaded
  the pointer first and the angles into other registers (chunk_64's
  `Anim::PoseMatrices`, from 6 off to 0).
- **Unused locals.** A frame bigger than its variables need means the
  original had locals the optimiser dropped: `int unused[6];` gives
  `SndEngine::WaitQuiet`'s 0x30-byte frame.
- **The base re-read inside the loop.** When a loop's test uses a field
  of the object it walks (`r->m_1E38`) and the original keeps a second
  copy of the base in another register, read it again through its owner
  in the loop (`o->m_378->m_1E38`): GCC copies the base once before the
  loop for it. With the local, the loop came out 4 off (chunk_36's
  `CModuleMr3::RacingUpdate`, the permuter's find).
- **A literal address** for something at a fixed address: the boot
  executable jumps to the game's entry point through
  `(*(void (**)(void))0x800117F0)` (`GAME_ENTRY`); through a declared
  symbol GCC loads it into another register (`main`). The bytes are the
  same either way.

- **An unused `volatile int` takes 4 bytes of the frame.** A spill slot
  4 bytes past the last local (`0xC4($sp)` where GCC put `0xC0`), the
  frame's size the same, came from an unused `volatile int` declared
  after the locals: an aggregate rounds to 8 bytes and moves the frame,
  a plain `int` stays in a register or goes away (chunk_06's
  `Frustum::Transform`, wave 2).
  chunk_11's `CobjetMotoHumain::DriveStep` needed 8 more bytes of frame (0x80 for
  0x78) with every local in its place: `int unused[2]` or `short[4]`
  changed nothing, a `Vector3` added 16, a `volatile int` the 8.
- **An unused aggregate still takes its stack slot.** GCC 2.91 gives
  every local struct or array its slot whether it's used or not, so
  frame bytes the code never touches can come from a declared, unused
  local of the right size (`int u[2];` for 8 bytes: chunk_05's
  `Frustum::SetView`, wave 2). Each Vector3 local is rounded up to 16
  bytes, which tells a run of separate locals (16 apart) from an array
  (12 apart: chunk_06's `Frustum::Transform`).

- **A copy of an argument for the value cleared in a branch.** chunk_38's
  `CModuleMr3::SetupBike` picks a slot `k` (its last argument) unless the race's
  mode is one of four, when it's 0: `int slot = k; if (...) slot = 0;
  ... &o->m_388[slot]` matched, `if (...) k = 0;` put the mode in `$a0`
  instead of `$v1` (7 off). A parameter assigned in the body is worth
  trying through a block-local copy; a copy made at the top of the body
  changed nothing in any of chunks 38-52's parked functions (wave 3).
- **Stores GCC deletes, through a volatile pointer.** When the original
  stores a value to the same stack slot several times, GCC 2.95 keeps
  only the last store. chunk_46's `SceneSoundVoice::Apply` builds a mask in three
  steps (1, 9, 0x89), each stored. Write the steps as stores of
  constants through a `volatile` pointer (`*mask = 1; *mask = 1 | 8;
  ...`). `|=` would read the mask back (wave 3).
  A struct field too: chunk_11's `CobjetMotoHumain::SpeedTimers` stores 0x5AC twice
  (`b->m_5AC += b->m_298;` then the excess off); GCC drops the first.
  The second through a volatile (`*(volatile int *)&b->m_5AC = t;`) keeps
  both; the first volatile instead reorders the whole function.
- **A second pointer for a loop over one value.** chunk_50's
  `CanimMove::AngleNear` steps `*a` down in a loop and tests it after. Through
  a copy of the pointer for the loop (`short *p = a;`), GCC keeps the
  value in a register through the loop and reads that register after it,
  as the original does. With one pointer, it reloads the value (wave 3).
- **A macro's `do { } while (0)`.** A bare `asm` macro turned into
  `do { asm(...); } while (0)` moves registers the way the permuter's
  `do { } while (0)` finds do. chunk_52's `GTE_SET_ROT_V` wrapped like
  that put `Model::DrawSprite`'s camera in the original's register (38 to 16
  off with the rest, wave 3). Try it on a parked function's `asm` macros
  first.
- **Keep an address out of a branch's delay slot.** The first scheduling
  pass (before register allocation) moves a value with no use left in
  its block, such as an address kept for a later call, down to the
  block's end, and reorg then fills the branch's delay slot with it.
  chunk_14's `CobjetMotoHumain::Landing` sets `v = &b->m_2A0` right after a division
  and the original keeps it there, the slot taking the halving's `sra`;
  `v` written anywhere in the block came out last (10 off). Its
  assignment in a `do { } while (0)` holds it in place (3 off, group 1t):
  the loop notes are a barrier for that pass. A workaround; comment it.
  It then matched without the barrier (group 1u): the test's constant in
  a local set just before `v` (`int two = 2; v = &b->m_2A0; ... if
  (b->m_58 == two)`) is loaded ahead of `m_58`, takes the original's
  `$a1`, and `v` stays after the division too. Set after `v`, or before
  the sums above it, the constant was 10 or 241 off; a local for `m_58`
  instead, 3.
- **Store and keep in one statement.** `t = *p = v - x;` keeps the new
  value in the register it's computed into, stores it and tests it from
  there; `t = v - x; *p = t;` gave other registers in all four branches
  of chunk_14's `CobjetMotoHumain::SlopeDamp` (20 off to matching, the permuter's find,
  wave 2).
- **A `do { } while (0)` moves registers.** The permuter's last step on
  chunk_06's `Frustum::ScanTriangles` (51 to 24 off) wrapped one `MULSHIFT`
  statement in `do { ... } while (0)`: the loop notes it leaves raise
  the loop depth that weights each reference in global-alloc's
  priorities, so the values used inside move up (ui.h's `ADD_PRIM` is
  one such macro: chunk_52b's case). The permuter found the same for
  chunk_10's `CobjetMotoHumain::ClutchStep` (11 to 7 off, its call result into `$a0`)
  and chunk_09's `Motor::SetUpshifts` (11 to 3), so once one turns up, try
  it around each statement of a near-miss. A macro of the original's is
  the likely source; keep it with a comment saying so.

A local pointer the original doesn't have: when the original copies a
loaded member into a second register in a delay slot (`addu $a0, $a2,
$zero`) and uses one copy for tests and the other past a label (a loop's
start), it reads the member again where the C reads a local
(`o->m_378->m_00` for the tests, `o->m_378->m_2E8` for the loop): CSE
gives the tests the register it loaded, the loop keeps its own
(chunk_34's `CModuleMr3::ClockUpdate`, 5 off with one local `q`).

A loop over a 2-D table whose element address is rebuilt each pass (row,
then column, then the table's offset: `sll`, `addu`, `addu`, `addiu
0x1A8`) with both fields stored through it, where GCC strength-reduces the
index into a counter and stores at `0x1A8`/`0x1AC` from it, clears the
element through an inline taking it (chunk_35's `ClearSplit`, now
`RaceSplit::Clear`).

**Stack slots of block locals, temporaries and inlines (C++).** In the
C++ chunks a block's local struct is freed at the block's end, and a later
block's local or a by-value argument's temporary takes its slot again. An
inlined function's frame is placed as one block, its locals at their
offsets in it (a `Vector3` 0x10 in, past the outgoing-argument words).
chunk_14's `CobjetMotoHumain::Landing` keeps a second sum at 0x40 and the by-value
argument's temporary at 0x30, where the first sum was: as a block local
the second sum took 0x30 and the temporary 0x40; as an inline's local it
lands at 0x40. (Its pointer parameter is then a pseudo live across the
inline's call, which can cost a saved register.)

**A divisor that's a ternary is two divisions.** `x / (d > 0 ? 0x898 :
0xC80)` is folded into two divisions by constants (two reciprocal
multiplications); `dv = 0xC80; if (d > 0) dv = 0x898; x / dv` is one
`div` (chunk_14's `CobjetMotoHumain::Landing`). A divisor in its own variable before
the division also has GCC compute it before the dividend.

**A load nothing uses before a jump.** `lw` of a field on a path that then
jumps to a store of a constant (`if (m->m_14) { lw 0x18; j store_1 }`) is
a test jump threading removed: `if (a && b) x = 1; else if (a || b) x = 1;
else x = 0;` gives it (the `b` test on the `a` path is threaded to the
store, its load stays). chunk_14's `CobjetMotoHumain::Landing`.

**Field addresses in saved registers and spill slots can be global
CSE's.** chunk_13's `CobjetMotoHumain::GroundContacts` keeps `&b->m_254` in `$s7` and a
copy at 0x120, `&b->m_260` at 0x110 and 0x124, and sets `&b->m_234`'s
register in several delay slots (where GCSE inserted it on each path).
With GCSE on (the chunk's default), plain `&b->m_254` at every use gives
exactly those copies; named pointer locals were further off. Try the plain
expressions before inventing variables for such registers.

**A table's pointer born in the block that writes it.** chunk_70's
`MenuDataStaticInit` fills 15 entries of a global table inside an `if`. The
original's address halves come out as for two CSE blocks (entry 0's
`%lo` add in a temporary, the rest's in a saved register after the
second call, so the second `memset` keeps its size in the delay slot).
`Entry70 *d = gMenuData;` declared at the top of the `if`, the entries
written `d[i] = e`, matches; the same pointer at function scope is far
off (67 aligned), and the global indexed directly is 3 off.

**A local array's element as a giv: its address in a pointer set at the
loop body's top.** When the original strength-reduces `buf[k]` (a stack
array) to a pointer of its own (`addiu $a0, $sp, 0x10` in the preheader,
then a saved register stepped by 4) but GCC keeps `k * 4` and adds the
frame address at the use, read the loop dump (`-dL`): the frame address
is set right before the use, a movable "not desirable" (life 1, savings
1), so the address isn't invariant and buf[k] is no giv. `int *bp =
buf;` as the body's first statement, with `bp[k]` at the use, makes that
address live across the body: loop moves it out and reduces the giv
(chunk_69's `BdVitesseUpdate`, 52 to 29 aligned with the counter fix
below). The pointer set before the loop is worse: it is then a variable
of its own in a saved register. chunk_36c's `CModuleMr3::RaceReset` (group D37):
`a[i] = i` moved before a call lost its giv the same way; `int *pa =
&a[i];` near the body's top and `*pa = i;` at the store brought it back.

**A later loop's counter in an earlier variable.** When the original's
counter for a later loop sits in the register of a variable the earlier
code used for something else (an index that's dead by then), write the
loop with that variable. It also changes the earlier variable's
priority, which can give the other saved registers their order
(`BdVitesseUpdate`'s `for (k = 1999; k >= 0; k--)`).

**A spill slot of its own for a field's address: a pointer local.**
chunk_35's `CModuleMr3::SoundsUpdate` spills five stack addresses across its calls,
one of them the matrix's translation (`&m.t`, 0x6C). Passed as
`(Vec35 *)m.t` at each use, GCC kept it as the matrix's address plus
0x14 (four slots, a frame 8 bytes short, 152 off); `Vec35 *tr = (Vec35
*)m.t;` declared in the loop and passed at both uses gave the fifth slot
(11 off). The slots follow the pseudos' order, which is the order they
were declared or first computed in: at the loop's top `tr` came before
the matrix's and the first vector's addresses (its slot first), and
declared in a block around the two calls that use it, after them, it
matched. Where spilled values come in the wrong order, move the
declaration down into a block.

**Spill slots in another order: declare the late value where it is first
set.** Reload gives each pseudo without a register its slot in pseudo
number order, and a block's variables get their pseudos at the block's
start. When the original spills a loop's hoisted addresses at 0xF0-0xF8
and a variable set after the loop at 0xFC, and ours puts the variable at
0xF0 and the addresses after it, the variable was declared at the arm's
top: declared where it is first set, after the loop (`u32 first = -1;`),
it comes after them (chunk_24's `CModuleGameMenu::FillResultPages`, 101 to 92
aligned, group D61). A hoisted address needs no variable at all: the same
accessor at each use (`VecAdd(MatT43(&f), ...)` twice) is hoisted by
loop.c and matched into one pseudo, numbered where the first use is
expanded. chunk_43's `MotoAi::Ground` (group D80c) had `f.t`'s pointer
declared at its block's top, before `q.t`'s pseudo, and the two spill
slots swapped; through the accessor alone they are the original's. The
variable had also given CSE a register to put in place of a third,
fresh `&f.t`, one more reference and a saved register it shouldn't have.

**An entry in `$a3` between calls, another in a saved register: two
variables.** One variable assigned several times takes a saved register
if any of its values lives across a call. When the original keeps some
of its values in `$a3` (set from `$v0`, used up before the next call)
and others in `$s1`, the short ones are block locals of their own
(`{ Entry25 *e = Find(...); ... }`). chunk_24's `CModuleGameMenu::FillResultPages`
(three blocks, 85 to 57 aligned with a `do { } while (0)` it no longer
needed dropped).

**A frame short of the original's spill slots: which stack addresses it
keeps.** When the frame is 8 bytes smaller and the original has two more
spill slots past the locals, count the stack addresses it keeps in
saved registers or slots against the ones it builds at each use: a
local's address in a pointer local (or a caller-level local passed to a
call) is a pseudo that lives from its first use to its last, an inline's
local or a bare `&x` passed into an inline is rebuilt each time and costs
nothing. chunk_18's `CrashBody::Move` (frame 0x100 for 0x108) keeps an
inline's two sums (`f`, `g` in `AimRider`) and the caller's `e` in
`$s1`, `$s0` and `$s3`; with `Vector3 *pf = &f;` and `*pg = &g` in the
inline and `pe = &e` passed in, and a `do { } while (0)` dropped, the
pressure spills four values at 0xD0-0xDC and the frame is the
original's (151 to 143 aligned, group D23), though not yet the same four
values. chunk_46's `ReplayPath::Record` the other way round: the original
builds the position push's scratch vector at each call and keeps the
frame's address; the push written as an inline (`PushValue`,
`ReplayHist::FromValue`'s body) and `ReplayPathFrame *pf = &f;` set at the
top of the block for the final write gave both (64 to 47).

**An inner loop's stack base kept in the outer loop: a do-while.** When
the original builds a stack array's address (`addiu $t0, $sp, 0x30`) in
the outer loop, just before an inner loop over it with no entry test,
and ours hoists it out of the outer loop into a saved register, check
the inner loop's shape: chunk_04's `CollPos::Move` counts `i` down from 2
or 3 to -1 as a `for`, whose entry test (`beq $a1, $s2`, the -1 CSE'd
into `k`'s register) the original doesn't have. As a `do { } while (--i
!= -1);` the address is set in the outer loop's body as in the original
(85 to 73 aligned, the original's length): passing the array through an
inline or a pointer local had not moved it.

**A row pointer against `-fmove-all-movables`.** chunk_31's
`Race::ResetTimes` clears `r->m_1A8[i][j]` (two fields) in an inner loop;
with the chunk's flag the invariants `r + 0x1A8` and `r + 0x1AC` went
into saved registers. `Pair31 *p = r->m_1A8[i];` and `p[j].m_00 = ...`
made them a pointer of the outer loop (26 to 3 off).

**A null pointer set first.** `return i < 0 ? 0 : &r->m_entries[i];`
compiles to the address, a `j` over the null's `addu $v0, $zero, $zero`;
the original's `bltz` with the null in its delay slot and no jump is `e =
0; if (i >= 0) e = &r->m_entries[i];` (chunk_05's `TrackPlaceBike`, its
`EntryAt`).

**A stack vector's address in a saved register.** Where the original keeps
a local vector's address in a saved register for one call (`addiu $s0,
$sp, 0x60` before an earlier call, `addu $a0, $s0, $zero` later), a
pointer local to it does it: `Vector3 *pf = &f; ...; VecDivTo(pf, &g,
0x1000);` (chunk_10's `CobjetMotoHumain::HitWall`, 435 off and 4 runs to 23 and none).
Which of a block's vectors are kept and which rebuilt at each use
(`addiu $a0, $sp, 0x18` at every call) can need both the declaration
order and a pointer: chunk_30's `CModuleMr3::CameraUpdate` keeps `&a` and `&b` in
`$s1`/`$s2` and rebuilds `&d`, lowest in the frame. `Vec30 d, b, a;`
gave the frame (d at 0x18) but put `&b` in `$s0` and the time in `$s1`
(161 aligned); with `Vec30 *pb = &b;` as well, passed at `&b`'s two
uses, it matched (42 aligned to 0; pointers for both `&a` and `&b` match
too, one for `&a` alone stays at 161).

**A flag read into a variable to load it first.** `if (b->m_14A || ...)`
right after the block's pointers are set (`Vector3 *h = &b->m_330`) had
GCC set a pointer before the flag's load, with a `nop` after it; `int a =
b->m_14A;` declared before the pointers loads it first (chunk_12b's
`CobjetMotoHumain::GroundDrag`, 2 opcode runs to none).

**An absolute value whose branch tests the call's result.** `g =
func(...); g = g < 0 ? -g : g;` (or `if (g < 0) g = -g;`) has the
branch test `g` after its copy from `$v0`, a `nop` in the delay slot;
the original's `bgez $v0` with the copy `addu $a0, $v0, $zero` in its
delay slot and `negu $a0, $a0` after is `g = g >= 0 ? g : -g;` (chunk_11's
`CobjetMotoHumain::DriveStep`: the size right and no opcode runs out of place, 438 off
to 152). The same form for `v = g >= 0 ? g : -g` later in the function.

**A constant vector through an inline setter.** `z.vx = 0; z.vy = 0x1000;
z.vz = 0;` then a copy of `z` had GCC know all three words; the
original reloads the first (`sw $zero, 0x48($sp)`, then `lw $v1,
0x48($sp)`) and knows the other two, which `VecSet(&z, 0, 0x1000, 0)`
(stores through the pointer parameter) gives (chunk_11's
`CobjetMotoHumain::DriveStep`, 5 runs to 2). An initializer (`Vector3 z = {0, 0x1000,
0}`) copies it from the data instead.

**A clamp of a field just stored reads it back.** `b->m_E4 = s; b->m_E4 =
b->m_E4 < -m ? -m : b->m_E4 > m ? m : b->m_E4;` gave the original's
branches (the value in the register it was stored from); clamping `s`
itself into the store compiled to other tests (chunk_11's
`CobjetMotoHumain::DriveStep`, 23 runs to 20).

**A bitfield read and never used: a test cross-jumped away.** When the
original extracts a field (`lw`, `sll 26`, `sra 27`) just before a call
and never uses the value, the source tests it to choose between two
identical calls (`if (kind == 1) f(o, s); else f(o, s);`). Cross-jumping
merges the calls after reload, so the branch goes and the test's inputs
stay, with no pass left to delete them. A constant the test compared
with can also stay behind in its reload register (chunk_24's
`CModuleGameMenu::FillChamp`, where the 1 is rematerialised through `$t1` and does
nothing).

**A bitfield compared with a constant is a mask test.** `e->m_kind5 == 1`
on a signed 5-bit field becomes `andi 0x3E` and a compare with 2; where
the original extracts the field (`sll 26`, `sra 27`) and compares, write
the shifts on the whole word, `(e->m_flags << 26 >> 27) == 1` (chunk_05's
`TrackPlaceBike`). An inline function returning the field
(`static inline int EntryKind(Bk40 *b) { return b->m_bits.m_kind; }`,
compared as `EntryKind(b) == 1`) does the same: GCC 2.91 inlines in RTL,
after fold-const's mask test (chunk_38's `CModuleMr3::BikeDraw`).

**An addressable local's slot, and where the spills go.** GCC 2.91
rounds a BLKmode local (a struct or array) up to 8 bytes, and the
pseudos reload puts on the stack go after the locals. chunk_06's
`Frustum::ScanSpan` had a 0x14-byte cursor struct at 0x20 whose last field,
an `int` passed by address, made it 0x18: the three spilled values went
to 0x38, 0x40 and 0x44 and the frame was 8 bytes too big. The index as
its own `int` after the struct (`RunCursor c; int idx; ... int *pidx =
&idx;`) is a 4-byte slot at 0x30, and the spills took the original's
0x34, 0x38 and 0x3C. When a frame is 4 or 8 bytes off and every stack
offset after one point is off, check the locals' sizes before the
register allocation.

**A pointer argument of an asm macro in a local.** chunk_07's
`Particles::DrawStreaks` went from 24 to 17 off with the ordering table's entry
in a block-local (`u_long *o = ot + z; ADD_PRIM(o, p);`) rather than
`ADD_PRIM(ot + z, p)` (a permuter find); `Particles::DrawLines`, its twin,
didn't take it.

**Inlines with pointer and int parameters for vector copies.** chunk_09's
`CobjetMotoHumain::UpdateAngles` went from 146 off to 6 with a matrix's z column read
through `MatColumnZ(Vector3 *v, MATRIX *m)` (the three reads into locals,
then the stores: the first store by the field's name, the others through
`v`) and an `SVECTOR` set through `SVecSet09(v, int x, int y, int z)`
(`lh`, not `lhu`, for the angles copied); the last 6 were
`VecCrossShiftCall` called through its `void` alias
(`VecCrossShiftCallV`, as the chunk's bike-matrix function already did).

**An inline's pointer argument written in the call.** chunk_05's
`TrackPlaceBike` set a point's address into a local and passed it,
`q = &s->m_pts[k]; d = PlaneOf(&n, q);`: GCC copied `q` into another
register for the inline's parameter (an `addu $a1, $t0` before the
call). With the address written in the call, `PlaneOf(&n,
&s->m_pts[k])`, the sum is built in the register the inline uses, as the
original's `addu $a1, $s2, $a1`. Six calls written so took the function
from 21 opcode runs out of place to 11.

**A stack address's pointer set twice for a short life.** CSE puts a
pointer local's offsets in a register (`pd->x`, `pd + 0x14` CSE'd) but
folds a stack address (`&d`, `d.t`) into each use. So the place where
`pd = &d` is set decides which uses go through the register: the uses
before it are computed again each time, and the ones after it read the
register. chunk_49's `Traffic::MakeWay` keeps `&d` in `$s0` for the two
calls after a direction but computes it at the direction's own calls.
`pd = &d` right after the first direction gives that split. A second
`pd = &d` at the loop's top is hoisted (`-fmove-all-movables`). It also
gives `pd` two short lives instead of one long one, so its priority
beats the loop counter's for the first saved register (66 off to 41).
chunk_48's `TrafficCar::Update` is the same mix in a matrix product: `MATRIX
*pr = &r;` passed to the product, with `&m` written at each call, gives
the original's `&r` in a register and `&m` computed at each call.

**A pointer moved on in its base's register: `lw $t0, 0x14($s0); addiu
$s0, $s0, 0x14`.** The struct pointer is moved on to a member array after
the array's first element was read through the pointer itself. Write a
pointer to the array (`long *pa = e->t;`) and read every element through
it, each into a local. CSE folds `pa[0]` into `e + 20`, and when that
load comes before `pa`'s `addiu` in sched1's order, e dies at the `addiu`
and local alloc gives `pa` e's register. Whether it does depends on the
order of the loads: chunk_53's `Model::SetMatrix` got it for e with `ax, by,
ay, az, bx` (30 to 22 off, and two `do`s dropped), but not for the
camera's pointer. A random sample of the orders that respect the
dependencies (a short script over the loads and subtractions, about 160
compiles) found it.

**An assignment the original repeats after a call: one in the source,
the other reorg's.** When the original sets a variable to the same value
on two paths (`addu $t5, $s3` in a branch's delay slot and again after a
call) and ours gives it a saved register, the source likely had the
assignment once, at the join: reorg fills the branch's slot from its
target and moves the branch past it. Written in both places, CSE drops
the second and the value crosses the call. the sound engine's `SndNote::FindVoice`
(`found = best;` after both stolen voices, 99 to 46 aligned).

**A comparison copied into another register: `&&`, not `?:`.** `free =
free && free2;` keeps `free2` (an `sltiu`) in a register of its own,
copied (`addu $t0, $v0`) before the `!= 0` of the `&&` reads the
original; `free ? free2 != 0 : 0` is the same code without the copy.
Same function, with `pri2 = 0;` moved after it (the `&&`'s 0 and
`pri2`'s then share `$a0`): neither change helped alone (each worse by
the aligned count), together they matched it.

- **A word copied through pointers, so CSE folds its address.** A
  struct's fields copied as `d->a = s->a; d->b = s->b;` with `s =
  &rec->m_one` and `d` the race's: CSE folds the first word's addresses
  into `0x40(rec)` and `0x1DF8(race)` (the pointer's equivalent is
  cheaper), the second stays `4(s)`. When the original has both words off
  the bases (`0x44(rec)`, `0x1DFC(race)`) and the later shorts off the
  pointers, the second word went through pointers of its own: `int *dn
  = &d->b; int *sn = &s->b; *dn = *sn;`. Each pointer is a pseudo set to
  `s + 4`, which CSE folds into `rec + 0x44`, and the load and store
  through them take that. A struct copy of the two words gives both
  addresses too but loads both before storing either (chunk_34's
  `CModuleMr3::RaceOver`, `RecordCopy`, 74 to 69 aligned, group D34).

- **An inline's address argument made where it's used: pass the base.**
  An inline's pointer parameter is set at the call, before the inline's
  first statement; when the original computes the address only at its
  use (after two calls, then spilled), pass the object it's a member of
  and take the address there. chunk_18's `CrashBody::Move`: `FallStep(o,
  sp)` with `VecAdd(&o->m_E8, &a)` inside, so `&o->m_E8` is made after
  `VecShrTo` and the `m_D4.vy` store goes into `VecMulTo`'s delay slot as
  the original's (140 to 134 aligned, group D34).

### Struct copies

A struct whose members are all shorts and bytes is 2-aligned, and GCC
copies it with `lwl`/`lwr` pairs; the original's `lw`/`sw` copy means an
`int` member that aligns it (`RangeDef`, `Dashboard::Init`).

**Which copy it was, read off its registers and offsets.** Three forms
compile differently, and the original's shows which:
- a struct assignment (`w = b->m_330`) is a block move: reload's scratch
  registers (`$t2`-`$t5` and up), the loads at the field's offsets;
- a copy inline taking pointers (`VecCopyL(&d, &s->m_64)`: three locals,
  three stores) loads the first word at the offset and the other two
  through the pointer (`addiu $v1, $v0, 0x64; lw $a0, 0x64($v0); lw $a1,
  4($v1)`), into ordinary pseudos (`$v0`, `$a0`...);
- three locals read off the struct (`int x = mt->t[0]; ...`) load all three
  at their offsets into ordinary pseudos (`$v1`, `$a3`, `$t0` around a
  call's arguments).
chunk_32's `CModuleMr3::DrawBikes` (group D41) had struct assignments where the
original's loads are the inline's (172 to 131 aligned); chunk_30's
`CModuleMr3::CameraFollow` had the inline where the original reads the matrix's
translation word by word (`lw $t0, 0x1C($v0)`, 257 to 238): a pseudo in
`$t0` there is also what moves every reload register of the function up
by one, as in "Reload registers shifted by one" below.

**A saved register the original saves and never uses: a block move's
fourth scratch.** An inline struct copy (`movstrsi_internal`) clobbers
four scratch registers, which reload picks per copy; a copy of three words
or fewer uses only some of them, but the others are still clobbered and so
count as used. When a value is live across the copy in the first free
temporary (`$t4`), reload takes `$t5`-`$t7` and a saved register for the
fourth, which the prologue then saves (8 more bytes of frame) with no
instruction using it. The copies' temporaries starting at `$t5` and a
phantom `$s5` together mean a value the original keeps in `$t4` across a
block move. chunk_46's `ReplayPath::Record`: the time sums read before the
frame's copies (`e = o->m_E8 - o->m_E4` in a `do { } while (0)`, `old =
o->m_E0`), so `old` is live across the angle's `lwl`/`lwr` copy, gave
the original's frame and `$s5` (47 to 10 aligned, group D23b;
`gccdump.greg` shows the clobbers). It matched (group D23c) with the
sums back after the copies, in no `do`, and `old` pinned to the
original's `$t4` (`register int old asm("$12")`): the pin alone keeps it
live across the move in `$t4`, the sums' loads stay above the move (the
move's BLKmode store is an anti-dependence for them) and the stores
after it. As a pseudo, `old` (3 refs, the shortest life of the block's
longer values) outranked the histories' six words in local-alloc and took
`$v1`, the words shifted a register and the `E8` value took `$t4`; the
stores came out in the source's order once `o->m_DC = old;` came first.

A block copy into a global whose destination address the original takes
first (its `lui` in the test's delay slot, the destination in the lower
register of the copy loop) goes through a pointer to the destination taken
before the copy: `Set38 *d = &gP1DigitalHandlers; *d = pick->m_08;` (chunk_38's
`CModuleMr3::ApplyOptions`). Assigned directly, GCC took the source's address first and
the loop's two pointers came out swapped.

A struct assignment (`*d = *s`) copies a 12-byte vector with GCC's block
move: the source's address in a register, the words through other
registers than the original's. The sound engine's copies load the three
words into locals and store them, which an inline function gives:
`CopyVector(dst, src)` in `include/langimg/sound.h` (`SndListenerPlace`,
`SndEmitterPlace`). libgte's `copyVector` macro shape and field-by-field
assignments were further off.

A struct copy is a block move to CSE: it forgets every memory value, so
a copy of the same vector just after reads it again. When the original's
second copy stores the registers the first loaded (`r = s3` and the
position's copy, chunk_50's `CanimMove::Curve`), copy through three ints
(`VecCopyL50(&r, &s3)`). The block move's temporaries are also pseudos
global alloc can give saved registers: the same function's
`pb = *nb->m_pos;` took `$s1`, `$s2` and `$t8` and pushed `a0` out of
`$fp`; read into three ints and stored, it took `$a0`, `$v1` and `$t0`
(54 aligned to a match, group D22). And addresses of locals the original
keeps across calls (spilled to the frame or in a saved register) are
pointer locals passed to the calls, in the order the original sets them:
`Vector3 *p1 = &s1; Vector3 *p3 = &s3; Vector3 *p2 = &s2;` (162 to 37).

A 2-aligned struct copied with `lw`/`sw` can also be copied through a
cast to a struct of three `int`s, when nothing else about the struct
says it held one (`Words3`, chunk_45's `ReplayInput::Read`).

A 12-byte string copied from the data matched as a `memcpy` from the
string's symbol (chunk_29's `Track::PictureFileName`, `"Data\Final\"`): GCC's
block move keeps both addresses in registers when they're symbols. The
buffer had to be a scalar (`extern char gTextWork;`) with its address
taken into a local before the copy, the `memcpy` naming the symbol.

A vector copied with its first load folded and the next two through an
address register (`lw 0x64($v1)`, then `addiu $v0, $v1, 0x64; lw
0x4($v0)`) is an inline that reads all three fields before storing them,
called with the fields' addresses: `VecCopyL(&d->v, &s->v)` (chunk_41's
`MotoBase::CopyColl`, chunk_31's `RaceEntry::SetPath` and `Race::MakeBike`; chunk_32's
`RaceEntry::PassCheckpoint` stores each field as it reads it). Struct
assignment, `memcpy` and pointer locals fold every offset. When the
stores go through a matrix's address with the translation's offset
(`sw 0x14($a1)`), the inline takes the matrix (`SetTrans(&m, &p->v)`,
chunk_31's `CModuleMr3::ViewFrustum`).

A matrix copied in groups of words (three, two, then three: loads, then
stores) through an inline takes a variable per word. With three variables
reused for the eight words, GCC gave the words, and the source and
destination pointers, each other's registers (chunk_09's `CobjetMotoHumain::Place`,
26 off to matching with only the inline changed; chunk_43's `MatCopy43`).
When an inline helper's caller is off by registers only, try the helper's
body before the caller's.

Short string copies whose source is a string in the data (`" Laps"`,
`" Lap"`, chunk_56's `RacePanel::Setup`) are likely `strcpy`s of literals,
turned into block moves: the address goes through `$v0` into a saved
register. A `memcpy` from the data's symbol (declared `short`, for the
alignment) gets the right loads and stores, but its address loaded
whole; the literals themselves would be the chunk's own data, which the
build doesn't place yet. Two functions stay parked on it.

An `int` field stored into a `short` can be loaded with `lhu`: GCC
narrows the load (chunk_65's `Screen::GetRect`). An `lhu` doesn't by itself
mean a `short` field. The other way round, a `short` field masked into a
byte (`a->m_clutAdd = r->m_08 & 7;`) is narrowed to an `lbu`; where the
original reads the halfword, read it into a `u16` local first (`u16 k =
r->m_08; a->m_clutAdd = k & 7;`, chunk_17's `Cockpit::Draw`). A cast in
the expression (`(u16)r->m_08 & 7`, `(int)`) still narrows.
The narrowing reaches the other operand too: `b->m_0C += table[lap];`
with `m_0C` a `u16` and the table `int` reads the element with `lhu`
(only its low half reaches the store). Where the original loads it
whole (`lw`), read it into an `int` local first (`int t = table[lap];
b->m_0C += t;`): chunk_34's `CModuleMr3::RaceOver` (group D14).

A local array initialised by a loop counting down to -1 (`addiu $v1,
$zero, 0xFF` ... `addiu $v1, $v1, -1; bne $v1, -1`), with more empty
countdown loops before each return, is an array of a class with a
constructor and an empty destructor: GCC emits the destructor loops even
though they do nothing (chunk_67's `ScriptEval`, `Ent67 ents[256]`).
Locals declared before the array keep their place in the frame.

A function that only stores `$a1`-`$a3` to `4`-`0xC($sp)`, the last in
the `jr`'s delay slot, is an empty function taking a 12-byte struct by
value after a pointer (chunk_41's `MotoBase::Bounce(Obj41 *o, Vec41 v) {}`):
the struct's registers go to its stack home as ordinary insns. A varargs
function saves `$a0` too, in its prologue, with a `nop` in the slot.

A record copied partly at offsets from its owner (`sw $v1, 0x1DF8($a0)`)
and partly through its own address (`addiu $a0, $a0, 0x1DF8` then
`sh $v1, 0x8($a0)`) is two pieces of source: fields assigned through the
owner (`run->m_1DF8.m_00 = ...`) and an inline taking the record's address
for the rest (chunk_38's `CModuleMr3::ReplayRestore`, `CopyRacerGrid`).

A 32-byte matrix copied 3, 2 and 3 words at a time through `$a0`-`$a2`
(each group's loads before its stores) is word locals in three blocks
(chunk_37's `MatCopyGrouped`); a struct assignment is GCC's block move, 4 and 4
words through `$t2`-`$t5`.

A 12-byte struct assignment between locals is a block move too, and it
takes three spill registers: GCC's reload then rotates through `$t6`-`$t9`
for every spilled pseudo of the function. An original that reloads all
its spills through `$t6` alone has no block move left; copy field by
field (`VecCopyL`) and every reload moves to `$t6` (chunk_31's
`CamCollider::ProbeFloor`, 20 spill slots). The same function's copies of vectors
whose loads go to `$v0`-`$a3` are inlines, those through `$t2`-`$t5`
plain assignments: chunk_38's `RaceEntry::Bump` has both, and matched with
each written as the original's registers say.

An array of objects whose class has a constructor and a destructor on
the stack gives GCC's loops: the constructor called counting down to -1,
the destructor (with 2) from the end down: chunk_31's `CamCollider::ProbeFloor`,
an array of `CollPos`, whose constructor and destructor are real
(collision.h). Before they were, a stand-in class took the constructor's
name by an asm label, but a destructor with one is dropped from the cleanup
loop by GCC 2.91, so it kept its own mangled name and a `SECOND_NAME` gave
that name the function's address.

A test of a constant (`addiu $t6, $zero, 1; beqz $t6`) in the middle of
a function is a local set to it once and never changed: CSE doesn't fold
it across the loop before, and reload rematerialises the constant into
its spill register (`one = 1; ... if (one)`, chunk_31's `CamCollider::ProbeFloor`).

Saved registers holding stack addresses through a loop, in a given
prologue order, can be pointer locals set before the loop rather than
addresses the loop pass hoisted: hoisted ones are placed after the
loop's other invariants, in the order the loop first uses them, and a
pointer set inside the loop isn't hoisted at all. chunk_42's
`MotoAi::Speeds` keeps `&a`, `&c`, `&b` in `$s5`, `$s7`, `$s4` and 2 in
`$s6`, set in the prologue in that order before `own`: `int two = 2;
Owner42 *own = m->m_54; Vec42 *pa = &a, *pc = &c, *pb = &b;` (with the
vectors at function level) gave the frame, the registers and the order;
`own` read after the pointers lost its register to them.

A pointer to a local set just where the original computes the address
moves that address's set without changing its uses: chunk_41's
`MotoBase::Avoid` builds `&u` right after a struct copy into another
vector and `&x` before the call ahead of its first use, and `pu = &u;`
and `px = &x;` written there (each used for one or two of the calls)
took it from 17 off to 3. Written `&u` at each call, GCC's CSE picks the
place.

An address an inline function's caller keeps, taken inside the inline
after its first call: chunk_31's `RaceEntry::Box` uses a matrix's
translation address after a turn (`VecRotate`, then
`VecAdd(w, &r->t)`), and the original takes it after the first
call. Set before the inline, the pointer's `addiu` went into the call's
delay slot; passed to the inline by address and set there (`*tr =
&r->t;` between the calls), it matched.

A global table's address loaded whole into a loop's register (`lui $fp,
%hi(D_800C66ED); addiu $fp, $fp, %lo(D_800C66ED)`, the high part in the
same register) is a pseudo that got no register and was rematerialised
by reload: a pointer local set to the table once and used across the
function's loops. With the array indexed directly, the address went
through a temporary (`lui $v1; addiu $fp, $v1`). One pointer per column
of a 3-byte table (`px = gCamProbeOffsets; py = D_800C66ED; pz = D_800C66EE;`)
came closest; with one pointer, CSE made the others `px + 1` (chunk_31's
`CamCollider::ProbeFloor`).

### Types

- **An `andi 0xFF` before a compare of a byte already read with `lbu`: an
  `int` local compared as a `u8`.** chunk_31's `Race::SortPlaces` reads a
  bike's mode with `lbu`, tests `(u8)(m - 1) < 2`, and on the other path
  masks the mode again (`andi $v0, $v1, 0xFF`) before comparing it with
  3, 4 and 1. A `u8 m` compares the register directly; `int m =
  k->m_01;` with `(u8)m == 3` (and `(u8)m == 4 || (u8)m == 1`) gives the
  mask (84 to 80 aligned, group D23).
- **Extended only where it's used: an `int` with a `(short)` cast.** A
  `short` local is kept sign-extended in its register, so each assignment
  of a sum to it is followed by `sll`/`sra 16`. When the original adds
  and compares the value unextended and has the `sll`/`sra` only at a
  later use, the local is an `int` and the use casts it: chunk_57's
  `RaceGap::Draw` has `int w` and `XY57(left + (short)w, top)` (50 to 44
  aligned).
- **A signed bitfield compared through a cast.** `b->m_kind == 1` on an
  `int m_kind : 5` (at bit 1) is folded into a masked compare (`andi
  0x3E` with 2); the original extracts the field (`sll 26`, `sra 27`)
  and compares with 1. `(short)b->m_kind == 1` keeps the extraction
  (chunk_24's `CModuleGameMenu::FillEndRace`; `(int)` is stripped and doesn't).
- **A bitfield read back with a cast.** chunk_31's `Race::SetupSeats` sets
  a 5-bit mode and then a flag from it, in one word stored once: a local
  bitfield struct, read, set and stored (`f = *(Bits31 *)&b->m_00;
  f.m_mode = v; f.m_live = (u32)f.m_mode != 0; *(Bits31 *)&b->m_00 =
  f;`). With `f.m_mode != 0` GCC tested the value it had just put in
  (`sltu` on the shifted `v`); the `(u32)` makes it read the field back
  (`sll 26`, `sra 27`, `sltu`) as the original. With shifts and masks on
  an `int` it branched instead of `sltu`.
- **A global re-read after stores through a pointer: a struct's field.**
  GCC 2's alias analysis assumes a store through a struct pointer (a
  varying address in a struct) can't change a plain scalar global, so it
  keeps a global's value across such stores. chunk_26's `CModuleMenu::ShowRaceResult`
  stores `gRaceVarBonus` into a struct through a pointer, then two more
  fields, and the original reads `gRaceVarBonus` again for its next test:
  in its source the global was a field of a struct. A one-field struct
  view of the address for the test (`extern IntWord D_800D5F0C_s
  asm("gRaceVarBonus");`) gives the reload; an array view doesn't.
- **The other way round: a global kept across stores it should be read
  again after.** A store through `p[2]` (a pointer and an index, or `*(p +
  2)`) is marked as in a struct too, so GCC keeps a global it read before
  it (`/s` on the `mem` in an `-ds` dump); `p[0]` folds to `*p`, a plain
  scalar store, which makes it read the global again. chunk_68's
  `MenuCurveDraw` stores a packet's tag as `r[2]` after setting
  `gPacketNext`, and the original reads `gPacketNext` again for the link:
  through a pointer variable (`u32 *t = r + 2; *t = 0x03000000;`) the
  store is a plain one and GCC reloads it too (81 to 73 off). An `ADD_PRIM`
  of the global passes it as a `mem` operand, so even a local copy taken
  just before (`p = gPacketNext; ADD_PRIM(ot, p);`) doesn't change this:
  it's the store that decides.
- **A global pointer read at each statement isn't reloaded.** chunk_27's `CModuleMenu::Start` stores four fields through
  `gWorldPage` with the global named in each statement: GCC loads it once
  and copies the register where it needs it free (`addu $a0, $a1, $zero`
  before a store and before the call's `$a1` argument), as the original
  does. Through a local `Snd27 *s = gWorldPage;` the copies went and every
  register after them moved (497 to 118 off). The same function's loop
  stores into arrays through the global, and there it is reloaded at each
  statement, as an array element may be the global.

- **A bit cleared in a field or in the word: the `and`'s operand order.**
  `x &= ~2` on the word gives `addiu $v1, $zero, -3; and $v0, $v0, $v1`
  (the value first). The same bit cleared in a wider bitfield
  (`m_flags : 11`, `m_flags &= ~2`) gives the mask first: `ori $v1, $s2,
  0x7FD; and $v1, $v1, $v0` when `-0x800` is in a register from an
  earlier field operation, `addiu $v1, $zero, -3; and $v1, $v1, $v0`
  when it isn't (GCC folds the mask whole). chunk_24's `CModuleGameMenu::FillResultPages`
  has both: the order of the `and`'s operands tells which was written.
  Its two forms also cross-jump differently: the field's clear and a
  field's set (`|= 2`) in an `if`/`else` share their store, as the
  original's; the word's clear in the `else` took `$v0` and kept its own.
- **A comparison of a bitfield with a constant through a local.** `if
  (b->m_kind == 1)` on a signed 5-bit field at bit 1 is compared masked
  (`andi $v0, $v0, 0x3E; bne $v0, 2`); the original's `sll 26; sra 27;
  bne 1` is the field's value read into a local first (`int kind =
  b->m_kind; if (kind == 1)`; a `switch` gives the same). A bit tested as
  `srl 6; andi 1` instead of `andi 0x40` is `(w >> 6) & 1` on the word
  (chunk_24's `CModuleGameMenu::FillResultPages`). The same for a signed 1-bit field tested
  for zero: `int on = o->m_00a; if (!on)` keeps the original's `andi 1;
  negu; beqz`, where `!o->m_00a` is only the `andi` (chunk_33's
  `CModuleMr3::DrawSlipstream`).
- **A flag tested with `sll` and `bgez`: a signed 1-bit field compared
  with 0.** chunk_26's `ModuleRunner::Frame` tests bits 1 to 4 of a flags word
  by shifting each to the sign (`sll 29; bgez`). With `int m_b2 : 1`
  fields, `if (x->m_f.m_b2 < 0)` gives that; `if (x->m_f.m_b2)` gives
  `andi`/`beqz`. Bit 0 is `andi 1; negu; beqz`: the same field read into
  a local first (`b = x->m_f.m_b0; if (b)`).
- **`char` is unsigned here; a `lb` means `s8`.** chunk_74's `strupr`,
  `strlwr` and `sprintf` test each character with `lb`: the strings are
  `s8 *`. Declared `char *`, GCC loads with `lbu`.
- **An `lb` before an `& 7`.** GCC loads an `s8` it only masks with
  `lbu` (the sign doesn't reach the low bits); the original's `lb` then
  `andi 7` is the byte read into an `int` local first (`int s = g[4]; ...
  t[s & 7]`; chunk_38's `CModuleMr3::RaceEntryStep`).
- **Masks that store twice.** chunk_74's `Timer::Timer` clears a word's
  low 30 bits and then sets bit 30, storing after each: `w &= 0xC0000000;
  ...; w |= 0x40000000;` (GCC 2.x keeps the dead first store). The same
  two writes as bitfields became one constant store.
- **`sltiu` for a "not": an inline returning `x == 0`.** chunk_46's
  `SceneSoundVoice::Start` computes `(!(f & 4) << 11) | 0x56` without a branch
  (`andi`, `sltiu 1`, `sll 11`, `ori`); GCC branched between 0x56 and
  0x856 for every spelling in place, and an inline `Not46(int x) { return
  x == 0; }` gave the `sltiu`.
- **`xori` and `bnez`: a comparison as a value.** `if (x == 8)` gives
  `li` and `bne`; the original's `xori $v0, $v0, 8; bnez` is the
  comparison computed as a value first, in a local or returned by an
  inline function (chunk_27's `CModuleMr3::EndRace`).
- **A bitfield word stored twice.** chunk_59's `Mr3Static::Mr3Static` stores
  its bitfield word after setting a 12-bit field and again after clearing
  the next two. Written together, GCC merged them into one store; with
  the 12-bit field set first and three other fields stored between, the
  two stores stayed apart.
- **A bitfield word stored three times: other fields' stores between.**
  chunk_24's `GameMenuKeys::Add` fills an entry and stores its packed word
  after the first three bitfields, after the fourth and at the end. GCC
  drops a word's store when the next bitfield's store follows it; a
  store to another field between keeps it. The entry's plain fields
  written at those places (`m_00`, three bitfields, `m_04 = b`, the flag
  from `b`, `m_0C = c`, the last three) gave the original's three
  stores; a script trying the plain stores at every place found it.
- **A bitfield flipped in a word read earlier: the word in a local.**
  When the original negates a bitfield (`and` of the word with `-0x10`,
  `sll`/`sra` 28 of it, `negu`, `or`) straight from the register it
  loaded the word into at the top, but GCC's `o->f.m_a = -o->f.m_a;`
  copies that word into another register first (an `addu $v0, $a1` in
  the delay slot of each branch to the store), the word was read into a
  variable at the top and the store is that variable with the field
  replaced: `int w = o->m_0C; ... o->m_0C = (w & ~0xF) | (-o->f.m_a &
  0xF);`. CSE turns the bitfield store's own load into a copy of the
  first one (a new pseudo, local to the store's block, which local alloc
  gives another register); through `w` the store uses the first pseudo.
  The field read stays a bitfield read (with `w << 28 >> 28` CSE reuses
  the top's shift). chunk_49b's `CanimBase::NextKey`, 4 off to matching.
- **Two masks applied one after the other: bitfields.** chunk_70's
  `MenuStartHandle` sets a word with `and 0xFFF0FFFF; and 0xFFCFFFFF; or
  0x100000`. Written with masks, GCC folds the two `and`s; as bitfields
  (`m_state : 4` at bit 16, `m_mode : 2` at bit 20), each assignment keeps
  its own. An anonymous union with the word keeps the other functions'
  `int` uses as they were.
- **A union member's load can be scheduled late.** chunk_65's
  `Backdrop::DrawTris` reads a face's third index from a `u16` in an anonymous
  union (`f->m_04`). GCC put that load after the first scratchpad store,
  and the original has it right after the first word's `lw`, in its delay
  slot. Read through a cast of the union's other member (`*(u16
  *)&f->m_04w`), the load moved up: 39 off to 13 (it matched after two
  more changes, the first word shifted in place and the clip flags read
  into locals before the `&`). When a field in a union loads later than
  the original's, try the cast. It didn't help `RenderVertex::MidVertex`'s `short`
  halves of a word.
- **Flags cleared one `and` at a time.** chunk_32's `CModuleMr3::DrawViewText`
  clears a short's flags with an `and` per bit (`-2` then `-3`) and sets
  them with one `ori`: read into an `int` (`lh`), `f &= ~1; f &= ~2;`
  kept the two `and`s. As bitfields GCC merged the clears into one
  `andi`; in a `short` local the last clear went through `sll`/`sra`.
  When the original clears them in one expression (one `lw`, four `and`s
  with `-2`, `-3`, `-5`, `-9`, one `sw`), the masks come from an inline:
  `f & ~Bit(0) & ~Bit(1) & ~Bit(2) & ~Bit(3)` with `static inline int
  Bit(int n) { return 1 << n; }` keeps the four `and`s, where `f & ~1 &
  ~2 & ~4 & ~8` folds to one mask (chunk_24's `CModuleGameMenu::Frame`, its
  scene's reset written three times).
- **Narrow parameters are extended by the callee.** A `char` or `short`
  parameter gets an `sll`/`sra` (or `andi`) at the start of the function;
  if the original has none, the parameter is an `int`, even when only its
  low byte is used (`Dir::SetGroupVolume`, `SndEngine::Start`, `SndNote::ChainLength`).

- **`s8` where the original loads with `lb`.** Plain `char` is unsigned
  in these builds (see above), so a status array read with `lb` is
  `s8 status[24]` (`Voice::Status`; the libspu call takes `char *`).
- **A branchless `abs`.** `abs()` compiles to `bgez`/`negu`; the sound
  engine's `|x|` is `sra`, `xor`, `subu`: `ABS(x)` in
  `include/langimg/sound.h`, `((x) ^ ((x) >> 31)) - ((x) >> 31)`
  (`SlotVoice::Start`).
- **`abs()` against a macro.** GCC's builtin `abs(x)` branches on `x`
  itself (`bgez x`, `negu` in the delay slot); a macro `IABS(x)` copies
  `x` to a temporary first. chunk_12's `CobjetMotoHumain::TurnMove` needed `abs()`.
  So does `if (x < 0) x = -x;` on a call's result: GCC copies the result
  out of `$v0` and negates the copy, where `abs(call(...))` negates `$v0`
  in place. A function off by one instruction from there on wants the
  builtin (chunk_12's `CobjetMotoHumain::Slipstream` matched with it; chunk_05's
  `Track::LinkRing` went from 111 to 60 off).
- **`abs()` is one insn, a branch isn't.** MIPS's `abssi2` pattern holds
  the `bgez`/`negu` in its template, so the block goes on across it and
  the scheduler moves what follows above it: chunk_08's `RiderState::AnimFromInput`
  loads the `/ 24`'s constant (`lui`/`ori`) before the speed's
  `abs`, which `if (k < 0) k = -k;` (a real branch) can't give (17 to 11
  aligned). An original that hoists work above a `bgez`/`negu` pair
  wants the builtin.
  On a bit-field the same holds: `int n = abs(o->f.m_a);` gives the
  original's `sra $a0`, `bgez $a0`, `addu $s0, $a0` (delay), `negu $s0,
  $s0`, with the field's value left in `$a0` for later reads of the field;
  `n = o->f.m_a; if (n < 0) n = -n;` puts the field in `n`'s register and
  copies it (chunk_49b's `CanimBase::NextKey`, 9 off to 4).
- **Bitfields as the original reads them.** A signed bitfield compared
  with -1 is a mask test (`(x & 0xFFF000) == 0xFFF000`), and one read as a
  value is `sll`/`sra` (`SeqEntry`, `Seq::Start`). Tested in place
  (`if (s->m_state)`) GCC makes it an `andi`; read into a local first
  (`int st = s->m_state; if (st)`) it extracts with shifts and tests that,
  as the original does (`SeqSet::Step`, `Seq::Step`;
  `Cobjet::ApplyAnim` still has the shifts written by hand).
- **Signed compares need signed types.** `slti` vs `sltiu`: the movie
  loop's frame counter is compared as `(int)gMovieFrame > 60`.
- **A struct for data read from a file.** The movie loop reads the DPS
  header through a `DPSHEADER *` (`hdr->width`), which the original keeps
  in a register; as an array of halfwords it didn't.

- **Two bitfield tests merged.** chunk_33's `CModuleMr3::CountEntries` counts the
  bikes with bit 6 set and a signed 5-bit field (bits 1-5) equal to 1.
  As bitfields, GCC merged the two tests into one masked compare (`andi
  0x7E`, `== 0x42`) and, tested apart, compared the field as `andi 0x3E`;
  the original extracts each (`srl`/`andi`, `sll`/`sra`). Written as
  shifts, `(x >> 6) & 1` and `(int)(x << 26) >> 27 == 1`, it matched.
- **`&= 1` on an `int` flag.** chunk_33's `CModuleMr3::MarkCells` masks a 0-or-1
  flag with `andi 1` before clearing it: `int test; ... test &= 1;`
  matched, a `bool` didn't.
- **Bitfields for a global's bits.** `x &= ~2` and a bitfield store
  `x.m_b1 = 0` give the same instructions scheduled differently
  (`ReplayInput::Rewind`); packing values with bitfield stores (`ReplayEvent::Set`)
  likewise.

- **A copy loop over a pointer stepped down.** Where the original shifts
  entries of 12-byte items with a field pointer each (eight
  strength-reduced pointers stepped together), write the loop through a
  pointer, `E71 *q = &g->m_e[j]; ...; q->f = q[-1].f; q--`; indexed
  directly (`g->m_e[j].f = g->m_e[j - 1].f`), GCC expands the multiply by
  12 into shifts each time (chunk_71's `RecordTable::Insert`).
- **Two stack points as one array.** Two 4-byte locals whose addresses go
  to calls sit 8 bytes apart (each is 8-aligned); at 0x10 and 0x14 they
  are one `Pt71 pt[2]`. Declare the pointers to them in late blocks, the
  first before the first call (chunk_71's `MenuWorldEndDraw`).
- **A second pointer to a buffer for one more saved register.** When the
  original keeps a parameter twice (one register for the stores, another
  for a later struct copy), reach the second use through a typed pointer
  made from it (`Head73 *h = (Head73 *)hdr; h->m_60 = *src;`): chunk_73's
  `Card::FileSave`, with a rounding written in two steps (`blocks *=
  0x2000; hdr[3] = blocks / 0x2000;`) for the original's order.
- **A reset test written first.** When the original falls through to a
  one-store branch and jumps to the work, write the test inverted with
  the store in the `if` (`if ((u32)r >= 2 && r != 0x12) s = 0; else
  {...}`): chunk_70's `CardTask::LoadUpdate`, 7 off to 3, then 0 once a callee
  returned `int`.

## Calls and declarations

- **One call after an `if`, where the original jumps into the other arm's
  call: a call in each arm.** When one arm of an `if` ends with a `j`
  into the middle of the other arm (its last operation in the jump's
  slot) and the shared part holds a call, the source called it in both
  arms with the same tail (`f(t, (a - y) << 16)` and `f(t, (b - y) <<
  16)`): cross-jumping merged the identical insns. Written with a local
  set in the arms and one call after, the value is a global pseudo live
  across the join, which takes another register, and the arguments' copies
  come out after it. chunk_59's `ScreenList::SetLayout` (group D17, 26 to 9
  aligned; the original loads straight into `$a1` and copies `t` into
  `$a0` in that load's delay slot, in each arm).
- **An inline's arguments come first; an expression's operands in its
  order.** A small inline (`Lerp50(a, b, t)`, `b + (a - b) * t / 0x10000`)
  evaluates its arguments before its body, so the stored value is ready
  before the store's address, and the first argument's address comes
  first. When the original loads the second operand's address first and
  the store's base before the division ends, the expression was written
  out at the use (`p[j] = b[j] + (a[j] - b[j]) * t / 0x10000;`). In a loop
  the order of first use also sets the order of the loop's stepped
  pointers, and with it their registers (chunk_50's `CanimSide::BlendPrims`, 58
  to 8 aligned, then matched with `b` declared and stepped first).
- **Arguments set in the other order: the first one a variable.** GCC
  computes call arguments into their registers in order, so the first
  argument's register is set while the values the second still needs are
  live, and those can't stay in that register. When the original computes
  the second argument first and the first one last (in the call's delay
  slot), with the variable it comes from still in that register, the first
  argument was a variable updated in place before the call. chunk_67's
  `MathShlDiv` passes `(a << s, a >> (32 - s), b)`: written so, GCC
  copied `a` out of `$a0` (16 off); `hi = (u32)a >> (32 - s); a <<= s;
  r = MathDiv64(a, hi, b);` matches.
- **Check each argument at a call against the original.** A register
  that differs at a call can be a wrong argument, not an allocation
  problem: it changes how often a variable is used, so its priority, so
  which variables get the saved registers. chunk_19's `Widget::ControlsPress`
  (34 off) looked like a constant 1 that wouldn't stay in a saved
  register; the original's recursive call passes the group it steps into
  as the third argument (`$a2` built from the group's address, where GCC
  copied the parameter), not the parameter it was given. With that, the
  parameter went to the stack and 1 got the saved register, as in the
  original.
- **Declarations matter, not only code.** The boot executable was built
  against declarations where `free()`, `DecDCToutCallback()` and the heap
  allocator return `int`. With `void` (or pointer) returns, the registers
  right after the call come out differently, even when the result isn't
  used. When a register differs right after a call, try an `int` return
  on the callee first.
  chunk_38's `CModuleMr3::ReplayCheck` matched once `ReplayInput::CheckParity` was declared
  with chunk_45's `int` return, not `void`, and chunk_24's
  `CModuleGameMenu::ShowResults` once `ScenePage::WidgetTextSelect` was declared with chunk_20's `int`
  (a register two instructions before the call; the permuter's find). The callee's own definition
  also gives its parameters: `ReplayInput::SetControls` and `MotorConfig::ApplySetup` take a
  third argument, which explained registers the original kept free
  (`CModuleMr3::RecordControls` passes its own `$a1` and `$a2` on). chunk_32's
  `CModuleMr3::PlayerHudLayout` keeps its second argument in `$a3` from the start: it
  is the fourth argument of chunk_56's `HudLayoutList::Find`. chunk_35's
  `CModuleMr3::Collide` had the other bike's model in `$a3` where GCC put it in
  `$a2` (3 off): chunk_38's `RaceEntry::Bump` saves `$a3` on entry and reads
  a model through it, so the call passes the model itself as a fourth
  argument after its two vectors. A register that holds a value the call
  doesn't seem to need is worth checking against the callee's `.s`.
- **No return statement.** A function called for its result whose
  original leaves in `$v0` what its own callee returned, with no copy:
  its source had no `return` (GCC 2.9x accepts that in a non-void
  function). `SndWorldAddNote` (`short`, ends with the store of its
  callee's result) and the sound engine's `SndEmitterFacingVolume`, whose caller
  `SndEmitterFrame` reads the volume it computed. Written with `return n;`
  GCC copies the value to another register first.
- **`volatile` for state an interrupt changes.** Read again for every
  test, and its stores kept out of delay slots: the CD player's state
  (`CdDaWait`, whose first read and loop reads are separate) and
  `gCdDaEndedFlag` (`CdDaSetEnded`, the store before `jr` with a `nop` in
  the slot).
- **Another file's prototype.** A caller can extend arguments a way the
  callee's own declaration doesn't explain: `CdDaSetVolume` passes `short`s
  (`sll`/`sra` by 16) to `SndEngine::SetCdVolume`, which takes `s8`s. That file
  had another declaration; call through a cast to that type
  (`SET_CD_VOLUME` in the CD audio (cdaudio.cpp)).
- **A callee declared `void` that returns something.** `SndEmitterPlace`
  only matches with `VecShrTo` (a vector shift) declared `void`,
  although it returns its destination: with a pointer return the copy
  after the call gets other registers. The original's header declared it
  so; keep such a declaration where the caller needs it, with a comment.
  It shows before the call too: chunk_49's `Traffic::Collide` stores three
  words to the stack just before calling `VecSubTo` (`a - b`); with
  the vector's pointer returned, the last two took `$v0` and `$v1` where
  the original has `$a1` and `$v0`, and declared `void` it matched (4 off,
  a second permuter run found it after a first and every source change
  missed it).
  And the other way: chunk_26's `CModuleMenu::ShowRaceResult` needs `Scene::OpenPage`
  declared returning `int`, though nothing reads it: the constant stored
  after the call then goes in `$v1`, as in the original, `$v0` holding the
  result.
  Both again in this range: chunk_38's `RaceEntry::Bump` matched with
  `VecDivTo` declared `void` (the vector copied after it took `$v0`
  first, 4 off to 0), chunk_41's `MotoAi::Reset` with `CollPos::Move`
  declared `int` (a field's reload after it in `$v1`, 2 to 0).
  chunk_10's `CobjetMotoHumain::HitWall` (724 instructions) needed both
  `VecDivTo` and `VecSubTo` `void`: 16 off, registers only, to
  4 to 0, the copies after each call taking `$v0` first. The permuter
  found the first; on a function with many vector calls, run `ret`
  before the permuter. The sign can be a value computed before the
  call: a call's `v0` set is a register born there, so local alloc
  can't give `v0` to a value whose widened life reaches the call
  (`tools/localalloc_trace.py`). chunk_31's `CamCollider::ProbeFloor` stores a
  vector just before `VecSubTo`, the last word in `$v0` in the
  original; with `VecSubTo` returning its pointer that word's tried
  range ran into the call and it took `$a3`, pushing the word before it
  to `$t0`. Through a `void` alias it is `$v0`, `$a3` (8 to 4 aligned,
  group D9b). `tools/sweep.py ret` flips only the file's own prototypes,
  not a header's, so it missed this one.
  Group X2 tried a `void` alias for every header callee whose value a
  parked function drops: chunk_13's `CobjetMotoHumain::GroundContacts` went from 56 to
  23 aligned with `VecNegTo`, `VecDivTo`, `VecSubTo` and `VecAddTo` all
  through aliases (each alone 43 to 52), chunk_30's `CModuleMr3::CameraFollow` from
  291 to 273 with `VecAddTo` alone. On a function full of vector calls,
  try them all, then each.
  Virtual calls too: chunk_24's `CModuleGameMenu::Frame` calls four methods whose
  result it drops through a `void` function pointer (`VCALL1V`); through
  an `int` one the function pointer took `$v0` and the vtable `$v1`, the
  original the other way round (16 off to 0).
- **Arguments passed through.** A function that seems to take nothing may
  pass its own argument on: `SndEngine::Stop` calls `SoundSlot::Of` with
  `$a0` untouched, so it takes the handle and passes it. Written without
  parameters it can even match, and is wrong.
- **A varargs argument copied.** chunk_65's `BitStream::ReadVar` keeps its
  last named argument in its slot and a copy in a register: `int w = n;`
  then `w = va_arg(ap, int);`.
- **Variadic functions, PsyQ's way.** `lib/psyq/include/stdarg.h` is PsyQ's:
  `va_start` takes the address of the last named argument, which keeps
  the named arguments in their stack slots as the original does. GCC's own
  (`__builtin_next_arg`) didn't (`Cobjet::SetLods`).
- **A function may take more than its body uses.** `CName::Equals`
  matched with one parameter, but it passes `$a2` and `$a3` on to its
  callee untouched, and a caller sets both: its real signature has them
  (`Equals(const char *, int, int)`). Look at callers before settling a
  signature.
- **Defining a C++ symbol by hand.** A destructor whose class isn't
  written as a class is defined under its mangled name with an `asm`
  label on its declaration: `void CobjetLinkDtor49(Node49 *l, int f)
  asm("_._10CobjetLink");` (chunk_49; since written as the member
  `CobjetLink::~CobjetLink()`, which GCC builds the same, delete included).
- **Calling a C++ symbol by hand.** A constructor or destructor whose
  class has no name yet is called through an `asm`-labelled declaration,
  `extern void CobjetDtor(Cobjet *, int) asm("_._6Cobjet");` (chunk_03's
  subclasses), and a virtual call through the vtable entry
  (`{ short delta; short index; void (*func)(); }`, `DRAW_SET`).
- **A constructor's member arrays by hand.** chunk_27's `__10CModuleMr3`
  constructs its member arrays as GCC does, a count from `n - 1` down to
  -1: `k = n - 1; do { ctor(p); p++; } while (--k != -1);`, each loop
  with a counter of its own (one shared counter took a saved register).
- **`new T[n]` with an empty constructor.** After `__builtin_vec_new`,
  a loop that counts down to -1 and does nothing is GCC's construction
  of the elements when `T` has a constructor with an empty body
  (chunk_60's `IdTable::Alloc`, `T36() {}`). With a constructor that does
  something, the loop calls it on each element: `i = n - 1; if (i >= 0)
  do { ctor(p++); } while (--i != -1);` (chunk_44's `HudTextPool::Alloc`).
- **Inline constructors and destructors for calls by placeholder
  name.** chunk_59 calls `Screen::Delete` before each `__builtin_delete`
  of a tile, and runs a loop from the end of an array of tiles (the count
  from the cookie at -8) before `__builtin_vec_delete`. A `Tile59` with
  `~Tile59() { Screen::Delete(this); }` and a constructor calling
  `Screen::Init(this)`, both inline, gives plain `delete`, `delete[]`
  and `new Tile59` exactly; a member with an inline constructor of its
  own runs first, as the original's field stores do (`ScreenList::Free`,
  `ScreenList::NewScreen`).
- **`operator new` for a `new` without a constructor call.** chunk_56's
  `ModelMesh::Part` calls `__builtin_new` and passes the result to the
  constructor (`ModelCellsInit`, a `memset`): `ModelCellsInit(operator
  new(0x30))`. `new u8[0x30]` calls `__builtin_vec_new` instead, which
  `tools/try_func.py` doesn't see (below).
- **A virtual call through a `void` function.** When the result isn't
  used, a cast to a function returning `void` gives other registers than
  one returning `int` (chunk_45's `VCALLV`). It goes the other way too:
  chunk_33's `CModuleMr3::DrawShadows` calls a vtable entry declared returning a
  pointer, result unused, and loads the table into `$v1` and the
  function into `$v0` only when cast to one returning `int` (16 to 8
  off; `void` changed nothing). chunk_29's `Track::DrawRecords` calls ten
  methods of the drawing state, results unused: with the vtable entries
  declared returning `int` instead of `void`, each loads the table into
  `$v1` and the function into `$v0` as the original (48 to 10 aligned).
  The same drawing state's call in chunk_03 (`DRAW_SET`, entry 14) was
  the last 8 off of `CobjetText::DrawLetters`, and took `CobjetText::DrawItem` from 68 to
  60 aligned: when a vtable call has the table in `$v0` and the function
  in `$v1`, try the entry returning `int` first.
- **`$v1` where you have `$v0`, before any call: the callee returns
  something.** chunk_70's `MenuLoadOpen`, `CardTask::Reset` and
  `MenuLectureHandle` (and chunk_71's `MenuSaveOpen`) loaded a pointer into
  `$v1` and matched once a callee declared `void` was declared `int`:
  `Card::Init` and `Card::RequestCheck` end with a value in `$v0`,
  `CardTask::StartupUpdate` returns 0, and `Scene::SetPage` returns its second
  argument. Read the callee's last instructions; the permuter finds it too
  (it varies declarations' return types).
- **A library call's result returned.** `CardTask::Init` keeps `$v0` free
  after its `memcpy` and matches returning the copy's result: `r =
  memcpy(...); ...; return r;`.
- **And the other way: `void` where the callee returns something.**
  chunk_68's vector functions return their destination, but chunk_46's
  callers matched with them declared `void`.
- **A virtual call's arguments and result.** chunk_74's `Dxr::Run`
  makes two calls through the vtable: one passes only `this` (cast to a
  one-argument function) and both are declared returning `int`; with
  `void`, `$v0` and `$v1` swap.
- **The callee's result returned.** A function whose own arithmetic
  avoids `$v0` after a call returns that call's result
  (`ReplayInput::Record`).
- **C linkage for placeholder names.** A function in a `.cpp` chunk whose
  real name isn't known is declared `extern "C"` (`include/langimg/sound.h`),
  so its symbol is the plain `func_XXXXXXXX` the asm calls.
- **Calls through a pointer to member.** A call that tests a halfword
  index (`blez`), loads an 8-byte vtable entry and adds two `this`
  adjustments before a `jalr` is GCC 2.91.66's pointer-to-member call;
  written as one (`(a->*a->m_2C)(&m)`, the member declared `void
  (Anim17::*m_2C)(MATRIX *)`) it comes out in that shape. A member
  function can be named for its symbol with `__asm__` (`void Draw(MATRIX
  *m) __asm__("Anim::DrawKind1Lit");`), and `tab[1] = &Anim17::Draw;` gives the
  original's three stores (0, -1, the address). chunk_17's
  `Cockpit::Draw`.
  When the original sets the argument (`addiu $a1, $sp, 0x10`) before
  the index's `blez` and puts `this` in the `jalr`'s delay slot, pass a
  pointer local (`MATRIX *po = &out; (a->*a->m_2C)(po);`): with `&out`
  written in the call GCC loads it last, in the delay slot (chunk_38's
  `CModuleMr3::BikeDraw`). It can go the other way: chunk_17's `Cockpit::Draw` has
  `&out` in a pointer (`po`) earlier in the function, and with `&out`
  written in the call, `$a1` was set before the `blez` (the index then
  in `$a2`, the function in `$a3`). The original sets it in the
  `jalr`'s delay slot. A pointer local in a block of its own around the
  call (`{ MATRIX *pq = &out; (an->*an->m_draw)(pq); }`) gives that, with
  the original's `$a1`/`$a2` (36 to 27 aligned, group D9b). `po` itself,
  declared for the whole function, was much worse (83).
- **A lookup's result on the stack.** When a found pointer lives in a
  stack slot across the search, an inline taking its address (`Fn21 *h =
  0; FindFn21(t, name, &h);`, the inline storing `*out` and breaking)
  puts it there; chunk_21's `Scene::Press`.
- **A call wrapped in an inline for a temporary argument.** When the
  original passes a local's address to one call through a temporary
  (`addiu $a0, $sp, 0x20` then `addu $a1, $a0`) and only takes it into a
  saved register at a later use, the call is in a one-line inline
  (`static inline void RotateInPlace(Vector3 *v) { VecRotateGte(v, v); }`): the
  inline's parameter is a new value, apart from the later uses. chunk_07's
  `SkidMarks::Place` (15 off to 8).
- **Copies of one source loaded twice.** When the original copies the
  same vector twice with every load before every store (the second set
  of loads through its own pointer), the copies are inlines with locals
  (`VecCopy07(&e, &s->m_pos); VecCopy07(&g, &s->m_pos);`); struct
  assignments load and store by turns, and one set of locals is loaded
  once (chunk_07's `SkidMarks::Place`, 223 off to 57).

- **A library call declared `void` at some of its uses.** Whether a
  callee "returns" `$v0` changes what the next statements' pseudos get.
  chunk_27's `CModuleMenu::Start` calls `memset` twice per table entry: with
  both declared `void *`, a string's `%hi` after them took `$v1` (the
  original's `$v0`); with both `void`, the value stored after the first
  took `$v0` (the original's `$v1`). The whole entry through `memset` and
  the name's tail through `void Clear27(void *, int, unsigned) asm("memset")`
  gave both (77 to 57 off).

- **A spilled parameter reloaded early, or copied from a register past
  stores: declare it `const`.** A parameter declared `T *const p` (as a
  method's `this` is) gets an unchanging stack slot (`RTX_UNCHANGING_P`,
  function.c's `assign_parms`), and alias.c's `anti_dependence` says no
  store conflicts with an unchanging read. When the pseudo is spilled to
  its home slot, sched2 can then lift its reloads above stores through
  pointers, and post-reload CSE (`reload_cse_regs`) keeps knowing that a
  register reloaded earlier still holds it, so a later use copies that
  register (`addu $a0, $t2, $zero`) instead of loading again. The sign: the
  original's reloads of an argument sit above a field's store where ours
  sit below it, or it passes a register where ours reloads from the slot.
  chunk_05's `TrackPlaceBike` (13 aligned, 717 instructions for 715, to a
  match with `Track *const t`, group D11b). A copy of the parameter in a
  local doesn't do it: CSE folds the copy back into the parameter.

- **Arguments read into locals in the order GCC evaluates them.** GCC
  evaluates a call's arguments last to first; when the original loads
  them in another order (the third before the fourth, both before the
  first), read them into locals first in its order, the last argument
  first if it is too: chunk_34's `CModuleMr3::RaceOver` loads `b->m_43`,
  `b->m_4C`, `b->m_08`, then the table for `RecordTable::Insert(table,
  t, name, a, c)`. With `int c = b->m_43; char *nm = b->m_4C; int a =
  b->m_08;` before the call, `b` dies at the third load and takes the
  first argument's `$a0`, as the original's (26 to 18 aligned, group
  D34). Read in the call, `b` died into `$a2` and took it.

## Register allocation

What's left once the instructions are right is usually register choice.

**A call that returns a value nobody reads still sets `$v0`.** Declared
returning a pointer (`Vector3 *VecAddTo(...)`), a call's RTL is `(set
(reg v0) (call ...))`, so `$v0` is born at the call even when the result
is dropped. With sched2 on, local alloc tries each quantity over a
lifetime stretched by one insn each way, so a value that dies just
before the call can't have `$v0`. chunk_43's `MotoAi::Ground` (group
D88): the copy before `VecAddTo` kept its pointer in `$v1` (the
original's `$v0`), and the next copy's values each moved one register up.
A local alias declared `void` (`void VecAddTo43(Vector3 *, Vector3 *,
Vector3 *) asm("VecAddTo");`, as chunk_28's `func_800499DC_3`) gave the
original's registers, 21 aligned to 8.

**A set sched1 sinks to the end of its block: an empty asm after the
next call.** A pseudo set to a constant with nothing after it in its
block depending on it is placed as late as its block allows, and its
life (and so its priority and register) shrinks with it. chunk_43's
`MotoAi::Ground`: the first wheel's `cell = 0`, in the original in the
delay slot of the turn's last `VecAdd` and so live across the next
block's use of `&m->m_64` (`$s2`), went past that use, and took `$s2`.
`cell = 0; VecAdd(...); DELAY_SLOT_BARRIER();` keeps it above the call,
and reorg still takes it for the call's slot (the barrier only stops
reorg looking past it, after the call).

**An asm's temporaries one register up: give it an unused output.**
Local alloc hands an asm's early-clobber outputs the lowest registers
free at the asm. When the original's are one up (the `lwl`/`sll` link's
`$a2`/`$a0` for our `$a0`/`$v1`), add a third `"=&r"` output that the
template never names: it takes the skipped register and emits nothing.
chunk_58's `StartLights::Draw` (group D52): `ADD_PRIM58` at two of its
links, 22 to 10 aligned, then matched. Try it per link: the others were
worse with it.

**A variable per `switch` case, when the original spills it in one.**
One local used in several cases is one pseudo across all of them, and its
references and life add up, so global alloc ranks it high and gives it a
saved register. The original keeping it on the stack in one case means
that case had a variable of its own. chunk_59's `ScreenList::SetLayout`:
`first`, `rowfirst` and `prev` declared in each case's block instead of
once at the top, 107 to 50 aligned, mode 1's `first` on the stack at
0x28 as in the original.
The same holds for `if`/`else` arms: chunk_68's `MenuConfigurationShow` read a
layout into one `l` in two arms (`l->m_08[k]` in one, `l->m_44[k]` in
the other), one pseudo in `$t3` in both; the original's first arm keeps
`l + 8` in `$a0` and the second `l` in `$t1`. `Layout68 *l = ...;`
declared in each arm, with the first arm's store out of its `do { }
while (0)`, gave every register of both arms (48 to 12 aligned, group
D20e).

**A result put back in the variable it came from.** When the original
computes a product into a scratch register and shifts it into a saved
one (`mflo $v0; srl $s0, $v0, 7`) where the build multiplies into the
saved register (`mflo $s0; srl $s0, $s0, 7`), the source may reuse the
variable rather than add one: the sound engine's `SndNote::Play3D` matched with
`vol = (u32)(vol * f(...)) >> 7;` and `vol` used after, not with
`vol *= f(...); v = (u32)vol >> 7;` or `v = (u32)(vol * f(...)) >> 7;`
(group D1c).

**Local alloc's sort of three.** Local alloc (`block_alloc` in egcs
1.1.2's local-alloc.c) ranks a block's quantities (its local pseudos,
a dying input and the output tied to it counting as one) by
`floor_log2(refs) * refs / (death - birth)`, births and deaths counted
two per insn, refs weighted by loop depth, ties to the lower quantity
number (the earlier born). With four or more quantities that is a
qsort. With two or three it is a hand sort that compares quantities 0,
1 and 2 by number while swapping positions (`if (cmp (0, 1) > 0)
EXCHANGE (0, 1); if (cmp (1, 2) > 0) EXCHANGE (2, 1); if (cmp (0, 1) >
0) EXCHANGE (0, 1);`). Only three of the six orders come out of it:
(2, 1, 0), (0, 1, 2) and (0, 2, 1). When the original's registers need
another order, no priority change gives it. Add a quantity (a block-local
variable for a value that was global, for instance) so the block is
qsorted, then set the priorities. chunk_55's `Font::SetColour` (4 aligned
to matching): the grey colour `(f << 16) | ((f << 8) | k) | f` with `k
= 0x66000000` had quantities k, `f << 16` and `f << 8` (born in that
order), and the original allocates `f << 8`, k, `f << 16` (v0, v1, a0),
which is the order (2, 0, 1). The second byte in a block-local `u8 g`
makes four quantities, and k's set two `do { } while (0)` deep (refs 3 + 1:
8/6, between `f << 8`'s 2 and `f << 16`'s 1) puts k second. A plain k,
or one loop deep, ranks last. chunk_38's `CModuleMr3::BikeDraw` (4 aligned to matching) is the same: a
load and a constant stored side by side, the load's value with the
longer life, so the constant took `$v1`. The load two `do`s deep,
together with the store before it (so its `lui` can still move above that
store), puts it first. The REG_EQUIV note on a variable set
once to a constant doesn't matter here. `update_equiv_regs` doubles its
`REG_LIVE_LENGTH`, which is why `tools/regprio.py --local` prints k's
live length twice the real one, but the source comments that "the
statement below does not affect the priority in local-alloc", and local
alloc uses the quantities' own birth and death. regprio's local order
is per pseudo and doesn't model ties or this sort. When a block has two
or three local values and the registers come out in one of the
impossible orders, count its quantities first. With two, both orders
are reachable. A value that takes a register none of its real
neighbours use is more often the widened lives ("An insn between two
neighbours", below): model each quantity's life one insn longer at
both ends in sched1's order (the `.lreg` chain) before suspecting the
sort. That explained chunk_43's `MotoAi::PickLane` (a load tied to its
shift outranks `c->m_28` and takes the `$a0` next to it) and chunk_38's
`CModuleMr3::BikeDraw` (group 3x).

**A local that crosses calls takes a saved register; a global copied
from it takes the same one.** Local alloc gives a quantity that lives
across a call a call-saved register, in its priority order (`$s0`,
`$s1`, ...), and a global set by a copy from it then prefers that
register (`set_preference` reads the local's `reg_renumber`), so the
copy disappears. So a value that the original keeps in a saved
register together with its block-local temporaries (a shift, its
difference, the `mflo`, all in `$s1`) was probably one local chain
crossing the block's calls, not a global: a global can't be tied to a
local (`combine_regs` gives up when the set register has no quantity
of its own), and a global temporary inherits the global's argument
copy preference instead. A plain copy into a second variable is undone
by GCSE's copy propagation. chunk_05's `Track::LinePos` (group D16b,
probed with an empty `asm` copy: the chain takes `$s0`, the byte it
starts from too).

**Watching local alloc decide: `tools/localalloc_trace.py`.** The
compilers in `tools/gcc-*-psx` are static i386 binaries with their
symbols, so gdb can stop in local-alloc.c's `find_free_reg` (each
quantity, in the order taken) and `post_mark_life` (the register it got).
The tool prints, for one function, each quantity's first pseudo (the
`.lreg` numbers), weighted references, real life and the range it was
tried for, and the register: `q=5 reg=115 refs=4 life=[12,13)
tried=[9,16) -> $a0`. The tried range is the widened life above: egcs
1.1.2 (2.91.66) stretches it by 3 halves at each end, 2.95.2 by 2, and
only when nothing is free for that range does it retry the real life.
Group D7's readings:
- chunk_59's `ModelTable::SetZScales`: a division's unused remainder (refs 4
  over 1 half: 80000) outranks its quotient (8 over 10), and the
  quotient's register is the one the remainder leaves. The first
  division's remainder takes `$v0` for halves [5,12), the address of
  `s->m_00[i]` takes it from 13, so the second remainder (tried [9,16))
  finds `$v0` and `$v1` (the first quotient) taken and gets `$a0`, the
  quotient `$a1`. A quotient written back into the variable that
  holds its divisor (`k = 0x8000000 / (k * 4);`) gives the original's
  global shape (the argument `a` copied out of `$a1`, the quotient in
  `k`'s register), but then the product `k * 4` (12/2: 60000) ties with
  that address (24/4) and wins on its lower number, taking `$v0`; in the
  original it would need to be allocated after both the address and
  `k * 3`'s chain (42000) to get `$a0`.
- The weights come from loop notes: each `do { } while (0)` around a
  statement is one loop level more, and a remainder's priority is
  `floor_log2(w) * w` for a weight w, 0 outside any loop. A loop written
  with gotos has no notes (weight 1), but loop.c doesn't see it either,
  so nothing is hoisted out of it.
- Group D7b: the plain `0x8000000 / (k * 4)` (no `k *= 4`, no `do`s)
  already has the original's local alloc in that block (`k * 4` tied
  with the quotient, `$a0`); it's global alloc's order of the hoisted
  constant and the index that the `do`s were fixing, at the price of the
  quotient's register. Trace the plainest form first.
- chunk_26's `ModuleRunner::RunMessages` (group D11b): a vtable call's
  object (refs 12, life [2,10)) lost `$a0` to the delta (refs 8, life
  [6,10)). The object's load and the entry's address in two nested
  `do { } while (0)`s (`do { do { q = o->m_slots.m_00; e =
  &q->m_vtable[2]; } while (0); } while (0); e->m_func((char *)q +
  e->m_delta);`) weigh the object's set and first use two levels more, and
  it outranks the delta: 3 aligned to a match. One level was not enough
  (3), nor the object alone in two (4). When the trace says how many
  references a quantity lacks, count what each loop level adds to the
  insns that set and use it. As a virtual call (#1561) the same weight
  does it: `do { do { m_slots.m_owner->Start(); } while (0); } while (0);`
  (one level, or a temporary loaded in two, still 4 off).
- chunk_27's `CModuleMenu::Frame` (group D15): the scaled index, written
  first (`(r << 2) + (char *)T`) so the schedulers keep its `sll` above
  the table's `lui`, had 5 references over 14 halves and lost `$v1` to
  the other table's `la` (2 over 2). The shift alone in two nested `do {
  } while (0)`s (`do { do { k = r << 2; } while (0); } while (0);`)
  counts its set 3 times instead of once: 7 references, and it keeps
  `$v1`. 1 aligned to a match.

**A constant set once and used once moves to its use: `update_equiv_regs`.**
A pseudo with a REG_EQUIV note (set once, to a constant or a memory
value), used once (REG_N_REFS 2) in another block outside any loop, has
its set moved next to the use by local-alloc.c's `update_equiv_regs`,
and becomes local there. So `int w = -0xFF;` at the top, stored in a
later block, compiles as the literal would. A use inside a `do { }
while (0)` (refs 3) or a constant that takes two insns (`lui`/`ori`: set
twice, no REG_EQUIV) keeps it global and live from the top: chunk_56's
`RacePanel::SetLapTime` gets the original's `$a3` for its dashes' word that
way, though not the original's placement (group D7b).
The other way round: a divisor the original sets before a call (`jal`
to rand with `addiu $s0, $zero, 500` in its slot, `div $zero, $v0, $s0`
after) is an inline's parameter (`RandomBelow(500)`, `return rand()
% n;`), which integrate.c copies into a pseudo at the inline's start.
Plain, that pseudo is set once and used once, and its set moves to the
division, after the call. With the body in a `do { } while (0)` (`do { r
= rand() % n; } while (0); return r;`) the use weighs 2 and the
set stays, in a saved register: chunk_46's `BikeSoundB::Update` (17 aligned
to 6, then a match, group D13).

**A `?:` whose result is shifted: the shift goes into each arm.** fold
rewrites `(c ? a : b) >> 12` as `c ? a >> 12 : b >> 12`, so each arm
shifts into the `?:`'s temporary, which is copied into the variable after
the join (`sra $v0, $v0, 12; addu $a1, $v0`), even once jump2 has merged
the two shifts. Where the original shifts straight into the variable
(`mflo $v0; sra $a1, $v0, 12` at the join), write an `if`/`else` that
assigns the variable in each arm: chunk_46's `BikeSoundB::Update`, its
engine-speed curves (66 aligned to 57; with the game's mode then read
into a local before the second curve, 49).

**A flag computed into itself has more references: its subexpression in a
variable of its own.** `quad = (fl & 0xC) == 0xC;` expands with the mask
computed into `quad`'s own pseudo (`andi $s5, $s2, 0xC`, then `sltiu $s5,
...`): two sets and a use more, weighted by the loop depth, which raised
its priority over a pointer's and swapped their saved registers. The
original computes the mask into `$v0`: `u32 q = fl & 0xC; quad = q ==
0xC;` gives that (chunk_65's `World::DrawObjects`, 29 to 4 aligned). Look for
it when a boolean's register is used as a scratch for its own operands.

**A value set twice goes global; one set, then changed in place, stays
local.** Local alloc only takes a pseudo with one death in its block.
`z = a->z; ... z = (z + b->z) >> 1;` kills `z` at the add and sets it
again (two deaths, so global alloc, after the locals took the low
registers); `z += b->z; z >>= 1;` changes it in place (one death, local),
and so does a fresh variable for the sum: `int z = a->z + b->z; ... z >>=
1;`. Which of those two keeps the loads where the original has them is
sched1's choice: chunk_65's `RenderVertex::MidVertex` matched with the sum declared
where the original loads the first operand, halved after the statements
in between (18 to 0 aligned, with a barrier for a parameter's copy).

**A quotient in its divisor's register: the dividend and the result one
variable, set twice.** Local alloc ties a `div`'s quotient to its first
input that dies, the dividend. When the original's quotient is in the
divisor's register and the shifted quotient after it isn't tied to it
either (`div $zero, $a0, $v1; mflo $v1; ... sll $a0, $v1, 5`), make the
dividend and the final value one variable set twice in the block (two
deaths, so global, and neither tie can be made with it): chunk_04's
`CollFace::Height` ended `return (g->m_y >> 8) - (((m << 12) / a[1]) << 5);`
with the quotient in `$a0`; `int h = m << 12; h = (h / a[1]) << 5;
return (g->m_y >> 8) - h;` ties the quotient to the divisor and leaves
`q << 5` to take `$a0` (2 off to a match). Reusing a variable that's live
earlier does the same but moves that variable's register too.
chunk_63's `Anim::DrawKind1` (group 4ag, 36 to 34 aligned): its first
quotient `d / (w * 3)`, in a dead `sh` (the scale's shift, read in the
first block) rather than in `k`, which is set again later, moves the
scale's copy to the original's `$t2`; `k`, `sc`, a fresh local and the
other dead variables were all worse.

**A value that loses its register early: is it the same variable as a
loop's?** Global alloc takes pseudos by priority, so a value set once and
used once across a few branches (3 refs over 37 insns) comes after
everything else and gets what's left. When the original gives it a low
register that a busier value then skips (`$t0` taken first, the
parameter `m` in `$t1` around it), look for a later value in the same
register and make them one variable: its references in a loop count
(loop depth) and lift the pair over the others. chunk_63's
`Anim::DrawKind1` (group 4ai, 25 to 17 aligned with the next): the model's
`size` (one `MULSHIFT` in, one out, before the face loop) and the face
loop's packet size (`0x20` or `0x28`, the pointer's step), both `$t0`
in the original; in two variables `size` came 50th and took `$t3`. One
variable took `$t0` and moved `m` to `$t1`, as the original's, and with
it every global register that had been one off. `Anim::DrawKind1Lit` the
same (103 to 98).
The same weight comes from a `do { } while (0)` around one use (GCC
counts it as a loop): two values with equal lives and refs swap
registers on it. chunk_65's `RenderVertex::DrawQuad` had `c`'s texture word (7
refs, its FT4 store in a sweep's `do`) ahead of `d`'s (6) and in the
first register; the `do` dropped, `d`'s took `$t4` and `c`'s `$t5`, as
the original's (group D23c). Read the counts in `gccdump.lreg`
(`Register N used R times across L insns`) before pinning.

**A result flag set after the last call, to outrank a spilled
parameter.** Two values close in priority swap a saved register for
the stack: a parameter used across the whole function (7 refs over 212
insns, 660) and a result set to 0 at the top and 1 at the end (3 refs
over 46, 652). The original spilling the parameter means the flag came
first. Setting the flag after the last call (`if (!again)
SpuSetKey(1, bit); r = 1;` instead of `r = 1;` before the `if`)
shortens its life to 42 (714), and reorg copies the `r = 1` into the
branch's delay slot, keeping it on the fall-through too: the two
`addiu $fp, $zero, 1` of the original. chunk_00b's `SlotVoice::Start`
(group D45, 15 aligned to a match), with the voice's entry through a
pointer (`Voice *vp = &SndEngine::s_voices[voice];` for `unk8` and `unkA`, which
kept the sum in `$a2` but had made the parameter outrank the flag) and
`&sv[1]` through a local (`SlotVoice *n = &sv[1];`, its `addiu` ahead of
the `sb`). With the flag first, the owner fields went back to
`SndEngine::s_voices[voice].owner`: the constant `SndEngine::s_voices + 12` stays in `$fp`
(with the flag outside the branch), where a separate array symbol kept
only its `%hi` there.

**A parameter copied into a local: no REG_EQUIV, twice the priority.**
`assign_parms` gives a register parameter that has a stack home (on
MIPS, `$a0`-`$a3` all do) a `REG_EQUIV` note to that home, and
local-alloc's `update_equiv_regs` doubles `REG_LIVE_LENGTH` for every
pseudo with a REG_EQUIV note, which halves its global priority (the
`.lreg` dump's "across N insns" is already doubled; regprio prints it
so). Copied into a local (`int t = t0;` with the parameter renamed), the
copy is set from a register, gets no note, and ranks at its real
length; the parameter's own pseudo dies at the copy. Unallocated, it
still lives in its incoming slot, so a parameter the original keeps on
the stack should stay a parameter. chunk_64's `Pose::Blend4` (group D90,
189 to 65 aligned): `t` (30 refs) jumped from 2006 to 4027 and took the
original's `$t6` without the pin it had, and `w` from about 1070 to
2155, then (declared after `ut`, a few insns shorter) above `ed`'s 2162,
taking the original's `$fp`. When a parameter ranks far below what the
original gives it, try the copy before counting references.
Group D92 tried it on every other parked function (each parameter, then
every combination): nothing moved closer (issue-65's Group D92 table).

**A bit-field read's copy, kept when no loop note ends the CSE block.**
`x = s.m_f;` expands into a temporary and a copy into `x`. CSE makes `x`
the canonical register of the two (so later reads use `x`, and combine
folds the copy into the `sra`) only when `x` lives past the CSE block's
end, and a `do { } while (0)` (its loop notes) ends the block. With a
`do` between the read and the last use, the copy goes; without one,
later reads use the temporary and the copy stays (`addu $t3, $v0` after
the `sra $v0`). chunk_64's `Pose::Blend4` (group D92) lost the original's
copy to a sweep's `do` around a later `mtc2`.

**Reads before a volatile asm: their order is local alloc's.** A volatile
`asm` (every `GTE_MTC2`) is a barrier to the scheduler, so values read
above it stay above it, and sched1 orders them among themselves as
written. That order is what local alloc and global alloc's conflicts
see: chunk_64's `Pose::Blend4` (group D92) reads six bit-fields of two
words before its first `mtc2`; with two of the second word's fields read
before the first word's, those fields take the original's `$a1`/`$a2`,
which keeps the next source's pointer off them (`$t2`) and puts the two
words' pointers in the original's `$v1`/`$a0` (50 to 14 aligned). When
the reads' registers are off, sweep the reads' order (720 orders
compile in a few minutes).

**A subtraction tied to its first operand: read the operand into a
variable set again later.** Local alloc ties `a - b`'s result to `a`
when `a` is a local pseudo dying there (`subu $a1, $a1, $t0`). Where the
original gives the result a register of its own (`subu $v0, $a1, $t0`),
`a` was a variable the source sets again further on: set twice, it goes
to global alloc, and nothing ties. chunk_64's `Pose::Blend4` (group D96)
read the first word's fields into `ay`/`az` of their own; read into the
`cy`/`cz` the next block sets from the third word, both subtractions
take the original's `$v0`/`$v1`, and the reads then go in the source's
plain order (the second word's first) with sched2 placing them as the
original does (14 to 6 aligned). A `KEEP_LIVE` after the use breaks the
tie too, but moved the operands' registers.

**Two quotients of one dividend: the dividend in a block-local
variable.** Local alloc ties a `div`'s quotient to its dividend when the
dividend dies there, which for the last of two divisions of one value
puts the dividend and the quotient in one quantity (the original's `div
$zero, $v1, $v0; mflo $v1`). With the dividend in a block-local variable
(`ln = l->m_1C << 16; d = ln / (w * 3); ... ln = ln / (w * 4);`, or the
second quotient in a fresh one: the same tie) the quantity's
references (the load, the shift, both `div`s, the `ctc2`) outrank the
first quotient's (tied to `w * 3`), so it takes `$v1` before that one
does; in a variable that's global (set elsewhere too, like `sh` or `k`)
there is no tie and the second quotient goes elsewhere. chunk_63's
`Anim::DrawKind1` (21 to 17 aligned; `d` or a fresh `q1` for the first
quotient the same).

**Equal priorities go to the lower pseudo: declare in the original's
order.** Global alloc sorts by priority, then by pseudo number, and a
named variable's pseudo is made at its declaration. Two values loaded
the same way (references and lengths equal) take registers in the order
they're declared, whatever their statements' order. chunk_63's
`Anim::DrawKind1` loads a point's four words for the next `mtc2`s as `lw x0;
lh z0; lw x1; lh z1` with `x1` in `$t0` and `z0` in `$t1`: the loads in
that order with `int x0, z0_, x1, z1;` gave `z0` the `$t0`; `int x0, x1,
z0_, z1;` gives the original's (38 to 36 aligned).

**A pointer past a struct's start can be strength reduction's.** When the
original keeps `f + 8` in a saved register alongside `f` (spilled), and
sets it after the loop's hoisted invariants (`addiu $fp, $sp, 0x24` ...
`addiu $s5, $t1, 0x8`, all before the loop), read the fields off `f`
(`((int *)f)[1]`, `*(int *)(f + 8)`) instead of a second pointer: loop's
strength reduction makes the same giv, initialised after the movables. A
`fw = f + 8;` of the source is set before them, and the scheduler doesn't
move insns over the loop note (chunk_65's `World::DrawObjects`).

**Two fields' givs apart, and one of them lighter: the address alone in a
`do`.** When the original strength-reduces two fields of `b->m_04[i]`
into pointers of their own (`b + 4` and `b + 8`, each stepped by 12),
CSE must not share `i * 12` between the two reads, or loop reduces the
product and adds it to each base (the `-dL` dump lists no giv for the
second field). A `do { } while (0)` around the first read keeps CSE's
`i * 12` inside it. But whatever the `do` holds weighs a loop deeper:
around the whole call (`do { Font::DrawText(font, b->m_04[i].m_name, ...); }
while (0);`) the name's pointer got 8 references and outranked the
counter `i` (3429 to 3293, `tools/regprio.py`), the two swapping
`$s2`/`$s3`. With only the address in the `do` (`do { n =
b->m_04[i].m_name; } while (0);` and the call after it), the call's
other arguments drop back and the order is the original's: chunk_29's
`Track::DrawRecords` matched from 5 off (3 aligned). An explicit `nm` pointer
stepped by the loop had the registers but was set before the hoisted
constants (the previous entry).

**Two fields of one element off one pointer: step the element's pointer.**
The other way round, when the original reads two fields of `a[i]` off one
register (`lw 0($v1)`, `lbu 1($v1)`) and ours steps a pointer for each
(`addiu 0x2E8` and `0x2E9`, a byte array's element read as its own giv):
walk the elements with a pointer of the loop (`for (j = 0; j < 5; j++,
e++)` with `e->m_flags` and `e->m_flagBytes[1]`). chunk_34's
`CModuleMr3::RaceOver` and chunk_36c's `CModuleMr3::RaceReset` (the last loop's two
`sh`s at -2 and 0 off one pointer), with the counter a block-local where
the function's own `i` lived in a saved register (group D14).

**A `do { } while (0)` the original can't have had.** The first insn after
a `do { } while (0)`'s loop notes is a scheduling barrier: every later insn
of the block depends on it (`-dS`, the `.sched` dump: `REG_DEP_OUTPUT` on
it even for a call argument's `$a0 = 0`). So if the original puts an insn
whose statement comes later in the source (a call's argument, a later
statement's load) above the insn a `do` would wrap, that `do` can't be the
original's, however close it gets. chunk_65's `Vrm::Load` is 2 aligned
with the buffer's store in a `do`, but the original sets `DrawSync`'s `$a0`
right after the first call, above the count's load the barrier falls on
(group 2ag); its matching form has no barrier there, and the assignment
sweeps have to be redone without it (the committed assignment is 16
aligned plain). Read the dump before sweeping around a `do`.

**A pruned search when the assignments are too many to sweep.** For a
space of tens of thousands of variable assignments and statement
placements, a best-first search finds the good corner with a few thousand
compiles: keep a queue of evaluated forms ordered by (aligned, by
position), expand the best one not yet expanded by every one-step change
(one value into another variable whose values are dead by then, or a
fresh one; one statement moved to another place its uses allow), queue
each change no worse than its parent, and cache the scores by the
canonical form (variables relabelled in a fixed value order, so equal
forms compile once). chunk_65's `Vrm::Load` went from 18 aligned plain
to 3 in 2500 compiles (the full sweep was 79,117 for one placement), with
every register as the original's. The plateaus are long: most of the
budget went to forms tied at 4 before one reached 3.

**A counter's store in a branch's delay slot: set it before the test.**
The delay slot of `if (!nf) continue;` holds `sw $zero, j` in the
original: reorg fills a slot from the insns before the branch (a store
can't go in from the fall-through path, as it would also run on the
taken one), so `j = 0;` goes above the test, not with the loop
(`World::DrawObjects`).

**A value set in each branch, not once before them: one more
reference.** `k = -1; if (cur) { ... } else { ... }` with `k = -1;` at the
top of both branches gives `k` a reference more (the delay slot is still
the original's), enough in chunk_04's `CollPos::Move` to put it above a
hoisted address it tied with (6614 against 6829), into the original's
register (24 to 7 aligned).

**A GTE flag in a variable of its own.** `GTE_CFC2(z, 31); if (z)
continue; ... GTE_MFC2(z, 7);` puts the flag in the depth's register;
the original reads the flag into `$v0` and the depth into `$v1`. A
block-local `int flag;` for the `cfc2` gives that (chunk_07's
`Particles::DrawLines` and `Particles::DrawStreaks`, 2 instructions each).

**A loop counter's start set before the loop.** When a counter outranks
a pointer that the original allocates first, and the original sets the
counter's start well before the loop (in an earlier call's delay slot),
write the loop as `for (; i >= 0; i--)` with `i = 2;` there. The longer
live range lowers the counter's priority below the pointer's. In
chunk_37's `CModuleMr3::PlacesLayout` (one counter for both loops, `o`'s 83 refs
over 418 against `i`'s 20 over 64), `i` and `o` were swapped with `i`
set at the loop. Set before the `m_3CC.x` call they match (95 to 48
aligned). Set earlier still, before `o->m_3DC = 2;`, the constant 2 was
shared with those stores.

**Delay-slot loads of a value moved after a call.** When a value
computed in a call's delay slot (`subu $s5, $s3, $v0`, set before the
call) has a priority just under another's, computing it after the call
shortens its live range enough to swap them back, at the cost of the
schedule around the call. chunk_35's `CModuleMr3::BikeEffects` (`dr` and `b`) is
33 to 10 aligned with this and the `Xform35` inline (see "A stack
address rebuilt at each call").

**Spill slots tell how a value was spilled.** A pseudo global alloc gave
no register gets the next word of the frame; one reload takes out of a
hard register it needs (`Spilling reg 18` in a `--cflags=-dg` dump) can
get an 8-aligned one, leaving a gap. So when the original's spilled values sit in
consecutive words (0x34, 0x38, 0x3C) and yours leave gaps (0x38, 0x40,
0x44, a frame 8 bytes larger), the original had them on the stack from
global alloc on, and yours got registers first: the register pressure
differs before reload, not in it (chunk_06's `Frustum::ScanSpan`, still
parked for this).

**Two spill slots swapped: which was spilled when.** The pseudos global
alloc left on the stack get their slots first, in pseudo order, at
reload's start; one that had a register and lost it to a reload register
(`Register 89 now on stack` after `Spilling reg 23` in `-dg`) gets the
next slot. So the declaration order doesn't swap them; global alloc's
order does. In chunk_55's `Font::Draw` the original's height's word
(0x18) had `$s7` and its last glyph (0x10) never had a register; the
three loop values with two references each (height's word, glyph table,
last glyph) are ordered only by live length, so setting the last glyph
first and the height's word last gave the original's slots.

**One spill slot for two variables: both evicted from one register.**
When reload takes a hard register away, the pseudos it evicts from that
register get the register's spill slot (`spill_stack_slot` in reload1.c's
`alter_reg`), so two variables with disjoint lives can share a word. A
pseudo global alloc gave no register gets a word of its own. So when one
of the original's slots holds two variables, global alloc gave both the
same hard register, and reload evicted both. chunk_64's `Pose::Blend4`
shares 0x14 between its two loops' flags pointers, 0x38 between `n` and a
giv, and 0x3C between `ic` and `je`. Its `ed` has 0x30 alone, so global
alloc ranked `w` (the original's `$fp`) over `ed` (group D71d).

**A `do { } while (0)` that adds an instruction: look at what it holds
back.** The greedy sweeps rank by aligned count, so a `do` that costs an
instruction can win there and wreck the positional count. chunk_02d's
`CobjetModel::DrawPrim` went 40 to 22 aligned and 42 to 94 by position with a `do`
around `GTE_SET_ZSF`: the translation's three reads after it were loaded
and shifted one by one (`lw; nop; sra`) where the original loads all
three first. Moving the three reads into the same `do` (after the ctc2s)
gave the original's order, 126 instructions again and 22 by position (group
1y). The same function's lens took `$v0` only with the Z scale's 1.5 half
in a variable of its own (`int h = l->m_14 << 14; zsf3 = num / ((l->m_14 <<
15) + h);`, as chunk_52b's matched `Model::DrawCopies`). A `* 0x1800` that
GCC builds as `(x * 3) << 11` where the original has `sll 12`, `sll 11`,
`addu` is the same pattern: `int h = p->m_14 << 11; a = num / ((p->m_14 <<
12) + h);` (chunk_58's `MapMarker::Sort`, from chunk_52's `Display::DrawArea`;
written as one sum of two shifts or products GCC folds it back). chunk_04's
`CollFace::PushOut` got a sum's `$v0` the same way: `int gy = g->m_y >> 8;
out->vy = (y << 5) + gy;` (11 to 6 aligned). chunk_07's `Particles::Draw`
was one instruction long (269 by position) with a `do` around `len =
gOtBuffer->len;`, which held the load back behind a nop; the next three
reads (`cx`, the OT, the prim pointer) inside the same `do` gave the
original's length and registers (153 by position, 104 aligned; group 1z).

**A pointer into a struct that takes the struct's register: read the
first word through the struct.** chunk_02d's `CobjetModel::DrawPrim` takes `a =
m->t` and `b = c->m_view.t` for a difference; the original loads `a[0]`
as `0x14($s0)` and only then `addiu $s0, $s0, 0x14`, so `a` reuses `m`'s
saved register (and `b` `c`'s). `long x = m->t[0]; a = m->t; x -=
c->m_view.t[0]; b = c->m_view.t;` with the other two words read into `y`
and `z` and subtracted in place gave that (17 to 5 aligned, group 1z);
`a[0] - b[0]` through the pointers keeps `m` alive past them and gives
`a` a register of its own.

**Reading global alloc's order.** When two saved registers come out
swapped, `--cflags=-dg` lists the pseudos in the order global alloc takes
them (`;; N regs to allocate: ...`, highest priority first) and where each
went (`Register dispositions`); `--cflags=-dl` gives each pseudo's weighted
references and live length (`Register 80 used 14 times across 426
insns`). The priority is about `floor_log2(refs) * refs / length`, the
references weighted by loop depth, so you can work out which pseudo has
to gain or lose a reference. In chunk_65's `Backdrop::Draw` the view (14
refs over 426 insns) came just before the face list's address (3 refs
over 35) and took `$s4`; the original's has the list first. A
`do { } while (0)` around the face loop (one more loop level for the
list's references) gave the list `$s4` and the view `$s5` (16 to 5 off).
That raised the model's pointer too (its list address now computed inside
the `do`), past the planes' constant 1. A copy of the pointer for the loop,
set before the `do` (`m2 = mdl;`), took the extra reference off it and
matched the function. The same `do` gives a `goto` loop a C loop's
weights without the loop pass: the boot executable's `WorkBuf::DecodePicture`
loops over its columns with a `goto` (as a C loop, the loop pass hoists
`(mode + 2) * 4` and strength-reduces `x + i * 16`, which the original
doesn't), but its `i`, `buf` and `image` take `$s3`-`$s5` in the order
their references give at loop depth 2 (`tools/regprio.py` on a `do`
loop showed it). A `do { } while (0)` around the body under the `goto`'s
label weighs them so and leaves the loop pass nothing to move (32 to 7
aligned). `tools/regprio.py NAME -D NON_MATCHING` prints the
order with each pseudo's references, live length, priority, register
and, for a user variable, its name (`--local`: also each block's local
pseudos, which local alloc places first with the same formula). GCC 2's
RTL dumps don't name pseudos; the name comes from a second, `-g` build:
its COFF debug info (`.def x; .val 17; .scl 4;`, `x` in hard register 17)
lists the variables in declaration order, inlined functions' too, which
is the order their pseudos were numbered in, and the tool lines the two
lists up where the registers agree. A temporary has no name, and the
tool says so when `-g` changed the allocation (it didn't in the chunks
tried).

The workflow that took chunk_59's `ModelTable::SetZScales` from 10
to 2 off, one register at a time:

1. Find the two pseudos that are swapped: match the differing instructions
   to the pseudos (`--keep` and grep the `.lreg` for the insn that sets
   it) and see which way the order has to change.
2. Work out how many weighted references (or how much shorter a live
   range) would reorder them, then look for a source change that adds
   exactly that to one side: a `do { } while (0)` around the statements
   that use one value and not the other (two nested ones when one isn't
   enough: there the constant 0x8000000 had to go from 9 references to
   17 to pass the loop index), a variable split in two, or one variable
   doing two jobs.
3. When the right registers come with the wrong shape, keep the change
   and look for what else moved (step 1 again), rather than dropping it.

Where a `do { } while (0)` goes matters as much as having one: it weighs
only the statements inside it. A script that wraps every run of
consecutive statements in one, two and three nested `do`s and compiles
each is quick (`ModelTable::SetZScales`: 4 statements, 30 variants, from 26 off
to 2 with both `do`s around the last three, 20 to 37 with the second
division left out).

When a pseudo skips a free register for a later one, read its
`;; N preferences:` lines in the `.greg` (regprio's `--keep DIR`): global
alloc's first pass leaves out registers that a conflicting pseudo prefers
(a copy's source or target), and in that pass never takes a register not
used yet, so it falls to one already used (a parameter's). chunk_65's
`BitStream::Alloc` puts its first `n` in `$a0` that way, with `$v1` free but
preferred by `h` and `bytes`. It matched once both preferences were gone:
the rounded byte count in a new variable (`by = (bytes >> 4) << 4;`, not
`bytes` reassigned: a parameter reassigned keeps the copy from its
incoming register as a preference) and the first `n` a block-local of its
own. Each alone changed nothing (13 off, 40 with the variable), so when a
`.greg` shows two conflicting preferences, take both away in one variant.

**A value crossing no call in `$s0` while `$t8` is free.** Global alloc
tries registers in number order, and `$s0`-`$s7` (16-23) come before
`$t8`/`$t9` (24, 25). A saved register already used by another pseudo
(a flags word dead by then) counts as used in the first pass, so the
first pseudo allocated after `$t0`-`$t7` are taken gets it, and only
later ones get `$t8` and `$t9`. Read the original's `$t4`..`$t9`, `$s0`
assignments as an allocation order: in chunk_55's `Font::Draw` the
colour, first glyph, spacing and `y << 16` take `$t4`-`$t7`, then the
space's width `$s0`, then the palette `$t8` and `x0` `$t9`. Ours has the
space's width before `y << 16` (661 against 259), so `x0` gets `$s0`.

**A parameter copied out of its register at entry.** When the original's
first instruction copies a parameter (`addu $a2, $a1, $zero`) and the
function then reads only the copy, the parameter's pseudo didn't get its
incoming register, and something else took it. What decides it is in
egcs 1.1.2's `global.c` (GCC 2.91), `find_reg` and `prune_preferences`:

- the copy from `$a1` at the entry gives the parameter a preference for
  `$a1`, dropped only if the parameter conflicts with `$a1` itself (a hard
  register, or a pseudo local alloc put there, live where the parameter
  is);
- pseudos are allocated in priority order; in the first pass a pseudo
  skips the registers that lower-priority pseudos it conflicts with
  prefer, unless it prefers them too (a copy to or from that register,
  or `x = reg op y`, also through a pseudo local alloc placed there);
- local alloc runs first, so a block-local value can take `$a1` in a
  block where the parameter is still live; the parameter then conflicts
  with `$a1`, loses the preference and is copied.

The last is the common case. chunk_38's `PadHandlers::SteerAxis` (matched as
written) tests its pointer parameter on entry and computes a division
by a constant: the constant's `lui` takes `$a1` in the branch's delay
slot, so the parameter is copied to `$t1` at the entry. chunk_52's
`Display::DrawArea` copies two parameters to `$t2` and `$t1` while
`gDrawBuffer`'s load takes `$a1`. So look for the value that sits in the
parameter's register in the original while the parameter is live, and
get that value computed there (statement order, a local, the right
block). When that register instead holds a value live across the
function (chunk_55's `Font::TextWidth` keeps its width in the string's
`$a1`), the width has to prefer `$a1` or the string mustn't. No plain
source does it (issue-56's write-up lists what was tried); an empty asm
that reads and writes a copy of the parameter does: `u8 *s = str;
__asm__("" : "+r"(s));` (match.h's `OPAQUE`, first chunk_55's own `OPAQUE55`). The copy can't be
coalesced with the parameter, and CSE no longer sees the two as equal, so
the tests and the loop read the copy; the parameter dies at the entry,
and the width, which no longer skips `$a1`, takes it (61 to 9 off; it
matched with the next entry's two changes).

**An index scaled apart to put the base first.** `gl[k]` is `(plus (mult
k 4) gl)` to GCC (the complex operand first), and after the shift is
split off the `addu` has the index first; the original's `addu $v0,
$t2, $v0` has the pointer first. The offset scaled in a local and added
to a byte pointer (`int o = (c - first) * 4; w += ((Glyph55 *)((u8 *)gl
+ o))->m_02;`) gives two plain registers, the pointer first (chunk_55's
`Font::TextWidth`'s last instruction). The other way round, `f->m_18[k]`
through a struct's array member adds the struct first; a pointer to
the element in a variable (`g = &f->m_18[k]; wd = g->m_02;`) adds the
index first (`Font::DrawEditing`, where one `g` for the function, the loop's
glyph pointer too, also gave the load the original's `$a2`).
A pointer argument that the original indexes with the base first
(`addu $v0, $s4, $s0`) and reads at a constant past that sum (`lw
0x8($a1)` with `$a1 = st + i * 4`) is a pointer to a struct of arrays: chunk_44's
`Rumble::Update` keeps two counters per player as `struct { int
m_00[2]; int m_08[2]; } *st`, read `st->m_00[i]` and `st->m_08[i]`;
as `int *st` with `st[i]` and `st[2 + i]`, GCC added the index first
and folded the 8 into each access (66 to 49 aligned, then matched).

**A constant stored through a hoisted address: an inline that takes it.**
When the original stores one constant through a register holding a stack
object's address (`sh $t3, 0x10($a1)` with `$a1` loaded from the slot of a
hoisted `sp + 0x50`), and the object's other members at fixed stack
offsets, the object is filled by an inline that takes its address:
chunk_42's `MotoAi::Turn` builds its turn matrix with `SetRotZ(&r, sn,
cs)` (only `m[2][2] = 0x1000` goes through the pointer) and its up vector with
`VecSet42(&e, 0, 0x1000, 0)`. Written as `r.m[2][2] = 0x1000` or
through a `MATRIX *pr = &r` local, GCC used the stack offset and hoisted
other addresses instead. The same function's `VecRotateGte(r.t, out.t);
VecAdd(out.t, ...)` pair as an inline taking `&out` stops `out.t`
from being hoisted (the original builds it at each call). 71 to 56
aligned. chunk_43's `MotoAi::Lean` has the same store (`sh $t6,
0x8($s3)`).

**A table's second column read through the first table.** When two
hoisted constants tie for the last saved register (priority 48 each in
`tools/regprio.py`), one more reference decides it. chunk_43's
`MotoAi::Lean` reads the cosine at `D_800BF3A2` (splat's name for
`rcossin_tbl + 2`) and the sine at `rcossin_tbl`; with the cosine as
`rcossin_tbl[i][1]` the sine table's pseudo has 4 references, beats
`own` (93) and the inline's 0x1000 and gets `$s7` as in the original
(the cosine is still its own `lui`/`addiu` of the symbol plus 2, which
links to the same bytes). Its matrix through `SetRotY(&r, l)`, reading
the table inside the inline after `&r` is taken, set `&r` before the
table's address in the prologue as the original does.

**Reload registers shifted by one: give the lowest a use.** GCC's reload
takes the call-clobbered registers with the fewest references from
allocated pseudos first. When every struct copy and rematerialised
constant uses `$t3`-`$t6` where the original has `$t4`-`$t7`, some pseudo
in the original was allocated `$t3`: in `MotoAi::Lean` the last block's
constant 7 (`addiu $t3, $zero, 0x7`), which got it once the block's
`m_46C` was read into a local `k` used by both of its limits (168 to 47
aligned). chunk_16's `CobjetMotoHumain::Turn` (group D41): its copies used `$t2`-`$t4`
for `$t3`-`$t5`; the missing pseudo was a copy of a field already in a
register (`addu $t1, $t0, $zero`, the motor's `m_130` as a divisor), so
the field read again into a variable of its own for that use (`int z2 =
b->m_motor->m_130;`, which CSE turns into the copy) moved the motor's copy
up to `$t2` and every block copy with it (185 to 79). `CLOBBER_REG` of the
lowest register at the function's top does nearly the same (83), but the
copy is the original's.

**A later block's temporaries at another's slot: widen the block.** When
the original puts a later block's locals over an earlier block's (the
`SVECTOR`s of `MotoAi::Lean` at 0x20, the turn matrix's slot, where GCC
reused the position's at 0x10), the earlier local's block still encloses
them: `Vec43 p`'s block closed after the four parts' blocks, not before.

**A dead compare: a test whose two arms cross-jumped.** A `slti` whose
result nothing reads (`MotoAi::Lean`'s `slti $v0, $v0, 0x9` after
`8 - m_35C`) is what jump2 leaves when it merges two identical arms after
reload. Written as `if (n < 9) { d *= 50; } else { d *= 50; }` it is
there (a workaround; the original's arms were presumably different in
the source and became the same).

**A global read again into the same variable gives a copy.** chunk_55's
`Font::DrawEditing` loads `Font::s_flags` into `$a0` for its first tests and
copies it to `$a3` for a later one, the tests after that reading `$a0`
again. `flags = Font::s_flags;` once, a second variable, or the global read
again in place all use one register; assigning `flags` again where the
copy is read, `if ((flags = Font::s_flags) & 0x300)`, gives the copy: CSE
turns the second read into a copy from the first load's register, and
the later tests go back to that register (27 to 16 off). A field works
the same: chunk_45's `Ease::Step` copies its target (`o->m_18`, in
`$t0`) into `$t2` right after the load, and `tgt = o->m_18;` written
again before the last test gives that copy (with two more changes, 81 to
25 off).

Local alloc counts things the source doesn't show: a division's unused
remainder (`divmodsi4` sets both) is a pseudo with one reference and a
one-insn life, so its priority beats a quotient used once or twice
further down, and it takes the register the quotient wants
(`ModelTable::SetZScales`'s last 2 off).

The same count works the other way for a constant stored several times:
grouped, its stores make a short life and a high priority; spread among
other stores, the same references over a longer life rank it below a
value it was taking the register from. chunk_48's `TrafficCar::Reset` sets an
identity matrix: with the three `0x1000`s first the constant took `$v1`
from 0xCDCDCDCD; set row by row (the diagonal, then that row's zeros) it
ranked below and both got the original's registers (16 off to matching).

**An `OPAQUE` at every place.** When a value takes the wrong register
and no rewrite moves it, insert `__asm__("" : "+r"(v));` after each
statement in turn, for each of the function's variables, and compile each
(a script around `tools/try_func.py`). Most placements change nothing or
add a move; the one that helps shows which value is in the way: chunk_55's
`Font::TextSizeKerned` went from 37 to 3 aligned with `OPAQUE(s)` at the entry
(the string no longer an equivalent of `$a1`, so the previous character,
which wanted `$a1` for a call, took the original's `$t0`).
Then look for the plain source that does what the `OPAQUE` did, and
drop it: there it was a pointer walked in place of the parameter (`u8 *p
= s; while ((c = *p++) != 0)`, `s` never read again). The parameter dies
at the entry, as with the asm, and the two functions (with
`Font::LineWidthKerned`, which then matched too) went without `OPAQUE`. A copy
that's only tested and then walked, as `Font::TextWidth`'s, is still
coalesced with the parameter.

**A pointer computed into one variable's register and copied to
another's: the first behind `OPAQUE` before the copy.** Where the
original computes an address into a register that a longer-lived
variable holds elsewhere and copies it at once into the register the
block then uses (`addiu $s5, $s4, 0x45C; addu $s1, $s5, $zero`, `$s5`
dead after the copy), plain C gets one register: with `u = expr; n = u;`
CSE makes `u` (live longer) the class's head and every read of `n`
reads `u` (`make_regs_eqv`, above); with `u` used nowhere else, combine
folds the dying `u` into the copy (`n = expr`); and a PRE copy of the
expression (the -dG dump's "copying expression ... to reg") is undone by
the next copy propagation. `u = expr; OPAQUE(u); n = u;` keeps both:
the copy reads the asm's output, which combine can't fold into, and CSE
no longer has `n` and `u` equal past it, so the block reads `n`, and
`u`'s pseudo, set again after the join, gives the computation its saved
register. `KEEP_LIVE(u)` instead of `OPAQUE` (no write) leaves CSE
rewriting `n` to `u` (13 aligned); an `OPAQUE(n)` after the copy as
well is 1 off, and the later uses written through `n` 14. **Case:** chunk_16's `CobjetMotoHumain::Turn` (group D41c), the spin
arm's `&b->m_turnDir`: 2 aligned (1348 of 1349) to matching, its later
uses written `&b->m_turnDir` (GCSE then gives them `n`'s register).

**Values computed from a variable before its copy is made: the loaded
value stays CSE's head.** Where the original computes something from a
loaded value and something else from its copy (the width from `x0`'s
`$t5`, the frame from the copy `lx`'s `$s2`), and the copy lives longer
than the value, CSE makes the copy the class's head as soon as it sees
`lx = x0;`, and every later read of `x0` in its block reads `lx`. Write
the computations that read the loaded value before the copy, in the
same block: `w = x1 - x0; h = y0 - y1; lx = x0; ly = y0;` and only then
the tests of `w` and `h`. sched1 keeps the copies before the subtractions
and reorg fills the first test's delay slot with `h`'s `subu`, as the
original's. The copies set after the tests (another block) or between a
value and its test don't give that. chunk_69's `MenuBdVitesseDraw`
(group D54, with one variable for all three loops and two `do`s dropped,
122 to 62 aligned).

**A copy and a step from it, back into the source's register: both
pinned, the step behind `OPAQUE`.** Where the original copies a pointer
and steps the pointer from the copy into the source's own register
(`addu $a2, $v1, $zero; addiu $v1, $a2, 8`), plain C steps the source
from itself (`addiu $v1, $v1, 8`). The pass is CSE: a copy joins its
source's class, and cse.c's `make_regs_eqv` makes the copy the class's
head (what later reads are rewritten to) only when the source is a hard
register, or when the copy lives past CSE's block and longer than the
head; otherwise `r = p; p = r + 2;` becomes `p + 8`. (The second way
works too: a copy declared at function scope and used in both loops
kept `r` as the step's base, but as a global pseudo global alloc gave it
the dying source's register, the copy's preference, and the copy went.)
What matched: `register u32 *p asm("$3")`, `register u32 *r asm("$6")`
in the loop body, then `r = p; p = r + 2; OPAQUE(p);` (match.h). CSE
never rewrites a hard register, so the step reads `r`; a store into a
hard register variable is expanded through a temporary (`t = r + 8; $3
= t`), and without the `OPAQUE` CSE moves the later reads of `p` onto
`t`, which then took `$a3`. With them on `$3`, `t` dies in the copy to
`$3` and local alloc's suggestion gives it `$v1`. Each piece is needed
(no pins 2 off, `p` pinned alone 12 aligned, `r` pinned alone 50, no
`OPAQUE` 60 by position). **Case:** chunk_68's `MenuCurveDraw` (group D35), which
D18 had matched with the copy and the step as two asm statements.
The same in chunk_70's `CardTask::DrawGaugeAt` (parked, 103 to 78 aligned): both
draw modes' steps come out as the original's, the second into a pointer
of its own (`q`, pinned to `$a0`, behind `OPAQUE`). D35b took it to 23
aligned and D35c matched it (issue-71-langimg-chunk70.md): there `r` works as a plain local with an `OPAQUE(r)` after the
copy (CSE no longer folds it into `p`), where pinning it to `$a1` had
moved sched1's parameter copies at the entry and, born right after the
next link, kept that link's temporaries off `$a1`. In chunk_58's
`StartLights::Draw` the first area's two copies of the packet (one for the
link, one stepped in place) come from the same tools: the link's pointer
`register u8 *pn asm("$11") = gPacketNext;`, and the step's
`register u8 *s asm("$3") = (u8 *)p; OPAQUE(s); s += 12; OPAQUE(s);`
(the first `OPAQUE` keeps the copy, which CSE otherwise folds, the
second keeps `s`'s temporary on `$v1`), and with `p` pinned to `$a2`
the step copies `p` as the original's. The link's temporaries are then
the original's too, but the function comes out one instruction longer
elsewhere and worse overall (61 to 69 aligned), so it isn't kept. (D35b:
pinning `$11` takes `$t3` away from reload in the whole function, so the
later links' reloads of the global move to `$t4`. The original's link
copy is a reload-inheritance copy of the memory operand, which a plain
`ADD_PRIM(gOt + 1, gPacketNext)` reproduces, but after the table's add
instead of in its load's delay slot; issue-59-langimg-chunk58.md.)

**A store made twice.** When the original stores the same field twice
with no read between (chunk_02a's `Cobjet::Init`: `m_38` and `m_3C`
cleared before and after the flags), flow's life analysis deletes the
first store as dead. A `volatile` lvalue for the first pair keeps it
(`*(short *volatile *)&m_38 = 0;`; note the `volatile` after the `*`
for a pointer member). Taking a pointer to the field doesn't, because
CSE folds the offset-0 store back onto `this`. Before reaching for
`volatile`, try a store to another field between the two: flow's dead
store check forgets the first once any other memory is written, and the
scheduler then puts the two side by side again. chunk_06's
`Particles::Emit` stores each ramp's step twice (the difference, then the
difference divided) with the ramp's shift between them: written `step =
a; shift = 16; step = (a << 16) / m;` all four pairs stay, as the
original's (`--fields` showed the three written `shift; step; step` with
one store each).

**A reference that tips two equal priorities.** Two variables with the
same reference count and lives a few insns apart get their saved
registers in the order of the shorter life; when the original has them
the other way round, one more reference to the other is enough. In
chunk_06's `Frustum::ScanTriangles` `z0` and `z2` had 39 references each and lives
of 161 and 162 (`tools/regprio.py`), and `__asm__("" : : "r"(z2));`, an
input-only empty asm right after the vertices' rotation, swapped them
into the original's `$s3`/`$s2` and matched the function. Where it goes
matters only for scheduling (other placements were one insn longer); no
plain C was found that adds the reference (CSE folds copies and
rewritten tests back to the same RTL).

**An asm's address as memory operands: one reference per word.** An
asm that reads five words off a pointer through one `"r"(m)` input
counts as one reference to the pointer; the same asm with each word as an
`"m"` operand (`"m"(((int *)(m))[0])` to `[4]`, printed `0($s5)` to
`16($s5)`, the same instructions) counts five, and weighted by loop depth
that moves the pointer up global alloc's order. chunk_58's
`MapMarker::Sort` (group D36): the original keeps `&r` and `&r2` (the
rotation's matrices, hoisted out of the loop) in `$s5`/`$s4` and gives the
kind's mask (-16, also hoisted) no saved register: it takes `$t2` with
caller-saves around the loop's two calls. With `"r"(m)` each pointer had
3 references and priority 190 against the mask's 870, so the mask took
the last saved register and the pointers the stack. With the `"m"`
operands and the pointers set at the loop's top (`MATRIX *pr = &r;`; loop
moves both out, `pr` as a copy of the scaling's `$a0`) they had 11 and
the mask got the original's save and restore. The constraint is also the
honest one: the asm reads memory the pointer points to.

The same form on the function's `GTE_SET_LIGHT_VA(b->m_34)` (group
D36b) made the reloaded pointer a pseudo of its own, the original's
`$v0`, where the `"r"` input had folded it into `b`'s dying `$s1` (38 to
32 aligned).

Where it did nothing (group D36b's sweep, each macro and then each call
site in `"m"` form, measured with `tools/try_func.py --aligned`): the
pointer has to be one whose register or priority is what's wrong.
chunk_63's `Anim::DrawKind1` (10) and `Anim::DrawKind1Lit` (59) and chunk_62's
`Anim::DrawKind0` (249) read `GTE_SET_RT_V`/`GTE_SET_LIGHT_M` once, outside
any loop. There the extra references only push the matrix's pointer up
the order (`Anim::DrawKind1` 10 to 132, `Anim::DrawKind0` to 256). Their
`GTE_LWC2`/`GTE_SWC2` read or write one word, so `"m"` adds no
references (unchanged, or worse with `"=m"`: 59 to 311). chunk_07's
`Particles::Draw`: `GTE_SET_ROT_VA` 98 to 106. chunk_04's
`CollFace::InsideLocal` (5): unchanged. chunk_64's `Pose::Blend4` has no
GTE macro reading memory. chunk_18's `CrashBody::Move`/`CrashBody::Contact`,
chunk_43's `MotoAi::Ground`, chunk_06's `Particles::Emit`, chunk_16's
`CobjetMotoHumain::Turn` and chunk_30's `CModuleMr3::CameraFollow` have no GTE code at all (no
`cop2` instruction in their `.s`).

**An insn between two neighbours: local alloc's widened lives.** Under
`INSN_SCHEDULING` local alloc first tries each block-local value with its
life stretched over the insns next to it (so that sched2 has room), and
gives it a register none of them use. A value with one reference (an
asm's unused output, a remainder) goes last, so it takes what its
neighbours leave: chunk_52's `Model::DrawSprite` has its last `MULSHIFT`
right before `GTE_SET_ROT_VA`, whose `$v1`/`$a0` clobbers then reached the
`MULSHIFT`'s unused temporary, which took `$a3` for the original's `$v1`
(found by clobbering one register at a time: with `$4` alone it took
`$v1`). `OPAQUE(k)` (match.h) on a value live there, between the two, is
one more insn that emits nothing and isn't a scheduling barrier, and the
temporary took `$v1` (6 off to a match). An `__asm__ volatile("")` there
moves the register too, but stops sched2 moving insns across it.

**A multi-operand GTE `asm` split into single moves: one insn more
between two neighbours.** The widened lives work both ways. A value
allocated before marks its register over its widened life, and the value
allocated now tries its own widened life first and keeps whatever
register that finds. It only falls back to its exact life when nothing at
all is free. So two values one insn apart can't share a register even when
their real lives don't touch. chunk_02d's `CobjetModel::DrawPrim` had `div` (its
divisor `$a0` dying there), then `GTE_SET_ZSF` (both quotients), then
`tx`'s load. Both widened lives reach the asm, and `tx` took `$a3` for the
original's `$a0`. Clobbering `$7` there gave `$t0`, not `$a0`, which showed
that `$a0` was taken over the whole widened life. The ZSF as two
`GTE_CTC2`s put the second `ctc2` between them, and `tx` took `$a0`. The
translation as three `GTE_CTC2`s (instead of `GTE_SET_TRANS`'s three
inputs, which all die at once) then let the three reads stay in source
order with the original's `$v0`/`$v1` for `ty` and `tz` (7 off to 0, and a
sweep `do` dropped). When a register is lost next to a multi-operand
`inline_c.h` macro, try it as single moves before reaching for `OPAQUE`.
chunk_04's `CollFace::PushOut` (eight `ctc2`s in one asm, two of the inputs
in each other's registers) matched with the light matrix's five as
`GTE_CTC2`s, after which the zeroing order and a load order that the one
asm had made worse could follow the original (6 aligned to 0). An asm
with its operand in a register a later value wants can be split too:
chunk_07's `Particles::DrawLines` has `GTE_SET_ROT_VA` (hard `$v1`/`$a0`, the
matrix address an input) right before the lens's load, and only with
its last two `ctc2`s as asms of their own (no inputs, so the address
dies two insns before the load) did the address get the original's
`$v0` (22 to 16 aligned; one split off wasn't enough). Check with
`tools/regprio.py --local` that it's a neighbour: chunk_07's
`Particles::DrawStreaks` lost the same `$v0` to a value of higher priority in
local alloc, and the split made it worse. Splitting also lengthens, in
RTL insns, the life of every value set before the asm and used after it,
which lowers its global priority: both of chunk_07's twins matched with
the rotation as ten asms and the translation as three `GTE_CTC2`s, which
put their loop counters (set first, live to the loop's end) below the
camera's position as in the original ("Two parked twins" below).
A constant input to a split `GTE_MTC2` can become a reload (a register
nobody else uses, a saved one when the `$t`s are taken): chunk_04's
`CollFace::Height` got the IR's 0 in `$s0`, three instructions more. A
variable set to 0 right where the original loads its 0 (`dy = 0;`
between `dx` and `dz`) is a pseudo of its own that local alloc gives the
original's `$a1`; given to the three-operand `GTE_SET_IR` the same `dy`
is folded back into the constant (23 to 10 aligned). The other way round
in chunk_02d's `CobjetModel::DrawPrim`: constants for all the vertices' words
(`GTE_MTC2(0, 1)` ...) are one CSE'd 0 still live in a later block, as
the original's `$t1`, where a variable set to 0 isn't.

**A copy GCSE propagates away.** `r = T;` where `T` is a temporary (a
`?:`'s result) and `r` is read again in a later block: GCSE's copy
propagation replaces `r` there by `T`, and then CSE the reads in `r`'s
own block, so the copy goes and the function is one instruction short.
The original keeps it (`addu $v1, $a0` after the arms). No plain C
kept it in chunk_10's `CobjetMotoHumain::EngineTorque` (an inline's return value, an
if/else into a variable copied back, the minimum through an inline);
`OPAQUE(r)` (match.h) right after the assignment does, and matched it.
`-fno-gcse` keeps it too but changes the rest of the chunk. The plain
form (group 1n) takes the minimum into `r` itself, `r = r < x ? r : x;`,
and uses `r` after: the minimum's arm is then a new value of `r`, so
`r = T` no longer reaches the later use and the copy stays. Written `if
(r > x) r = x;`, or into a variable of its own (`m = x < r ? x : r`,
`m = x; if (r < x) m = r;`), it is one short again.

**A byte's copy kept: the copy into a `u8`.** When the original loads a
byte into one register and copies it into another for the body (`lbu
$t0; addu $a3, $t0`, the loaded one tested later), `ca = t;` between
two ints is a register copy, and when the same copy reaches a use from
every path (before a loop and at its bottom), GCSE's copy propagation
reads `t` there and the copies go. With `ca` declared `u8` the copy is
a zero extension of a subreg, which copy propagation doesn't touch;
combine then sees the byte's upper bits are clear and makes it a plain
move again (`addu`), after the propagation. the sound engine's
`Dir::Compare` (group D27, 14 to 4 aligned, then a match with the
`OPAQUE` below): `t = ca = *a;` before the loop, `t = *a; ca = t;` at
its bottom (chained there, 14), `cb` set the same way from a load of its
own. `OPAQUE(ca)` after each copy kept them too (7), but an asm insn
between the copy and the branch keeps reorg from putting the copy in the
branch's delay slot, where the original has it.

**An int copy carried round a loop: pinned, so copy propagation leaves it
and reorg puts it in both slots.** When the original copies a value before
a loop's first test and again at its bottom, both in the branches' delay
slots (`addu $a0, $s3` there, then `addiu $s3, $a0, 1` in the body), the
C is `q = pt; if (!test) do { pt = q + 1; ...; q = pt; } while (!test);`,
but between two int pseudos GCSE's copy propagation sees `q == pt` on both
edges into the loop and steps `pt` in place (one instruction short).
`OPAQUE(q)` after either copy keeps it but keeps the copy out of its
branch's slot (an asm between them; the entry's slot then takes the exit's
first instruction, one instruction more). A pin (`register int q
asm("$4") = pt;`, the original's register) is not a pseudo, so copy
propagation skips it, and with the copies plain reorg fills both slots
from before the branches. chunk_42's `MotoAi::Steer` (group D44b): 8 to 4
aligned, then a match with the two below. Check `-fno-gcse` first: if the
copies come back with it, it is copy propagation.

**A value both arms of a `?:` start with, computed before an earlier
test: PRE, stopped by `OPAQUE` at the loop's top.** `LOWER(ca) ==
LOWER(cb)`, where `LOWER(c)` is `c in range ? (s8)c + 0x20 : (s8)c`:
GCSE's PRE computed `cb`'s `sll` by 24 (the start of both arms of `cb`'s
`?:`) once, before `ca`'s range test, in a register free there (`$a3`),
and reorg hoisted it into that test's delay slot. The original computes
it in each arm into `$v0`, and reorg merges the two into `cb`'s test's
slot. `OPAQUE(cb);` as the loop body's first statement gives `cb` a new
value there, so the shift isn't anticipated across `ca`'s test, and
the sound engine's `Dir::Compare` matched (group D27). `-dG` shows the new
pseudo and where PRE inserted it.

**A flag set in each arm, so that the arms' tails merge.** When the
original has several arms that end in the same code (a copy from a
different source) and jump into the last arm's copy, the arms need the
same registers for cross-jumping to merge them. chunk_12c's
`CobjetMotoHumain::GroundForce` set `on = 1;` once before an inner `if`/`else` of two
copies, and a third arm set it in its own block. The third arm then took
other registers, and only the first two merged. With `on = 1;` written
in each of the inner arms all three were alike and merged into the
third's tail, as the original (167 to 84 off).

**A product apart from its operand needs both arms to mention it.** In
`ModelTable::SetZScales` the original shifts the pitch into `$v1` and multiplies
into `$a0` in both arms of an if/else, so they're two variables (`p`
and `k`). With `k = p * b;` and `k = p * a;` as the arms, GCC's jump pass
turns it into `k = p * a; if (...) k = p * b;` (the multiply moves before
the branch). Written `k *= b;` the arms mention `k` and stay put, but
then `k = p` makes them one register. `k = p; k *= b;` in one arm and
`k = p * a;` in the other gives both the original's registers and shape.

**Variables reused for a second product.** chunk_68's `VecLengthSqShr`
sums three squares, each a `mult` in an `asm` writing a low and a high
word. With six product variables (one pair per square) it was 23 off;
the original reuses registers for the third square's words, and with the
second square's low word and high word taken again (`SQR64(l1, h2, ...)`,
the high sums kept in `h1`: `h1 += h0; h1 += sl < l0; ... h1 += h2;`)
it's 16. A small script that compiled every combination of which
variables are reused found it; when the original reuses a register for
a second value, try reusing each variable that is dead by then.

**Every valid assignment, not pairwise merges.** The greedy merges took
`VecLengthSqShr` to 3 off and stalled there: the last two registers
needed two values to change variable at once. What matched it was a
spec generated by a small script: the function written as a list of
statements over values (each `SQR64`'s two words, each sum, each
carry), each value given in turn either a fresh variable or any
variable whose values are all dead by then, the high words fixed to the
variables they already had (1057 variants with up to six low-word
variables, a few minutes at `-j1`). The winner: the first and third low
words in one variable and the second low word and the result in
another, exactly the original's register groups (`$t0`, `$v0`), which
the pairwise sweeps couldn't reach from the old grouping.
chunk_65's `Vrm::Load` went from 13 to 3 aligned the same way, with
one more axis: the position of one load (`h[1]`) crossed with the
assignments. At the old position no assignment got under 9; moved up
right after the store before it, one gave every register. Cross the
assignments with the few placements of a load the original shows early;
then sweep the remaining statements' placements alone, with the
assignment fixed (3 to 2 there).
chunk_68's `VecLengthSq` (4 aligned, every earlier sweep pairing the
carries with the low words they are computed from) matched the same way
in two rounds of a few hundred variants each: each carry in the *other*
low word's variable (`l2 = s < l;`, then `l = tl < s;`), the third low
word fresh. Don't fix a value to the variable its operands are in.
Where it doesn't reach: chunk_07's `Particles::DrawStreaks` (1153 variants),
`Particles::DrawLines` (756), chunk_05's `Track::LinePos` (201) and
`TrackPlaceBike` (300) found nothing (group 1aj). What's left in them is
global alloc's order among values live through the whole loop (the
camera's position and the counter) or a spill, and no assignment of the
short-lived values around them moves that. Use it when the registers
that differ belong to values that could share a variable.
Nor where the difference is only the order of a few
instructions with every register already right (chunk_35's
`CModuleMr3::BikeEffects`, a sched2 tie that a small alias fixed), or registers that come from the
scheduling of loads and stores (chunk_28's `Race::SettingsFromMenu`). About 5400
variants over six functions (group 3ah, written up in their chunks)
found nothing there. The sweeps are cheap, though (a few minutes per
thousand at `-j1`), so they are still worth a run before the permuter.

**A load's copy kept by setting its variable again later.** chunk_68's
`VecSetLength64` (and chunk_67's `VecSetLength`) loads each of three
components into a variable, copies it (`a = v->vx; x = a; a = ABS(x);`)
and the original keeps every copy; GCC kept two of the three, and which
two depended on which variables were set elsewhere. The first block's
copy stayed only while its variable `a` was also set in the third block;
setting it there through the abs cost the third block's own copy. What
kept all three: the earlier blocks' variables reused for the halving
before them (`r = v->vx >> 1; b = ...; a = ...;`), each block's abs back
into its own load's variable, and the call's result in each else
through `a` (`r = a = MathShlDiv(...)`, from a `-j1` permuter run). So
when a copy disappears, try giving the load's variable another set (or
a longer life) in a later block, in a statement that is otherwise
neutral.

**Split every value, weight, then merge: a two-stage sweep for local
alloc.** When a block's registers are all that differ (the `SQR64` sums
of chunk_68), first give every value a variable of its own and sweep the
subsets of its statements in `do { } while (0)` (`tools/sweep.py edits`
with a spec that generates the 2^n variants, a few operand orders
times). Then, from the best few, sweep every merge of two variables the
original's registers put together (rename one into the other, where the
first is dead before the second is set). `VecLength` went from 11 to
2 off this way, though neither stage alone came near: the merges on the
old code or the subsets on the merged code found nothing better. Write
the original's register groups down first (which values share each
register); they give the candidate merges.

**A product's last step into a fresh register.** A multiply by a
constant expands into shifts and adds; local alloc ties each step's
result to its dying source, so the last shift stays in the register it
started in. chunk_38's `CModuleMr3::RaceEntryStep` has `len * 1000` end in `$v0` (the
call's result, free again) before the `div`, the quotient in `$v1`;
every one-expression form (`v = f() * 1000 / dt`, the product in a
local, `v = v * 1000 / dt`) kept the shift in `$v1`. Three statements on
one variable, `v = f(); v *= 1000; v /= dt;`, matched.

**A `do { } while (0)` to win a register in global alloc.** Two global
pseudos that don't conflict can end in one register: global alloc takes
them in priority order, and the second may pick the first one's. In
chunk_44's `HudItem::MoveTo` the leading-zero count (4 references over 6)
came after the shift (8 over 13, `tools/regprio.py`) and took its
`$a3`; the original has the count in `$v1`. `do { } while (0)` around
one of the count's uses (`sx = 30 - lz;`) weights its references up a
loop level, puts it ahead of the shift and gives it `$v1` (5 to 2 off).
Wrapping the other branch's use instead made it worse: try each use.
That `do` was later replaced by plain C (below): when the register a
global pseudo should get is one a conflicting pseudo prefers, take it
out of global alloc instead.

**A sweep's `do` is also a block boundary.** The loop's labels end the
basic block, and neither scheduler moves an insn across one, so a `do`
that won a register can cost the schedule: a load the original
hoisted above it stays below, a load delay goes unfilled (one `nop`
more and every later instruction one along by position), and two arms
that end alike may cross-jump. When the build is a few instructions
longer than the original, or the aligned diff shows the same insns in
another order around a `do`'s statement, drop the `do`s one at a time
(`tools/sweep.py edits` with one variant per `do`) and take the
position count: group 4aa's `Font::Draw` (226 built to the
original's 225, 141 off to 64), `Shadow::Update` (293 to 290: the next
call's argument loads stayed below a struct copy), `Shadow::Init`
(281 to 276: a loop's increments left their load delays) and
`Display::DrawArea` (124 to 122: the tails merged). The aligned count can
rise a little as the registers the `do`s bought go.

**Preferences and global alloc's first pass: move the pseudo to local
alloc.** Global alloc's first pass for a pseudo skips the registers that
pseudos conflicting with it prefer (a preference comes from an insn
whose output can share the register of an input that dies there). In
chunk_44's `HudItem::MoveTo` one count `lz` for both branches had to get
`$v1`, but `oy` (dying in a `sllv $v1`) preferred `$v1`, so the count
took `$a3`. With `int lz;` declared in each branch, each count lives
only in its block, local alloc places it (local alloc ignores those
preferences) and it gets `$v1`. Together with one variable for both
distances (so x's distance becomes a global pseudo and stops losing
`$v0` to the block-long constant 30), it matched (2 off and a `do`, to
0).

The same skip can hold a pseudo off a register even when it outranks the
one that prefers it: chunk_55's `Font::DrawEditing` has its last entry's
index `z` prefer `$v1` (the shift `z << 2` is a block-local temporary,
local-allocated first to `$v1`), so the length, which the original keeps
in `$v1`, took `$a0` whatever its priority. Shifting the pseudo itself
(`z <<= 2;`, the address as `(u8 *)ot + z`) leaves no temporary to
prefer; then the order of the two is priority (ties: the one declared
first). There the length needed two empty `__asm__("" : "+r"(len))` to
reach z's priority (12 to 7 aligned; a workaround, no natural reference
found). Check `;; N preferences:` before chasing priorities.

**A product that should share its first operand's register: make that
operand block-local.** Local alloc ties an insn's output to a dying
input that is itself block-local, trying the first operand, then (for a
commutative insn) the second. When the first operand is a global pseudo
the tie goes to the second; in chunk_33's `CModuleMr3::DrawCrouch` that was the
constant 0xB33 (`v * sc`, `sc` moved next to its use), so the product
and the constant shared `$a1`, which then kept `v` off it (28 aligned).
The original has `v`, the product and the shift in one register. Taking
the sum into a block-local `u` (`int u = v + q; u += ...; w = (u * sc >>
12) + 0x666;`) ties the product to `u`, leaves the constant its own
register (`$v0`), and the copy from `v` gives `v` a preference for `u`'s
register (6 to 0).

**One variable for two values read in turn.** chunk_57's `HudLayout::Draw`
reads a label's two parent indices, x's then y's, each tested against -1
and used as an index. With `px` and `py` as two variables, `py` took
`$v0`; the original has both in `$v1`. One variable `p` for both, the
second read written before the y alignment's read, matched (5 off to 0).
Reading `py` first on its own wasn't enough. When the original gives two
values with disjoint lives the same register, try one variable for both.

**A variable reused to leave a block's locals.** Local alloc places
the pseudos that live in one block first, by priority; a variable live
in more than one block waits for global alloc, which runs after and
takes what's left. When a short copy in the original comes out in the
last free register (`$a3`) and yours gets the first (`$v0`, a 2-insn
life ranks first), put it in a variable the function uses again later.
chunk_08's `RiderState::AnimFromInput` stores `st` as its angles' z: `zz = (short)st;
SVecSet08(&ang, in->m_70, in->m_72, zz);`, with `zz` the joint's z
further down, matched (8 to 0 off); the pointer, x and y then take
`$v0`, `$v1` and `$a2` as the original's.
The same works the other way, to let a global pseudo have a register a
block's local takes first: chunk_10's `CobjetMotoHumain::EngineSpeedStep` reads `rp[b->m_gear]`
with `rp` set in the `if`'s test (so global), and the gear's `<< 2`, local,
took `$v0` before `rp` could. `d = b->m_gear << 2; r = *(int *)((u8 *)rp +
d);`, with `d` the clamp's result further down, makes the offset global
too, and `rp` gets `$v0` (3 to 0 off). The index itself in `d` (`rp[d]`)
wasn't enough: the `<< 2` was still a local of its own.

**Zeroing moves' order picks registers.** Several variables set to 0 in
one arm of an `if` and computed in the other are global pseudos of nearly
equal priority; the arm's order changes their live ranges by an insn or
two. chunk_04's `CollFace::PushOut` gives five light words the original's
registers only with `bk1 = 0;` written first (23 to 18 aligned), though
the moves then come out in that order (5 instructions off for 10 fixed).
`tools/regprio.py` shows the margins.

**One variable split in blocks to lose a register.** The other way round:
one variable reused for several values sums their references into one
pseudo, which can outrank a value that should come first. chunk_46's
`SceneSoundVoice::Setup` computes four random values one after the other in `x`
(16 references over 28 insns, priority above the definition's 22 over
72), and `x` took `$s0`; each in a block of its own (`{ int x = d->m_30;
... v->m_20 = x; }`) gives four short pseudos below the definition, which
gets `$s0`, all four sharing `$s1` (56 to 27 off).

**A bit-field's extraction: `srl`/`andi` or `sll`/`srl`.** GCC 2.91 reads
an unsigned field below the top bits as a shift right and an `andi`
(`(x >> 22) & 0x1F`). The original's `sll 5`, `srl 27` comes from a
signed field read masked: `int c1 : 5;` read as `o->m_1C.c1 & 0x1F`
(the same `HudLayout::Draw`; its top field `c2`, read the same way, stays
one `srl 27`).

**A clamp written back into its own variable gives the copy.** chunk_10's
`CobjetMotoHumain::EngineTorque` clamps a quotient and takes a minimum of it; the original
computes the clamp into a temporary and copies it back (`addu $v1, $a0`)
before the minimum. Clamped into a second variable (`int k = r < 0 ? 0 :
...`), GCC writes the arms straight into `k` and is one instruction
short; `r = r < 0 ? 0 : r <= 0x1000 ? r : 0x1000;` (the same variable on
both sides) keeps the copy, and the registers after it fell into place
(127 to 10 off).

**A local's address passed through an inline isn't kept.** A call's
`&local` argument is computed into a pseudo, and CSE makes every later
`&local` in the block a copy of it, so across calls it sits in a saved
register. The original sometimes has `addiu $a0, $sp, N` at each call
instead. Passing the address through an inline function does that: the
same calls in `static inline void XformPoint(MATRIX *m, Vector3 *v, Vector3
*r) { VecRotate(m, &v->vx, &r->vx); VecAdd(&r->vx, m->t); }`
load `&a` into the argument registers each time, and a one-call inline
(`RotationOf(&m, &ang)` for `MatRotationSV` (0x80022CD4)(&m, &ang)`) leaves the later `&m`
to a pseudo of its own, set where the original sets it (chunk_08's
`RiderState::AnimFromInput`, 12 to 8 off, and the instruction count right). A
pointer variable for the address (`pm = &m`) doesn't help: CSE merges
it with the first `&m`.

**A saved register skipped because a block's local took it.** Global
alloc never gives a pseudo a hard register that local alloc used in a
block where the pseudo is live (the `.greg`'s `;; N conflicts:` line ends
with those hard registers' numbers: 16 to 23 are `$s0` to `$s7`). So when
a long-lived pointer comes out one saved register low (`$s3` for `$s4`),
look in the original for a block that keeps one more address in a saved
register across its calls than yours. chunk_13's `CobjetMotoHumain::GroundContacts` passes
`&t` straight (`addiu $a0, $sp, 0xA8`) where the original holds it in
`$s3` from before the block's second call; `Vector3 *pt = &t;` declared
at the block's top and used for the call and the copy after it makes it
a local pseudo there, and the bike's pointer moved to `$s4` with most of
the function's registers after it (482 to 183 off aligned). The same
`pt` assigned just before the call it was needed at, rather than at its
declaration, did nothing.

**CSE makes a hoisted address a copy only when it knows the value.** A
loop's invariant `&p->m_n2` hoisted before the loop is `p + 0x2C` again
unless CSE, in the block it lands in, knows a register already holds
it; then it's a copy of that register (`addu $s0, $s6`). After an
earlier loop that block starts past a label and knows nothing, so the
variable that holds it has to be set again there: chunk_05's
`TrackPlaceBike` writes `n2 = &p->m_n2;` (already its value) just before
the second walk.

**A parked function's sweeps can stack.** In the same function no single
change helped on its own: declaring the table small made it worse (31 to
88 off) until the branches were laid out like the original's (11). Keep a
variant that fixes the part it's aimed at even when the count goes up,
and sweep the next part on top of it.

**An inline's arguments: write the body out.** An inline taking a value
the caller reads from memory gets a pseudo of its own for the parameter,
which can take the register the original gives the caller's value (or
the other way round). Written out at the call, the same expressions in
place of the parameters, the registers come right. chunk_18's
`CrashBody::Collide` (18 off, registers only, to matching): `acc.x =
Max18(acc.x, a.x)` with `Max18(m, v)` returning `AbsInt(v) > AbsInt(m) ? v :
m` had the old maximum and the new value in each other's registers;
`acc.x = AbsInt(a.x) > AbsInt(acc.x) ? a.x : acc.x;` matched. chunk_17's
`CobjetMotoHumain::UpdateObject` (20 to 4 off): an inline scaling three fields by `k =
b->m_470` with a shift of 12, as three `MULSHIFT(b->m_10C, b->m_470,
12)` lines (the field read in each, the shift a constant), gave the
original's copy of the factor and its one register for the shift. Try
it on any inline whose parameters' registers are the ones off.

**A constant in a saved register across a call.** chunk_29's
`Race::PostModules` sets `$s0` to 1 in the delay slot of a call, and only the
next switch's compare with 1 (`beq $a1, $s0`) uses it. A local set to 1
before the call and read once after it (`one = 1; ... case 0: n1 =
one;`) gives that: the switch's compare reuses the register that holds
the equal value. The local has to be read: with no use the 1 is made
again at the compare (212 to 61 off).

**A saved register that holds nothing across a call is a reload
register.** chunk_64's `Backdrop::DrawFace` loads the first point's address
and, later, a plane's first word into `$s7` and uses each at once; no
call is in between. `-dg` (`gccdump.greg`) shows the load as a reload
insn (a high insn number) into hard register 23: the pseudo got no
register and is loaded where it's used. What makes it: the value is
an asm's input used once, so combine folds the load into the asm's
operand, and reload loads it into a spill register (`Spilling reg 23`
in the `-dg` dump). The plane's word is `y = pl[0]; GTE_CTC2(y, 16);`;
the first point's address feeds two `lwc2`s, and written as
`GTE_LWC2(0, 0, *pts); GTE_LWC2(1, 4, *pts);` each asm gets its own read,
reload loads it once into `$s7` and inherits it for the second, as the
original's (the last step of the function's match). Loaded into a
variable first, it got `$v0`.

**A shift that is its own operand: `a <<= 16; b | a`.** GCC puts the
more complex operand of a commutative operation first, so `b | (a << 16)`
and `(a << 16) | b` are both `(ior (ashift a 16) b)`, and local alloc
ties the `or`'s result to the shift's register. When the original's `or`
has the low half's register as its destination and first operand (`or
$v0, $v0, $v1` with the low half loaded into `$v0`), shift the variable
in place first: `a <<= 16; GTE_SET_V0(b | a, e);` is `(ior b a)`, and the
result shares `b`'s register (chunk_62's `AnimChannel::IkTurnTwoBones`, with the
`mfc2`s' variables then swapped to match: 9 to 0).

**A value first set where it's declared is live from there.** chunk_57's
`TrickMsg::Draw` has a short-lived copy of `i * 4` (made by CSE for the
second read of `h->m_7C[i]`) that the original keeps in `$s3`, later
reused for the font index `f`. Ours spilled the copy: `int f = 1;` at
the top of the block made `f` live across the copy's whole life, so they
conflicted. `f = 1;` written inside the branch that uses it (after the
test that reads `m_7C[i]`) frees the register (144 to 32 by position), and
then `f`'s shorter life gives it the higher priority over `y` that the
original's order needs (`y = y + 3; y += *d;` as one `y += 3 + *d;`, two
references fewer: 12 off). `tools/regprio.py` shows both: a spilled
pseudo with a low priority, and the pseudo that took its register.

**A table index as a byte offset.** For `(&gRaceFont0)[f]` GCC set up the
table's address before `f * 4`; the original computes `f << 2` first.
`*(int *)((char *)&gRaceFont0 + (f << 2))` gives that order (3 to 0,
`TrickMsg::Draw`). Likewise `(u8 *)h + (i << 1) + 0x08` for `&h->m_08[i]`
gives `h + 2i` with `h` as the first operand where the original has it
(`TrickMsg::Place`, 37 to 32 aligned).

**A fresh pointer for a last use.** `AnimChannel::IkTurnTwoBones` reused its loop's
matrix pointer `m` for one last `m = c->m_10; m->t[0] += px; ...` after
the loop; the original has a different register there (`$a1`, the loop's
is `$t0`). A block-local `MATRIX *t = c->m_10;` is a pseudo of its own
(local alloc gives it `$a1`): 16 to 9.

**An or after an if/else that loads.** chunk_60c's `WorldView::MakePackets` loads a
colour in one of two arms and ors a shifted code into it; the original's
`or $a2, $a2, $v0` has the load's register. `c0 = f->m_08 | (code << 24);`
in each arm (or `code <<= 24;` first, see above) gave the `or` the
shift's register; the load alone in each arm and `c0 |= code << 24;` after
the join keeps `c0` one pseudo, set by the loads and then or-ed in place
(with the mask then computed right after it, as the original orders it:
181 to 64 by position, and to 50 with the same in the other flat case).

**Block-local values take their registers first.** Local alloc runs before
global alloc, so a value whose whole life is one basic block gets the
first free register before any pseudo that crosses a branch is
considered. When the original's register for such a value is one a
global pseudo has (`WorldView::MakePackets`'s shaded cases: `c0 = c[0]` in `$a0`,
the mask, used after two `if`s, in `$v1`, ours with `c0` in `$v1`), the
original's value was global: a `do { } while (0)` around it (which splits
the block) gives exactly the original's registers, though there it also
changes the schedule. `tools/regprio.py --local` lists each block's local
pseudos with the registers they got.

**An index bumped in a variable of its own.** chunk_59's `WorkBuf::DecodePicture`
ended its strip loop with `bs += tab[++i] >> 2;`, and loop.c made
`&tab[i]` a giv stepped by 4 and the mask's row (`(u8 *)mk + i * 2 + 0x34`
inside the loop) another, both spilled: four instructions too many. The
original computes `i + 1` into a register, indexes with it and copies it
back to `i`: `int ni = i + 1; bs += tab[ni] >> 2; i = ni;` gives that
(the index's uses are then of `ni`, not a giv of `i`), and `(u8 *)mk +
(i * 2 + 0x34)` keeps the row's offset one value added to `mk` (198 off
to 2, then operand order to 0).

**A scalar global's read moves past struct stores.** GCC 2.x's alias
check (`fixed_scalar_and_varying_struct_p`) takes a scalar at a fixed
address for one no store into a struct or array can reach, so the first
scheduling pass moves its load freely around such stores; a struct
field or array element of a global stays ordered with them. chunk_58's
`StartLights::Init` read `extern short gStartLightSteps;` among stores into its
`Set58 *c`; the original's `lh` stays between the same stores, as an
array element's does: an alias `extern short D_800C8BACa[1]
asm("gStartLightSteps");` read as `[0]` (declared small, so still `%gp_rel`)
matched it. Since group 5ab the only declaration is `extern short
gStartLightSteps[1];` (the other reader indexes it from there), with no alias. The sign: a global's load where the stores around it would
pin it, while ours drifts (or a store drifts above it). chunk_57's `TrickMsg::Place` the same
(`gRaceFont1`, a pointer, loaded before the HUD's first store in the
original: 32 to 26 aligned). The same rule keeps a scalar global's value in
a register across those stores, where the original reloads it: chunk_58's
`StartLights::Draw` reads `gPacketNext` again for each link after the packet's
stores; through a one-field struct alias (`struct PN58 { u8 *m_next; };
extern PN58 gPacketNextLink asm("gPacketNext");`) in that function it does too, and
the build is the original's length (group D4, 101 to 88 aligned with another change).

The same rule for a store, and the symbol it names. chunk_17's
`Cockpit::Draw` (group D76) stores `0x9E` to `gEnvMapIndex` (a sprite's
first word) after a pointer-to-member copy into `v->m_model.m_draw`; the
original keeps it after the copy's two stores and stores it with its own
`lui $at` while `$a3` already holds the sprite's address. Through the
chunk's `int` alias it moved above the copy (a scalar); through the
sprite's struct alias it stayed in place but was stored at a `%lo` off
the high half CSE shared with the sprite's address (`sw $v1, 0($a3)`).
`((EnvMap *)&gEnvMapIndex)->m_index = 0x9E;`, through the plain C name, gives
both: a field, so it stays ordered with the struct stores, and a symbol
(`gEnvMapIndex`) other than the alias's (`*gEnvMapIndex`), so CSE shares
nothing with the sprite's address.

**A permuter's copy (`t = x; ... use t`): look for a variable used twice.**
When the permuter wins with a fresh copy of a block-local value, what the
copy changes is often only that the value now lives in a pseudo set in two
places: global, not local, so it leaves local alloc's ranking and the
other locals move. The original's reason is usually one variable for two
things. chunk_63's `Anim::DrawKind1` (group 4al): `k2 = sh; sc = 0x1000 <<
k2;` (13 to 10 aligned) is the model's shift kept in the variable that
later holds the clamped quotient (`sh = 0x7FFF000 / (sz + r); if (k < sh)
sh = k;`), the same 10 with no copy: the scratchpad's base then takes the
original's `$a1`.

- **One variable for several calls' results, to stay out of the
  registers a loop between them uses.** When the original keeps each
  of several `find()` results in `$a2` where one would take `$a0`, the
  results may be one variable: global alloc gives a pseudo one register
  for its whole life, so `f` takes the first register free over all its
  ranges, and a loop between two of them (chunk_34's `Race::CountRacing`, its
  count and pointer in `$a1`/`$a0`) takes the lower ones away. chunk_34's
  `CModuleMr3::RaceOver`: the menu keys 4, 1, 3 and 5 through one `f` (61 to
  53 aligned, group D34); one local per find gave each `$a0`, and the
  function's `e` (also live across a call) gave `$s0`.

**A global pseudo kept off a register: `CLOBBER_REG` where it lives.**
When a long-lived global pseudo (a pointer CSE keeps over many blocks)
takes a lower register than the original's and moves every other
allocation with it, look for what kept it off that register before a
change: global alloc gives it the first register it doesn't conflict
with, and one block-local value there (local alloc runs first) is enough.
chunk_34's `CModuleMr3::RaceOver` (group D34b): its race pointer, live over 229
insns, took `$a0` once a test read `gGameBonus` plain (one `lw` macro, as
the original's), where the table form's load had gone to `$a0` and kept
it in `$t0`. `CLOBBER_REG("$4")` at the top of the block after the test,
where the pointer is live and `$a0` isn't, gives it the conflict back:
`$t0`, and the function matched. Before the test, or ahead of the block's
first statement, the barrier moved code; put it where nothing schedules
across it.

The same, the other way round: **a block's constant pinned where the
original has it, so a global pseudo gets the register it took.** When a
parameter's copy (a global pseudo, used in both arms of a branch) takes
another register than the original's, look at each arm's block-locals
over its life: one of them took the register first. chunk_52's
`Display::DrawArea` (group D56, 48 to 36 aligned): `y`, live in both arms,
was left in `$a2` (no copy) because the second arm's tag constant
`0x01000000` had `$t1` while `y` was live; pinned in each arm to the
original's register (`register u_long tag asm("$6")` in the first, `$a3`
in the second), `y` is copied to `$t1` at the entry and `x` stays in
`$t2`, as the original's prologue, with no copy written in the source.
Pinning only one arm's constant was 47.

**A pointer pinned and kept from CSE, read through its plain copy too.**
A pointer pinned to a hard register (`register T *s asm("$6") = w;`)
makes CSE read through what it was computed from instead (`s->m_08`
became `0x48(rec)`); `OPAQUE(s)` after the pin keeps the reads on `s`,
but then everything is read through it. When the original reads some
fields through the folded address and some through the pointer, read the
first through the plain `w` and the rest through `s`. chunk_34's
`RecordCopy`: the words at `0x40(rec)`/`0x44(rec)`, the shorts off `$a2`,
with the first short's temporary pinned to `$a0` (in `$v0`, it left `$a0`
to the pointer). A branch's slot followed: the `m_F4` loop's `-1` set
into `$a2` went into its entry test's delay slot once `$a2` was no longer
live at the branch's target (reorg only fills a conditional branch's
slot from the fall-through with an insn whose register is dead on the
taken path).

**A table's `sll` ahead of its `la`: a small alias with the index
first.** For `gGameFlagPtrs[s]` (an array, split into `lui`/`addiu`
insns), the `la` came out ahead of the index's `sll`; written
`**(int **)((s << 2) + (char *)&gGameFlagPtrs_s)` with
`extern int *gGameFlagPtrs_s asm("gGameFlagPtrs");` (small: one `la`
insn), the `sll` is first, as the original's. Either alone was worse
(chunk_34's `CModuleMr3::RaceOver`, group D34b).

### Saved register order

- **One variable for every arm of an if/else-if chain.** When each arm
  of a long chain declares its own `Entry *e` and, in two of them, `e`
  outranks a bike pointer for `$s0` where the original has the bike in
  `$s0` and `e` in `$s1`, check whether the original's `e` is in the
  same register in every arm. If it is, declare it once at the top of the
  function: it is then one pseudo with the references and lives of all
  the arms, and its priority falls under the bikes' in each arm. chunk_24's
  `CModuleGameMenu::FillResultPages` (group D63, 56 to 15 aligned): four arms'
  `e` made one. Entries used only between two calls (the sprites',
  in `$a3`) keep their block locals.
- **A pointer set in two blocks, in one register (or one spill slot) in
  both: one variable, set twice.** A block-local pointer is local
  alloc's, and its hard register conflicts with every longer-lived pseudo
  across the block, which then skips it. When the original has the same
  pointer in the same saved register (or the same spill slot) in two
  blocks, with the register used for other things in between, declare it
  once above both and set it in each: one global pseudo, dead in the gap
  (global alloc doesn't count the gap, so its priority is high for its
  references). chunk_30's `CModuleMr3::CameraFollow` (group D71, 238 to 163
  aligned): three camera pointers so, the earlier block's locals down to
  the original's two, and the bike pointer back in `$s2`. It read worse
  alone (327); the other registers it moved then came back one at a time
  (block-local pointers for addresses the original sets ahead of a call,
  and copies written through the struct so that one pointer lost the
  references that put it ahead of another). Follow the registers, not the
  count, while doing this.
- **The other way round: one variable for two short uses, split.** Two
  pairs of loads (a sine and a cosine for each of two rotations) written
  into the same two variables are two pseudos with both uses' references
  and lives, and local alloc ranks them by both: each pair took the
  other's registers. Block locals for the second pair (`int c2 = ...;
  int s2 = ...;` around its call) give each use its own priority.
  chunk_48's `TrafficCar::Update` (group D49): its last 13 aligned to a match.
- **Every saved register one below the original's: reload took the
  first.** When each of ours is the original's next one down (our `$s0`
  its `$s1`, ...) and the original's `$s0` only ever holds reloads, reload
  spilled `$s0`'s pseudos to get a register: the original's free
  temporaries were fewer (a value in `$t8` that ours has elsewhere). Fix
  that value, not the pointers. chunk_64's `Pose::Blend4` (group D71, 271
  to 236): `t` pinned to the original's `$t6` put `0x1000 - t` in `$t8`,
  and the pointers, the reload registers and `ic`'s spill all came out as
  the original's. A destination stepped in a loop (`ed++`) that takes a
  register the original gives to a parameter can be an indexed one
  (`ed[i]`): loop.c's givs for it rank low and spill, as the original's
  two steps do.
- **Reload's spill registers: give the cheap register to the pseudo the
  original spills.** Reload spills the hard registers whose pseudos have
  the fewest references (a register nothing holds first; ties to the lower
  number) and evicts those pseudos. When the original's reload registers
  are `$t9`/`$s0` and ours `$s0`/`$s7` (ours has a pointer in `$t9`), the
  original's global alloc had put something cheap in `$t9`: a pseudo the
  original spills (here the loop counter, reloaded for its decrement).
  Raise that one just above the pointers, with fewer references than the
  other candidates' registers: chunk_64's `Pose::Blend4` (group D71b, 236 to
  189), the counter at 17 references through two `do { } while (0)`s took
  `$t9`, the pointers `$s0`-`$s7` and reload `$t9`/`$s0` as the original's.
  A variable that spans two loops where the original has one per loop
  (the flags pointer) can rank above a parameter the original keeps.
- **A count variable reused for a later loop.** When the original's saved
  register for a count also holds a later loop's counter (`lhu $s4, ...`,
  decremented in the same register), the source reused the variable: as
  one pseudo it has both loops' references (the gap isn't counted) and
  outranks pointers it otherwise sat under. chunk_62's `Anim::DrawKind0`
  (group D71b): the channel count reused for the model's faces, 8 to 16
  references, `$s4` as the original's.
- **A counter the original keeps, under a pointer it spills: a `do`
  around the increment.** Flow weights each reference by its loop depth,
  and a `do { } while (0)` is a loop to it. When a short-lived pointer
  (the loop's current channel, 10 references) ranks above a function-long
  counter (12) and takes the temporary the original gives the counter
  (`$t8`), wrap each `cnt++` in a `do { } while (0)`: each inner-loop
  increment gains weight, the counter goes over the pointer, takes
  `$t8`, and the pointer takes the register reload then spills, as the
  original's (spilled at 0x50, the frame size right). chunk_62's
  `Anim::DrawKind0` (group D71c, 284 to 179 aligned, 249 to 160 with the
  rest).
- **A copy of a value before a clamp.** When the original copies a
  value in a branch's delay slot (`andi $v1, $v0, 0x200; bnez $v1, ...;
  addu $v1, $v0, $zero`) and then clamps the copy (`slt $v0, $v1, $t4`,
  `addiu $v1, $s6, -6`), the source clamped a second variable: `int zc =
  z; if (zc >= len - 5) zc = len - 6;`. chunk_62's `Anim::DrawKind0`
  (group D71c, four clamps: 170 to 160, with a `v++` the original never
  made dropped).
- **A call-crossing local that outranks the original's first saved
  register: pin it.** When `tools/regprio.py --local` shows a short,
  busy local taking `$s0` ahead of longer-lived ones (a table's address
  and its + 2) that hold `$s0` and `$s1` in the original, no rewrite of
  the table's reads lifts their priority past it; `register long *t
  asm("$18");` on the busy one gives the others the original's order.
  chunk_48's `TrafficCar::Update` (group D49, 24 to 13 aligned): the pin is on
  `m.t` inside the inline that sets it, and it replaced the `OPAQUE`
  that had kept the copy from being folded into the frame address.
- **A parameter reused as a later variable.** When a saved register
  holds a parameter and then another value that never overlaps it, and
  global alloc gives a higher-priority value that register instead (the
  second value, a separate pseudo, didn't conflict with it), try the
  parameter itself as the second variable. chunk_46's `TrackSection::Walk`:
  `end`, the point before `pt`, is also the walks' previous point (`end
  = cur;` in each walk); as one pseudo it outranks `pt` and conflicts
  with it, so `pt` falls to the original's `$s7` (with its walks as
  `for (;;)` loops whose -1 is hoisted). Look for it when the
  original's register holds a parameter and a value of the same type.
- **A result set inside the loop.** A result stored once after a search
  loop (`while (p->hash != hash) {...} found = p;`) has few references;
  set inside it (`for (;;) { if (hash == p->hash) { found = p; break; }
  ... }`) the store counts at the loop's depth and the variable moves up
  global alloc's order. The boot executable's `Archive::FindEntry` matched with
  both of its searches written that way (the found entry and the
  archive's pointer, and the entry pointer and the count, had been
  swapped). chunk_72's `Archive::FindEntry` (a binary search and a linear one)
  matched the same way, the result set at each search's `break` (and in
  an `else` for the binary search's first probe); it also needed two
  `do { } while (0)` that earlier sweeps had kept dropped: they weighed
  the step's references as in a loop and kept it ahead of the parameter
  the original allocates before it. A sweep's `do` can be in the way
  once the real fix is in.
- **One pointer for two rows.** chunk_70's `MenuMotosOpen` writes two
  rows of cells in a loop; `*p->m_34[i]->m_38 = ...; *p->m_54[i]->m_38 =
  ...;` gave the cells and the index three other caller-saved registers
  (10 off), one pointer set again for the second row (`Cell70 *a =
  p->m_34[i]; *a->m_38 = ...; a = p->m_54[i]; *a->m_38 = ...;`) matched:
  one pseudo for both cells has twice the references and goes first in
  local alloc.
- **Packet pointers declared in the loop.** chunk_68's `MenuCurveDraw`
  builds three packets per tick in two loops; with one function-wide
  `u32 *q` for all of them, `q` lived through both loops and was global
  alloc's first, a register above the original's, and everything in the
  loops shifted (73 off aligned). One pointer per packet, declared in the
  loop body (`u32 *q, *p, *r;`: the line, the draw mode on, the copy),
  makes them block locals and gives the original's registers (2 off).
- **Two switch cases' coordinates as one variable: global after local
  alloc.** When the original keeps a short value in the same temporary
  in two kinds of a switch (`px` in `$t0`, `py` in `$t7`), and in one of
  them that register is the only one left over a block full of locals
  (`$a0`-`$t6`), the source had one variable for both: used in two cases,
  it is a global pseudo, and global alloc places it after local alloc has
  filled the block, so it takes what is left (block-local, it went in
  first and took `$a3`). chunk_61b's `SceneLayer::Draw` (group D93, 82
  aligned to matching): `int px, py;` at function scope moved the fixed
  kind's registers and the chain after them (the tile pointer, two
  constants) onto the original's. It only paid off once the fading
  body's statements were back in plain order: the do-whiles and moved
  stores that earlier greedy sweeps had kept for the old allocation were
  then in the way (52 aligned with them, 20 without).
- **One variable per arm when the arms' registers differ.** If the
  original keeps a value in different registers in an `if`'s two arms
  (`ms` `$v0`/`$t0` and `q` `$v1`/`$a0` in chunk_62's `Anim::DrawKind0`),
  the source declared it once in each arm. If declaring it per arm
  changes nothing, look for a later use that keeps the variable live
  over another value's register. There, the quad arm's last `swc2`
  through `q` came after the arm's two word stores, with those words
  loaded into locals first. That keeps `q` live over the second word's
  `$v1`, so `q` takes `$a0` and leaves `$a1` to `flag` (group D93, 76 to
  63 aligned, with a second `KEEP_LIVE(ff)`).
- **A global's register picked through a block-local copy.** A global
  pseudo can come out in a register other than the lowest free one: in
  the same function the triangle arm's `z` is in `$a1`, a dead `flag`'s,
  with `$a0` free. To get that, read the value into a block-local first
  (`GTE_MFC2(zt, 7); ... z = zt + b;`). Local alloc places `zt`, here
  in `$a1`, because its life is stretched over the neighbour that holds
  `$a0`. `z` is set from `zt` where `zt` dies, so global alloc gives `z`
  `zt`'s register as a preference. chunk_62's `Anim::DrawKind0` (group
  D93, 63 to 47 aligned; done in both arms, with `z` per arm).
- **Hoisted constants ranked by their stores' `do`s.** The constants a
  loop hoists are global pseudos ranked by `floor_log2(refs) * refs /
  live`. A plain constant has a REG_EQUIV note, so its live length counts
  double, while a computed one (`colw | 0x24000000`) counts once. A `do
  { } while (0)` around a store of one weighs its use as a loop's and
  raises it over the others. When the original's registers put the
  constants in another order, try the stores without their `do`s first.
  chunk_62's `Anim::DrawKind0` (group D97): with the model loop's three
  `do`s dropped, its five packet constants fall in the original's order
  (33 to 24 aligned).
- **A sum's temporary tied to the operand that dies in it.** Local alloc
  ties an insn's output to an input that dies there (`combine_regs`,
  trying each input in turn), so `b = z + b - m` puts `z + b` in `z`'s
  register. When the original reads `z` into one register and sums into
  another (`addu $v0, $a1, $v0`), `z` didn't die there. `KEEP_LIVE(z)`
  after the sum gives the sum a quantity of its own, and `z`'s longer
  life moves it off its neighbours' registers. chunk_62's `Anim::DrawKind0`
  (group D97, 10 to 4 aligned, in both arms of its model faces).
- **A block's value read into a global of the arm to get its register.**
  A block-local that takes `$v0`, where the original has `$v1`, can be the
  arm's global used for something else later. Read into that variable
  (`zc = f->m_uv23; ... zc = (u32)zc >> 16;`, `zc` being the clamp's
  `$v1`), the value is allocated with the global, after local alloc.
  chunk_62's `Anim::DrawKind0` (group D97, 4 aligned to matching).
- **A global kept off the asm outputs' register: pin it.** A variable
  set in both arms of an `if` and read after the join is a global
  pseudo, so local alloc places each arm's asm outputs (a `MULSHIFT`'s
  result and temporary) first, in the lowest free registers, and the
  variable can't have those over its life. When the original keeps it
  in the register an arm's asm output would take, pin it (`register int
  h asm("$3")`): the asm's outputs then skip it. A block-local for an
  asm input in that arm (`int a2 = age - d->m_mid;`) makes local alloc
  give the input a register of its own, and an earlyclobber output
  skips that one too. chunk_07's `Particles::Draw` (group D98, 45 to 39
  aligned with both).
- **Reuse a pinned variable where the original's register says so.**
  Once a variable is pinned, values the original keeps in its register
  later can be written into it: `Particles::Draw`'s product and half width
  into the pinned height (`h = scale * h; scale = h >> 15; h = w >> 1;`),
  the screen position into the ramp width `w`, the depth into the OT
  depth's variable (set twice, so global). Each write to a hard register
  also orders it after the reads of the old value, which kept the half
  width's `sra` below the product's `mflo` (group D98, 39 to 13 aligned).
  A reused variable that becomes global may no longer need its pin:
  `w`, pinned to `$a3` before, kept `$a3` free, and a local's sign
  extension then stopped taking the pin's register by suggestion (3 to 1).
- **A macro's `do { } while (0)` weighs its temporaries.** GCC counts
  the `do` as a loop, so the references inside a macro written that way
  weigh as a loop's. chunk_55's `ADD_PRIM55` (the lwl/swl link, two
  unused asm outputs) as a `do` gave the outputs priority 30000 in local
  alloc, ahead of the packet's reload after the asm, and they took
  `$a0`/`$v1`; as a plain `{ }` block they rank last and take the
  original's `$a1`/`$a2`: `Font::DrawEditing` matched with it (and its
  last entry indexed as `gOt + z` rather than shifted into a byte
  offset). When an asm macro's temporaries sit one or two registers low,
  try the macro without the `do`. Group X1 swept this over every parked
  function: as a block it also took chunk_52's `Display::DrawArea` from 91
  to 58 aligned (with one link, the first branch's second, still in a
  `do`: each use can want either), chunk_58's `SET_AREA58` and chunk_61b's
  `ADD_PRIM61` 15 and 10 off their functions. Once the macro is a block,
  check the sweep `do`s kept around it: several had been tuned to the old
  macro and now cost (chunk_55's `Font::Draw` 46 to 34 with one dropped,
  chunk_27's `CModuleMenu::Start`, chunk_63's `Anim::DrawKind1Lit`).
- **A block local that dies twice is global alloc's.** Local alloc only
  takes a pseudo that is used in one block and dies once (local-alloc.c
  gives a quantity only to `REG_N_DEATHS == 1`; the `.lreg` dump says
  "dies in 2 places"); any other goes to global alloc, which runs after
  local alloc and takes what the locals left. A variable whose value is
  handed on through a copy and then set again (`r = p; p = r + 2;` with
  `r` the CSE head, so `p` dies at the copy) dies twice even in one
  block: chunk_68's `MenuCurveDraw` got the original's instructions that
  way, but its pointer went from `$v1` to `$t0` and the asm's outputs
  took `$v1` (2 to 52 aligned). `tools/regprio.py` lists such a pseudo
  in global alloc's order although it lives in one block.
- **Reused loop-body temporaries: one variable per value, so local alloc
  takes them first.** When a loop's loaded values sit in the lowest
  registers (`$v0`, `$v1`, `$a0`) and its pointers and counters (givs, a
  count live through the function) come after, the original's values are
  local alloc's, which runs before global alloc. chunk_64's
  `Backdrop::DrawFace` stored each packet's colours, positions and texture
  coordinates through three reused `e0, e1, e2` (each set three times,
  "dies in 3 places": global, and ranked below the packet's giv, which
  then took `$a0`); three fresh block locals per group (`{ int e0 =
  w->m_0C; int e1 = ...; ... }`), and the packet's copy for `ADD_PRIM` a
  local of the body (`u8 *rr; ... rr = pk;`), gave the original's whole
  register order in all four loops. The face's colours the same way
  (`c0 = c[2];` reusing the first pair's variables put the mask in `$a0`;
  a block with `c2`, `c3` gave `$a2`), and the clip loop's counter and
  swap pointer as variables of their own instead of the head loop's `k`
  and the inner loop's `t`. 118 aligned to 25 with these.
- **Global alloc's pass 0 only reuses registers.** `find_reg` first
  tries only hard registers some pseudo or local alloc already used
  (`regs_used_so_far`), and skips the ones a conflicting pseudo prefers.
  So a change in one loop moves registers in another: in `Backdrop::DrawFace`
  the Gouraud packet's giv took `$a2` only while some other loop's local
  had used `$a2`, and with the vertex count preferring `$a2` (the clip
  call's argument) it took `$a3`, and the count `$a2`. When a value's
  register flips between two that are both free, look for who used it
  first elsewhere in the function.
- **The opposite: a shift's result in a new register, not its operand's.**
  Where the original computes `sll $v0, $a0, 16; sra $a0, $v0, 23` (the
  result back in the operand's register, the intermediate elsewhere) or
  `sra $v0, $v1, 23` from a load that then dies, local alloc didn't tie
  the result to the dying operand: the result is a variable set more than
  once. chunk_63's `Anim::DrawKind1` reuses the channel's flags for both
  translations (`int fl = c->m_36; ... GTE_CFC2(fl, 3); fl = (fl << 16)
  >> 23; DepthSteps(t, fl); GTE_CFC2(fl, 4); fl >>= 7;`) and one `x` for the
  groups' two rows (`x = (short)cm[6] >> 7; DepthSteps(..., x); x = (short)
  cm[8] >> 7;`): 105 to 71 aligned. As separate locals (`tx`, `tz`, or the
  expression as the inline's argument) each tied to its operand.
- **A sum split where the original's registers change: one expression,
  then the variable set again.** Where a chain of adds keeps its first
  values in one register and then moves on (`addu $a3, $a3, $a1; addu
  $a3, $a3, $a2; addu $v0, $a3, $a0; subu $v1, $v0, $v1`), the first
  part is one expression into a new variable (each temporary dies into
  the next and is tied to it, all in the mfc2'd `z`'s `$a3`) and the
  rest is that variable set again (`y = z + tab[i] + tab5[j]; y = y + b
  - m10;`: the second set isn't tied). chunk_63's `Anim::DrawKind1`, 53
  to 44 aligned; `z += ...` statements put the whole chain in `z`'s
  quantity (a short life, the first register), and one expression for
  all of it ties every add into `$a3`.
- **A constant dividend in a register of its own: a block local.**
  `k = 0x100000; k /= r * 2;` loads the constant into `k`'s (global)
  register; `{ int c = 0x100000; k = c / (r * 2); }` gives it a local
  register of its own (`lui $a0`), as the original's, where `k =
  0x100000 / (r * 2)` schedules the `lui` after the divisor's `sll`
  (chunk_63's two drawing functions, 2 each).
- **An `lhu` into a reload register: a `u16` asm operand.** #716's
  reload-loaded asm input (combine folds a load used once into the asm's
  operand) only works for a plain `mem`: chunk_63's `Anim::DrawKind1Lit`
  passes two halfwords to `ctc2` (`lui $t9; lhu $t9, 0x3E8($t9); ctc2
  $t9, $13`), and through an inline returning `int` the operand is a
  `zero_extend`, which isn't a general operand, so it stays a pseudo
  (`$v1`). With the inline returning `u16` the operand is the `HImode`
  `mem` and reload loads it with `lhu` into the spill register, as the
  original's (112 to 106 aligned).
- **A load tied to its use: a variable used in several blocks.** Local
  alloc ties a pseudo that dies in an insn to the insn's result (one
  quantity, one register): chunk_69's `BdVitesseUpdate` loaded a row index
  straight into o2's saved register (`lw $s0`, `sll $s0, $s0, 1`) where
  the original loads into `$t0` (`lw $t0`, `sll $s0, $t0, 1`). The same
  variable reused for the row in two more blocks (`row = ...; o2 = row *
  2 + i * 12;` in the loop and in the two sections after it, declared at
  function scope) is global alloc's, local alloc can't tie it, and
  global alloc gives it the first free call-clobbered register. 29 to 15
  aligned.
- **An index's operand order: `k * 4` as a variable.** `a[k]` through a
  pointer is `(plus (mult k 4) a)` and prints as `addu $x, k4, a`, index
  first. Where the original has the base first (`addu $v1, $t2, $s0`), a
  `k4 = k * 4` of its own and `*(T **)((u8 *)a + k4)` give two registers
  in the written order (chunk_69's `BdVitesseUpdate`).
- **One `mtc2` per `asm`.** With the three channels in one
  `GTE_SET_IR(r, g, b)`, all three die at the same instruction, so the
  one loaded first lives longest and comes last in global alloc's order.
  Three `GTE_MTC2`s, each channel dying one instruction after the last,
  give them equal live lengths, and the tie goes by declaration order
  (`$v1`, `$a0`, `$a1`: the boot executable's `WorkBuf::Rgb24To15`, which
  `config/sces/handwritten.txt` had as hand-written; it's C with GTE
  moves).
- **A callee's ignored result.** A call declared `void` leaves `$v0`
  free right after it; declared `int` (its value unused), local alloc
  keeps `$v0` busy for the next instruction, so a value loaded just after
  the call takes `$v1`. The boot executable's movie loop needed both
  `InputBothButtons` and `InputPoll` declared `int` (each does return a
  value). `tools/sweep.py ret` made no variants for this function; an
  `asm`-labelled `int` alias of each callee found it.

A local set on one path only is live, uninitialised, on the others, from
the function's start: across every call on them, so it takes a saved
register where the original's is a caller-saved one. chunk_26's
`ModuleRunner::RunMessages` keeps a switch case's object in `$a1` from a search loop
to the call after it; declared at the case's level it was `$s7`,
declared in the `if` block that sets and uses it `$a1`.
The other way round, when the original keeps a pointer that's set on one
path only in a saved register or a stack slot though it's used right
away, that's the uninitialised local: chunk_20's `ScenePage::RunRules` picks an
entry's picture through an inline whose local is set only when a flag
is, and its four uses (four cases) are in `$s7`, `$fp` and two stack
slots, each live from the function's start through the loop's calls.

A variable reused for a second role (a parameter set to -1 once it's no
longer needed, then compared with) is one pseudo with both roles' references
and live ranges, which can push it ahead of others in the priority order.
When the original has the second value in the same register, try a
variable of its own: the two don't conflict, so global alloc can still
give them one register, and the first one's priority drops (chunk_46's
`TrackSection::Walk`, `m = -1` in place of `pt = -1`: 56 off to 19).

The same goes for a pointer walked twice: when the original's second
walk is in the register of a value that dies just before it (a count),
its pointer is a new variable set after that value's last use (`r = h;`
after `k = c - m;`), not the first walk's pointer set again or an
inline's parameter. Set after the count dies, it can take the count's
register; the copy then can't go into the branch's delay slot before it,
and the original's `nop`s come back (chunk_49b's `CanimBase::Seek`, 46 off
to matching with the count's `n + 1` in a variable, so fold doesn't turn
`c - (n + 1)` into `c - 1 - n`).

Which value lives across calls in `$s0`, `$s1`, ... is global-alloc's
priority order (gcc 2.x `global.c`): the values are sorted by
`floor_log2(refs) * refs / live_length` and the highest gets the lowest
free register (`$s0` first, `$fp` last). Measured on small test functions
compiled with the chunks' own cc1plus flags:

- **More references win.** A reference is every read and write of the
  value (its definition counts), weighted by loop depth: one read inside a
  loop counts about as much as two outside. One extra use flips a pair
  with equal live ranges (`f(x); f(x);` puts `x` in `$s0` over `y`).
- **A shorter live range wins.** Of two call results used the same number
  of times, the one defined later gets `$s0`, whatever the order they're
  used in; of two parameters (both live from the entry), the one whose
  last use comes first gets `$s0`. Defining a value later (reading a field
  into its local just before it's needed rather than at the top) moves it
  up.
- **A one-insn live-length window: an empty asm.** When a statement must
  stay where it is (its store's place) and the priority is off by a
  hair, `DELAY_SLOT_BARRIER()` (match.h's empty `__asm__ volatile("")`,
  no code) where the value is live adds one RTL insn to its life.
  chunk_07's `Particles::Draw` (group D103): the spilled `n`'s `n = 0`
  after the CTC2s (the original's store) gave it 153 insns, priority
  `2*6/153` above `i`'s `2*7/180`; `i = 100` after the `if` (179, reorg
  still puts it in the branch's delay slot) and one barrier after the
  loop (n 154: 779 below i's 782) matched. Work out the window from the
  integer lives first (`tools/regprio.py`): here it was one insn wide.
- **A second loop's variables of its own.** chunk_33's `CModuleMr3::DrawShadows`
  walks the bikes twice with one `b` and one `i`; each then lives across
  both loops and their saved registers came in another order. The inner
  second walk with its own `Bike33 *b` and `int i` declared in its block
  gave the first loop the original's registers (30 to 21 aligned).
- **Ties go to the value born later.** Two parameters used together in
  one expression: the second parameter gets `$s0`.
- **A macro's `do { } while (0)` is a loop.** GCC 2.x counts it in the
  loop depth that weights references, so the operands of a macro written
  that way weigh more than the same code in a statement expression. In
  chunk_52b's mesh loops `ADD_PRIM(ot + z, p)` gave the ordering table the
  register of the depth limit; `ADD_PRIM_E` (`include/langimg/ui.h`, the
  same `asm` in `({ })`) matched `Model::DrawF3`, `Model::DrawF3Semi`,
  `Model::DrawG3`, `Model::DrawG3Semi` and `Model::DrawF4`. `Model::DrawG4` is
  the other way round: it wants the `do` (its packet pointer weighing
  more), with the entry in a local (`e = ot + z; ADD_PRIM(e, p);`). The
  permuter found both, as a `do { } while (0)` around a statement.
  A sweep's `do` can be the wrong one later: chunk_42's `MotoAi::Steer`
  had one around `b`'s copy (`VecCopyL42(&b, &secs[s]...)`, wave 8), which
  doubled `s * 20`'s references there (8 weighted to `sn * 20`'s 6), so it
  took `sn * 20`'s `$s2`; once the last step's `s << 2` was fixed, dropping
  it took the function from 52 to 32 aligned (group D44). Reread
  `tools/regprio.py`'s references against the source's uses: a count that
  is too high for what the C reads is a loop.
  A sweep of the other parked game functions found no such `do` left
  (group D44b, on main after #1082): each `do { } while (0)` in
  their parked C turned into a plain block, and each pair where a function
  had six or fewer, 15 functions and 53 `do`s in all, made none of them
  better aligned. `Pose::Blend4`'s fourth `do` costs nothing either way (271);
  every other removal cost 1 to 102.
  It isn't only for `asm` macros: chunk_54's `Model::ApplyColour` converts a
  colour to 15 bits with its last steps (`c >>= 8; c &= 0x7C00; k = r |
  g; k |= c;`) in a `do { } while (0)`, presumably a macro of the game's;
  without it the result and the blue took each other's registers.
  Outside loops it matters too: chunk_71's `MenuWorldEndDraw` links its one
  packet with `ADD_PRIM_E` (with `ADD_PRIM` the link's two temporaries
  took `$a0` and `$v1`, the original's `$a1` and `$a0`).
  chunk_58's `TrackMap::Draw` (15 off to matching) needed it at two of its
  six links, the draw mode packet's and the map quad's, with the first
  bump written `gPacketNext += 8;` rather than `gPacketNext = (u8 *)(p +
  1);`: the original then keeps a copy of the packet pointer for the link
  and bumps another copy. When a parked function has several `ADD_PRIM`s,
  try each one as `ADD_PRIM_E` on its own and in pairs.
  chunk_58's `Mr3Pic::Draw` (group D43, 48 to 39 aligned) took all three
  of its links as `ADD_PRIM_E` at once (none alone helped), with the two
  `do`s an earlier sweep had put around the last packet's stores dropped.
  chunk_44's `HudFeed::Draw` (36 off to matching) took both its links as
  `ADD_PRIM_E`, but only once the mode packet had a pointer of its own
  (`q`, copied from the reloaded `gPacketNext`, its first word stored
  through it, then bumped in place: `q[9] = ...; q += 9; q[1] = ...;
  gPacketNext = (u8 *)q; ADD_PRIM_E(ot, q);`), with the final bump `q +=
  2` in a `do { } while (0)` (19 off without) and the box's colour in a
  local (`grey = 0x808080`), which makes GCC load it before the code word
  as the original does. One pointer for both packets gave the first one
  the second's register.
  chunk_57's `RaceGap::Draw` (16 aligned to matching, group D28) has the
  same tail after a POLY_F4 and took the same three things: both links as
  `ADD_PRIM_E`, `q` of its own copied from the reloaded global, `q += 2` in
  a `do`. With them, two instructions earlier were left: the width's sum
  and test read its copy `w` where the original reads `v` (`v = r[2]; w =
  v;`), fixed by `OPAQUE(v)` after the copy. A parked function's old
  workarounds for the tail (a `do` around the draw mode, `ot` in a `do`)
  go once the tail has the matched sibling's shape.
  chunk_04's `Dashboard::DrawSprite` (30 off to matching) took all three links as
  `ADD_PRIM_E`: with the `do`s the ordering table outweighed the texture
  pointer (15 references against 8) and took its `$t1`. Its draw mode
  word then needed its two halves in locals (`tp = t->tpage & 0x1FF; m =
  ((abr & 3) << 9) | 0xE1000000; p[1] = tp | m;`): written in one
  expression GCC moves the constant to the outer `|`.
- **An `asm` operand is one reference, however often the `asm` uses it.**
  One `asm` loading three vertices (`lwc2` twice from each of three
  pointers) counts each pointer once; six `asm`s, one per `lwc2`, count
  each twice. In chunk_53's triangle loops that was the difference
  between the vertex pointers rotated and the original's registers
  (`Model::DrawFT3`, `Model::DrawGT3`). This is also the way to work such a
  rotation out rather than permute it: `tools/try_func.py NAME
  --cflags=-dlg` from a scratch directory writes `gccdump.lreg` (each
  pseudo's "used N times across L insns") and `gccdump.greg` (the
  allocation order, highest priority first, and where each went);
  compute the priorities, see which values must move up or down, and
  look for the source change that adds or removes references.
- **No effect:** declaration order alone, `register`, an inner block
  around the declaration, or a copy into a local that GCC coalesces away
  (`int c = a;` with `a` dead after it).
- **One variable doing two jobs is one long, low-priority value.** chunk_20's
  `ScenePage::WidgetTextSelect` used `v` both for the value passed to a call (0 or -1)
  and for the result (0, then 1): one value live through the whole
  function, which lost `$s0` to the object pointer. With the passed value
  in its own block-local variable and the result in another, the two are
  short-lived and don't overlap: GCC gives both the same `$s0` and the
  pointer `$s1`, as in the original. When the original reuses one saved
  register for two values whose lives don't overlap, look for two
  variables in the source, not one.
  The same goes for temporaries: chunk_44's `MotorConfig::ApplySetup` loads five
  scales, each into an `int` for a `MULSHIFT`. One `int sc;` reused for
  all five is one value across the block, allocated after the short ones,
  and every register from there on was one off; a block-local `int sc`
  per use matched.
  It works the other way too: to make a value lose a register to a
  neighbour, give it to a function-wide variable already used elsewhere.
  chunk_11's `CobjetMotoHumain::DriveStep` had the speed's ratio in a block's `r` (9
  references, 14 insns), ahead of the motor's lower end `lo` and in the
  `$a1` the original gives `lo`; written into the function's `t` it falls
  behind (`lo` `$a1`, the ratio `$a0`) and the function matches. A sweep
  over which existing variable takes the value finds these quickly.
- **Local alloc uses the same priority.** Two values that live within one
  basic block are local alloc's, not global's, and it orders them by the
  same `floor_log2(refs) * refs / length` (the `-dl` dump's "in block N"
  pseudos). chunk_52's `Camera::SetGteMatrix` had the camera (3 references over
  8 insns) behind the translation's address (3 over 4), which took `$s0`;
  the camera read in a `do { } while (0)` counts its set twice (4 over 9)
  and takes `$s0` (9 off to 5).
- **A variable the original reuses shows in the registers.** chunk_49's
  `Traffic::PatternSpan` read a first table entry into the loop counter `i`
  (`$t2` in ours); the original has it in `$t0`, the inner walk's point
  `j`. Declared at the function's level and used for both, `j` took the
  other values' registers with it (33 off to 12). When a value sits in a
  register another variable uses later, try that variable. A value in a
  saved register where nothing crosses a call is one such: chunk_31's
  `Race::SortPlaces` ends with three loops whose index (`*p++ & 7`) the
  original keeps in `$s1`, the first loop's `i`. As a block local `j` it
  took a temporary and the first loop's saved registers rotated (`i`, the
  lap, a list pointer); `i = *p++ & 7;` in the three gave every one (125
  to 59 aligned, then 14 with the rest, group D23b).
- **Where the `- 1` goes in a pointer sum.** `ot + m * 4 - 1` is
  `(ot + m * 4) - 1`, and GCC reuses `ot + m * 4` from an earlier
  statement; `ot + (m * 4 - 1)` steps the count back and adds it again,
  as chunk_53's `Model::DrawCells` does (34 off to 4: the count and the
  pointer had swapped registers).
- **An array's address as its own instruction, in a test's delay slot.**
  When the original forms `m + 0x6C` with an `addiu` (in the delay slot of
  the last test before the block) and adds the index to it, where GCC folds
  the 0x6C into the load, take the address in the test: `if (... && (rp =
  m->m_ratio, c > 0)) { r = rp[i]; ...` (chunk_10's `CobjetMotoHumain::EngineSpeedStep`, 9 to
  3 off). Taken before the `if`, GCC folds it all the same. Likewise a
  second load of a field (`lhu` beside the test's `lh`) before the first
  test: `if (... && (u = b->m_28E, b->m_28E < 0x1000))`, then `u` in the
  sums (chunk_10's `CobjetMotoHumain::ClutchStep`, 7 off to matching).
- **A field read again after a store the original didn't forward.** When
  the original reloads a field after a test of it (and after storing a
  constant to it on one side) where GCC keeps the tested value or the
  constant, an unrelated store moved in between can be what made the
  original reload: chunk_13's `CobjetMotoHumain::CrouchStep` matched (76 off to 2) once
  `b->m_55C = b->m_554;` came before the rate computed from the field,
  rather than after it.
- **A count read from its field each time, not kept in a local.**
  chunk_24's `GameMenuKeys::FindFrom` searches entries up to a list's count. With
  `int n = l->m_80;` tested in the range check and the loop, GCC copied
  the list and the result into other registers (33 of 35 off); with
  `l->m_80` written at each use it matched (the permuter's find).
- **A parameter's value kept in the result's variable.** chunk_48's
  `TrackSections::WalkTo` reads `*pt` after a call and passes it to the next, whose
  result it then tests: the original copies the read into the argument
  register and puts the result where the read was (`int k = *pt; if (e) {
  k = f(e, k, ...);`). With `f(e, *pt, ...)` the read went straight into
  the argument, after the test.
- **A field read back after it's stored.** `m->m_2C = v; m->m_2C =
  MULSHIFT(m->m_2C, sc, 12);` (chunk_44's `MotorConfig::ApplySetup`): GCC replaces
  the read with the stored value in a fresh register, the copy the
  original has; `MULSHIFT(v, ...)` used `v`'s register.

- **A value through an inline accessor is born again.** chunk_15's
  `CobjetMotoHumain::SetHitVelocity` kept its argument and a stack vector's address in
  swapped saved registers until the bike's speed was read through an
  inline function (`int old = SpeedOf(b);`): the inline's result is a new
  value copied into `old`, which changes the order the values are born
  in and so the ties, without changing a single instruction otherwise.
  Worth trying when the counts look equal and nothing else moves them.

When two saved registers are swapped, count each value's references and
compare their live ranges: the fix is a change that moves one of them, an
extra or a missing use (a field read again through its owner instead of a
local, or the opposite), a definition moved later, or a variable split in
two (or two merged into one).

- Declaration order of locals made no difference to registers in the
  cases tried (`Archive::FindEntry`); it does decide their stack slots (above).
- **Nine saved registers (`$fp`).** `$fp` is only the ninth: get the
  long-lived values and their lives right and it comes. What gave it in
  the `$fp` pass:
  - *Pointer locals assigned in the loop.* A stack vector's or matrix's
    address set just before its use inside the loop body (`po = &out;`)
    is hoisted by loop.c, in the order they appear, as the original's
    set-ups before the loop. Declared with an initialiser before the loop
    they get the registers but set up in the wrong order; plain `&out`
    expressions aren't hoisted at all (chunk_64's `AnimList::Draw`). One
    such pointer can also swap two scratch vectors' registers into the
    original's (chunk_61's `TrackCam::Enter`).
  - *A loop invariant set inside an `if`.* `frame - 2` kept in `$fp` came
    from `if (e) { int old = frame - 2; do { ... } while (e); }`; with a
    `while` it's computed before the list's test (chunk_60's
    `WorldView::ReleaseOld`).
  - *A counter split.* A short loop's counter shared with a long one's
    takes a saved register; one of its own stays in `$a2` (chunk_74's
    `Sdf::Load`). In the same function, indexing (`imp[i]`) where the
    source had stepped a pointer let strength reduction make the
    original's pointer, with its register.
  - *Spill slots by declaration order.* When values are spilled (`$t1`
    reloads from 0x10, 0x14, 0x18), their slots follow the locals'
    declaration order: reorder the declarations to the original's slots.
- **A pointer to member's call.** `(o->*o->m_2C)(0)`, the member declared
  `void (Obj::*m_2C)(int)`, gives GCC 2's test of the index (virtual or
  not) and the delta added, with the object and the member's address in
  saved registers as the original (chunk_64).
- **`MIN` and `MAX` as macros.** chunk_67's per-component minimum
  matched as `a->x = MIN67(a->x, b->x)` with `#define MIN67(a, b) ((a) <
  (b) ? (a) : (b))`; the same written as an `if` swapped the third
  component's registers.
- **Zeroing a vector last field first.** Some constructors clear a
  vector's third field first and its first last, the second and third
  through an address register. An inline that zeroes `z`, `y`, then `x`
  through a pointer matched (chunk_38's `VecZero40`).
- **A table of pairs addressed through two symbols.** When the original
  reads a pair's second field through its own symbol (four bytes after
  the table's), declare both as scalars and index each by the pair:
  `(&gAnimSortLists)[i * 2]`, `(&D_800C75D8)[i * 2]` (chunk_38).
- **A gp global's neighbours through its address.** When the original
  stores to a small (gp) global directly but to the words after it
  through its address built with `lui`/`addiu`, take the address into a
  pointer local (`int *w = &X; w[2] = -1;`). The global being small, GCC
  loads its address with an `la` (which maspsx leaves alone) and stores
  through it (chunk_58, chunk_57).
- **`memcpy` inlined or called.** GCC 2.91.66 expands a constant-size
  `memcpy` inline when it knows the destination's type (a `u8 *` here);
  the original's call came with the destination declared `void *`
  (chunk_69, as chunk_70).
- **A bit mask in a local.** `x & (1 << b)` in a test can come out as
  `(x >> b) & 1`; with the mask computed into a local first, it's an
  `and` with the mask. In chunk_61's loop the local had to be declared
  inside the loop's body (GCC still computes it once, before the loop).
- **A constant stored twice from one register.** chunk_17's
  `Cockpit::ResetPose` stores 0x1000 at the start and again in a branch from
  the same register; `one = 0x1000;` used for both matched, with the
  branch's test also in a local (`z = !b->m_149;`). The scratchpad's
  address works the same way: `u8 *cells = (u8 *)0x1F800004;` kept in a
  saved register, `cells[-4]` for the byte before (`TrackVisSection::Cell`).
- **The order of statements shows in relocations.** Two increments of gp
  globals the other way round give the same instructions with swapped
  `%gp_rel` relocations: `try_func` passes, `make` fails. Map the
  differing bytes to an address (`0x80011800 + offset - 0x10` for
  `LANGIMG.DAT`) to find the function (chunk_61, chunk_69).
- **A redundant test as its own statement.** GCC simplified `x == 8 ||
  x != 0` to `x != 0`. When the original tests both,
  write them as two `if` statements (chunk_22).
- **A middle class's vtable store kept.** Two stores of the vtable one
  after the other lose the first; put the middle class's own field
  stores between them, as its inlined constructor would (chunk_50).
- **A chained assignment stores the inner one first.** `a = b = x;`
  stores `b`, then `a`. chunk_49's two globals were the other way round
  and the image differed in two bytes `try_func` doesn't compare (they're
  relocations).
- **A chained assignment.** `s = *p = (i << 16) + i;` keeps the value in
  the register the original uses; `s = ...; *p = s;` didn't (chunk_67's
  `Random::Next`).
- **A constructor returns `this`.** chunk_41's constructor calls its base
  class's; it matched once the base's was declared returning the object
  (`Obj41 *MotoBase::MotoBase(Obj41 *o);`), as C++ constructors do (the
  permuter).
- **A second linker symbol: one global both through `$gp` and not.** When
  a chunk's `--small-externs` list has a global (most of its functions read
  it `$gp`-relative) but one function reads or stores it with `lui` and
  `lw`/`sw` (or the `lui $at` store form), the chunk holds code from two
  original files that declared it differently. An `__asm__` alias doesn't
  help (maspsx decides by the symbol's name, which stays the same); the
  fix is the declaration each file sees (its size, or the file's -G), not a
  second name (raceslots' `gBikeSuffix`, #1617). chunk_28's `CModuleMr3::LevelFileName` (6 off
  to 0) and `Race::ChooseTrack` (316 instructions, matched with it, small
  `__asm__` aliases for three tables whose addresses are one `la`, the
  first branch's stores in the original's order and a zero word after its
  jump table) are the cases.
- **A load unsplit into its own register: small, and a register
  variable.** chunk_60's `OtBuffer::Clear` reads `gPacketNext` (one of the
  chunk's small globals) with `lui $v1` and `lw $v1, %lo(...)($v1)`: the
  assembler's `lw` macro, the destination its own base. Through a second
  linker symbol declared as an array GCC splits the address itself and
  loads into another register; declared as an `int`, GCC reads it
  `$gp`-relative and maspsx writes the macro (the name isn't one of the
  small globals), and `register int r asm("$3") = gPacketNext_far;` puts
  the destination in the original's register.
- **A copy for an asm's input: a register variable.** chunk_68's
  `VecLength` copies the high word into `$v1` for the GTE's lzc
  (`beqz $a3` with `addu $v1, $a3, $zero` in its slot, `mtc2 $v1`), the
  rest of the function on `$a3`. As a pseudo the copy always goes (CSE
  folds it into the source however it's written; `OPAQUE` keeps it in
  the wrong register). `register u32 t asm("$3") = b;` as the asm's
  input keeps it, but CSE then makes `t` the class's head and the later
  uses of `b` read `$v1`; reusing `t` right after the asm for the next
  value (`t = 33 - z; n = t & ~1;`, the original's `addiu $v1, $zero,
  0x21`) ends its copy of `b` there, and the function matches.
- **A quotient pinned when the remainder outranks it.** chunk_59's
  `ModelTable::SetZScales` needs its divisions two `do { } while (0)`s deep for
  global alloc's order of the hoisted constant and the index, but at
  that weight local alloc gives the division's unused remainder (life 1)
  `$a0` before the quotient (group D7's trace). `register int q
  asm("$4") = 0x8000000 / k;`, then the store of `q`: the quotient takes
  `$a0` and nothing else moves (2 aligned to a match, group D18). When
  only one local is in the wrong register and the weights that fix the
  rest break it, pin it rather than trade one for the other.
- **A call's argument moves ahead of a statement: the call through an
  inline.** A call's moves into `$a0`-`$a3` are emitted after every
  statement before it, so a statement the original's scheduler put after
  them (and reorg then took for the call's delay slot) comes out first
  when every insn has the same priority (luid order). Through an inline
  that takes the statement's value as an argument and returns it, the
  call's moves come out before the value's insn. chunk_53's
  `Model::DrawCells` (group D18): `p = gFrustumSmall.CullBegin(-1,
  o->m_10);`, plus register variables for the returned pointer and the
  object's copy, which the inline's extra pseudo otherwise moves (2
  aligned to a match).
  It works for a whole computation too: chunk_44's `MotoAi::Wheels` sets
  the next getter's `$a0` before a sum and a halving (reorg then takes
  the move into the rounding branch's delay slot, the halving into the
  `jal`'s). `v = WithBarAngle(b, (g + t) / 2, &w);`, the inline storing the call's
  result through `w` and returning its argument, emits the move first
  (30 to 13 aligned, group D20c). In the `-dS` dump the block's insns
  all have priority 1, so sched2 keeps the RTL order.
- **A load the scheduler sinks into a load delay: pinned.** A pseudo
  loaded once is raised to the top priority by sched1 when it becomes
  ready, so a value used only by a later block is loaded at the end of
  its block, filling another load's delay. Where the original loads it
  early (a `nop` in that delay), pin it: chunk_43's `MotoAi::Lean`
  has the lane and `m_46C` as `register int i asm("$3")` and `register
  int k asm("$8")`, and its `m_468` through a variable set twice (31 to
  26 aligned; with the copy for the second row made before the first
  test and that row's speed pinned, 20, group D20c). The declarations' order doesn't move them,
  and a `DELAY_SLOT_BARRIER()` after the loads changes the whole
  allocation.
- **A constant in a register no source shape gives: pinned at its
  use.** chunk_57's `RaceGap::SetTime` stores `-0xFF` through `$t0`; as
  the only quantity of its block it is local alloc's and takes `$v0`,
  and every variable form is folded back into the store or crosses a
  call (group D7b). `register int w asm("$8") = -0xFF;` right before
  the store, nothing else moved (3 aligned to a match, group D18).
- **Pins one at a time, re-measuring after each.** chunk_56's
  `Shadow::Update` (51 aligned after many sweeps and a permuter run) had
  its wrong registers in four places, and a pin at the first cause moved
  the rest: `&r` pinned to `$s0` (`register MATRIX *pr asm("$16") =
  &r;`, used for the calls and the GTE's rotation) put the box's two
  vectors in `$s2` and `$s1` as well (33); the GTE's first input
  address in `$v0` (31), the z difference in `$a3` (11, which also fixed
  the abs values' registers above it). With the registers right, the
  `do { } while (0)`s an earlier greedy sweep had added for them only
  held the schedule back: dropped, 8. The last, the first vertex
  pointer's load in `$a0` (`register SVec56 *q asm("$4") = c->m_58;
  q[2].x = sx;` in a block), matched it (group D19). Pin where the
  first wrong register appears, rebuild, and only then look at the
  next; then try removing the earlier workarounds and each pin (an
  `x0` pin tried on the way was not needed in the end).
  A pin of a pointer parameter is a local set from it (`void
  Anim::DrawKind1Lit(Anim *a, MATRIX *m0) { register MATRIX *m asm("$20")
  = m0;`; chunk_63, 86 to 60 aligned, which also moved the value that had
  `m`'s register to the one the original gives it). For an inline used
  twice where only one call's registers are wrong, pin the local in a copy
  of the inline used at that call (chunk_34's `CountPlayers34b`, its count
  in `$a1`: `CModuleMr3::RaceOver` 120 to 110). Pins hurt where the value is a
  loop's hoisted constant: written as pinned locals set before the loop
  (chunk_61b's `SceneLayer::Draw`, five constants in the original's saved
  registers) the parameter moved and the count went from 104 to 163
  (group D21).
- **A pinned copy of a parameter that doesn't take: OPAQUE after it.**
  A local register variable is only a hard register to GCC as long as
  nothing folds it: in a function with no calls, CSE treats
  `register T *b asm("$16") = b0;` as an equivalence and reads `b0`'s
  register at every use, so the pin leaves no trace (`$s0` not even
  saved). `OPAQUE(b);` right after the copy ends the equivalence and the
  copy into `$16` stays. chunk_65's `RenderVertex::DrawQuad` copies its four vertex
  pointers to `$t7` and `$s0`-`$s2` at the start; pinned alone the build
  was the same instruction for instruction (group D19's try), pinned and
  each through `OPAQUE` the four copies are the original's and the frame
  is too (96 to 86 aligned, then 56 with the rest of group D23's changes).
  The same `OPAQUE`s on plain (unpinned) copies were worse (108).
  The `OPAQUE` can cost elsewhere: the pseudo the pin is copied from is
  then a value CSE can reuse. chunk_57's `TrickMsg::Place` (group D38)
  stores its rows through inline parameters set twice, so CSE keeps
  each store's `h + 2i`; a pinned copy of the row behind `OPAQUE` gave
  the original's copy into `$a3` right after the first load, but its
  source, set once, became every other store's pointer and their copies
  went (12 to 30 aligned).
  A pinned value copied into a fresh variable shows as the original's
  `addu`: chunk_65's `RenderVertex::DrawQuad` keeps the reloaded packet pointer in
  `$s5` and copies it into `$v0` to step it; the pin (`register u8 *pk
  asm("$21")`) and the inline's result through `OPAQUE` before the
  `+= 0x34` give both (group D23b; without the `OPAQUE` the step goes
  into `$s5` itself).
  In a function with calls the pin holds without one, and the `OPAQUE`
  can cost: chunk_04's `CollPos::Move` copies its parameters after a
  `DELAY_SLOT_BARRIER` (to keep them after the prologue's saves, as the
  original). `t` as a pseudo behind `OPAQUE`, `v` as one too took `$s2`
  and rotated three saved registers (41 aligned); pinned to `$s5` behind
  `OPAQUE`, every register was right but sched2 put `v`'s copy before
  `t`'s (1); the pin alone gave the original's order and the match
  (group D23b). Passing the pinned `v` to an inline copies it into a
  pseudo again (an `addu` to `$v0` at each use): the inline written out
  as a macro there.
  A pinned value whose division needs the original's copy: chunk_44's
  `MotoAi::Wheels` keeps the turn in `$a0` and divides a copy in `$v0`
  by 4. Pinned, the product is built in `$a0` throughout (an `int p`
  for the product, then `a = p`, gives the original's `$v0`/`$v1`);
  `a / 4` of the pinned value drops the copy; `a2 / 4` of a copy behind
  `OPAQUE` keeps it, but in `$v1` (the copy loses the preferences that
  gave it `$v0`). The rounding written by hand on that copy, `a2 >= 0 ?
  a2 >> 2 : (a2 + 3) >> 2`, gives `$v0` and the original's code
  (group D20d).
- **Local alloc looks one insn past a value's life.** With sched2 on,
  block_alloc first asks for a register free over the quantity's life
  stretched by an insn either side (`fake_birth`/`fake_death`,
  `tools/localalloc_trace.py`'s `tried=`), and marks the register busy
  over that stretch. So a register can't go to a value born right after
  a pinned value's last use, nor to one that dies right before a
  quantity allocated earlier, though their real lives don't overlap. The
  original's value there was a pseudo for global alloc (which local alloc
  doesn't see). chunk_44's `MotoAi::Wheels` shifts its clamp (pinned to
  `$v1`) and divides it by 25736 into `$v1`; the quotient as a pseudo
  took `$a1`, with `$v1` blocked by the clamp's use before it and by the
  next block's pointer load after it. The quotient pinned to `$v1` too
  (`register int z asm("$3") = q / 25736`), with the shift left a pseudo
  (pinned to `$a0` it moved the schedule), matched (group D20d).
  A call returning a value sets `$v0` even when the result is unused, and
  that set blocks `$v0` for a value whose stretched life reaches the call:
  chunk_18's `CrashBody::Move` loads, adds and stores `o->m_D4.vy` just
  before `VecMulTo`'s call (the store in its delay slot), and the sum took
  `$v1`. The callee called as `void` through an asm-label alias (`void
  VecMulToV(...) __asm__("VecMulTo");`) gave the original's `$v0` (group
  D78b).
- **An add sched2 leaves above three loads: two insns between a
  pointer's last use and the next value in its register.** chunk_15's
  `CobjetMotoHumain::SuspensionPitch` has the back spring's `f += ka` after the
  damping's `mult` (`lw $v0, state; lw $a0; lw $v1, 0x20($v0); negu $v0;
  subu; mult; addu $t0, $t0, $a1`); ours had it first and the third load
  in `$a1`. sched1 puts the add (priority 1, nothing in the block reads
  it) at the block's top either way, so `ka` dies there; what decides is
  whether the loads keep out of `$a1`. The product (tied to the `negu`'s
  result) takes `$v0` first, over a life stretched by one and a half insns
  each side; the state pointer only gets `$v0` too when it dies at least
  two insns before the `negu`, and the travel read from it then gets
  `$v1`, which leaves `$a1` alone and lets sched2 sink the add into the
  `mult`'s latency. Reading the travel's change into a variable before
  the add, `int v = ns->m_backTravel - st->m_backTravel; f += ka; int p =
  -kd * v;`, gives sched1 that order (15 to 9 aligned with the rest of
  the function as it was; a `DELAY_SLOT_BARRIER()` before the add did the
  same, but isn't needed). `tools/localalloc_trace.py`'s `tried=` ranges
  show the overlap (group D86b).
- **What a pin costs: the scheduler's boost for a pseudo set once.**
  sched1 raises a pseudo set once to the top priority when it becomes
  ready, scheduling it just above its use; a pinned value is a hard
  register to sched1 and gets no boost. chunk_56's `Display::PlaceProgressGauge` with
  the bottom, the right and the height pinned (inside an inline's own
  locals, so the pins survive) has every register right, but the left,
  the one value left a pseudo, sinks under the other two loads (the
  original: left, bottom, right): 1 aligned in every order and subset of
  pins (group D20). A `DELAY_SLOT_BARRIER()` after the left's load
  (written as a plain local, then the barrier, then the pinned ones)
  puts the order back: neither scheduler moves the pinned loads above
  it, and the function matched (group D24). So when pins leave only an
  order wrong, fence the insn that sank with a barrier rather than give
  up the pins.
  chunk_57's `CModuleMr3::ProgressGaugeDraw` (group D94) the same way round: the pinned
  `a & 0xFFFF` (`$a1`) went above the colour's `or`, which sched1
  raised to just above its store; the `or` computed into a local before
  a barrier, and the rest after it, matched. A constant made first in
  the source is also the first a loop hoists, so a hoisted constant
  moved before the barrier can swap saved registers with another; a
  variable set to the other constant before it (`u32 hd = 0x6000000;`)
  puts their order back.
- **A pin on an argument register costs that register's call setups
  their boost.** The boost above is sched.c's `birthing_insn_p`: a set
  of a register live after it whose `REG_N_SETS` is 1. That covers a
  hard register too: a call's argument move (`$a1 = 0x200`) is boosted
  only while no other insn in the function sets `$a1`. chunk_62's
  `Anim::DrawKind0` pins `d` and `sh` to `$a1` (D80, D80b); with the pins,
  `ClearOTagR`'s 0x200 has priority 1, loses each tie to a load
  ("greater potential hazard" in `-fsched-verbose=5`) and goes first
  in its block, where the original has it after `gPacketNext`'s load.
  Without the two pins it is in the original's place again, but the
  registers they fixed move (group D88). Before pinning a value to
  `$a0`-`$a3`, check the calls that take that register.
- **Replacing the pins: local alloc's order and its stretched lives.**
  `Anim::DrawKind0`'s three pins (`ln` `$v1`, `d` and `sh` `$a1`) went
  once each pinned value got its register from local alloc instead
  (group D89, 102 to 100 aligned, the 0x200 back in place). Read
  `tools/localalloc_trace.py` with the pins dropped, and fix each
  quantity where it goes wrong:
  - `ln` took `$a0`: its stretched life (`tried=`) reached the
    `GTE_SET_RT_V` after its last read, which clobbers `$v1`. A
    `DELAY_SLOT_BARRIER()` between the two is one more insn and keeps the
    clobber outside the stretch: `$v1`. Unpinned, `ln` also lets `d`
    tie to `w * 3` again (the division's first operand, a hard register
    when pinned, gave `d` a quantity of its own first).
  - `d`'s quantity (`d`, `w * 3`, `w << 1`: 7 references over 18 insns)
    outranked the matrix pointer `mm` (2 over 6) and took `$a0`, the
    original's `mm`'s. Two `KEEP_LIVE(mm)` right after its load (no
    instruction; one is not enough, and placed after its use they stretch
    its life instead) rank `mm` first: `mm` `$a0`, `d` `$a1`, and `l` and
    `sh` moved back to the original's with them.

  The priority is `floor_log2(refs) * refs / life`, so a reference more
  on a short-lived value outranks a long one; `KEEP_LIVE` is the
  reference that costs nothing.
- **A call's argument register used as a base before the call: pin the
  parameter's copy too.** When the original computes a call's argument
  straight into its argument register and stores through it first, while
  that register still held a parameter just before (`addiu $a1, $sp,
  0x40` right after the last read of `o` in `$a1`), the pointer pinned to
  `$a1` alone is set at the top of the block. The parameter's reads go
  through its pseudo, so nothing orders the hard register's set after
  them. Read the parameter through a copy pinned to the same register
  (`register Cobjet *oo asm("$5") = o;`): its reads are reads of `$a1`, and
  the pointer's set is anti-dependent on them. The pointer also needs
  `OPAQUE` after its set (`q = &m; OPAQUE(q);`), or CSE puts the address
  back in a pseudo copied into `$a1`. chunk_03's `Cobjet::ScreenPosition`,
  4 to 1 aligned with a barrier before the body and `sxy` copied behind
  `OPAQUE` (group D25b).
- **sched.c's tie between a move and a load.** sched.c ranks equal
  priorities by their relation to the insn it just scheduled (going
  backwards): an independent insn comes before one that is data
  dependent on it, then the larger luid. After that ranking, a load
  that has "a greater potential hazard" (the memory unit) goes before a
  move ranked first. So a move and a load ready together end with the
  load placed last in the block's order whichever is ranked first, unless
  the load is blocked in the move's cycle (chunk_03's `Cobjet::ScreenPosition`:
  the `sxy` copy before `pos.vx`'s load, group D25b).
- **An `OPAQUE` on a value in a saved register: reload's copy and the
  asm both go through sched2.** With the local in `$s1`, `OPAQUE(s)` on a
  copy of a parameter becomes reload's `$s1 = $a2` and the asm on `$s1`
  after it; the asm keeps the `REG_DEAD` note for `$a2`, which sched.c
  reads as a use after reload, so it waits for the next `$a2` set like the
  move. Scheduled backwards, the asm takes the first cycle in which the
  load is blocked (after a store), and the move, ready only after the asm,
  then loses to the load. Put the `OPAQUE` on a copy pinned to the
  parameter's own register and copy that into the local (`register long
  *t asm("$6") = sxy; OPAQUE(t); s = t;`): the asm needs no reload and the
  move into `$s1` is an ordinary insn that takes the load's blocked cycle.
  chunk_03's `Cobjet::ScreenPosition` matched (group D25c). To read such a
  choice: in `-fsched-verbose=5`'s sched2, a "greater potential hazard"
  line right after a "blocking insn" line only means the first unblocked
  insn was taken, by `luid`.
- **A pin closes its register to the whole block's locals.** In
  chunk_65's `RenderVertex::DrawQuad`, `z * 4` pinned to `$a0` is set and used
  only near the GT4 block's end. Even so, local alloc gave no local of
  that block `$a0`, including the colour that dies before the pin is
  set (`ca`: `$a1`, not the original's `$a0`). The link's asm
  temporaries did move to the original's registers. `CLOBBER_REG` acts
  the same way. A pin is not a narrow fix when a local of the same
  block wants the register earlier in it (group D23d).
- **A block-local temp set from a dying global: copy preference.**
  `int zz = z * 4;` in one block, where `z` (global) dies at the shift,
  makes global alloc give `z` the register local alloc gave `zz`. `z`
  and everything that conflicts with it then move. `OPAQUE(z)` after
  the shift does not stop this: the asm is not volatile and its output
  is unused, so flow deletes it (chunk_65, group D23d).
- **A local tied to what it's computed into: keep it live past that
  insn (`KEEP_LIVE`).** Local alloc's `combine_regs` puts an insn's output
  in its input's quantity when the input is local, the output has no
  quantity yet and the input dies there. The original's separate
  registers for an index and its `<< 2` (`n->m_210` in `$a2`, the shift in
  `$a0`) need one of the three broken. A variable read again after the
  shift by an empty volatile asm (`KEEP_LIVE(j)`, no instruction) breaks
  the third, and the index keeps its load's place in the block, where a
  pinned index (a hard register set: no `birthing_insn_p` raise) or one
  set twice floats above the loads before it. With the lane live, the
  row's index (`n->m_1F8`) took the original's `$v1` only pinned. chunk_43's
  `MotoAi::PickLane`, 6 aligned since wave 9 to matching (group D28). The
  same pass's four-pin route (table, lane, scaled lane and row pointer,
  the row's sum as `o + (int)rows` so the scaled lane comes first as an
  array index's would) reached 1, the pinned loads in the wrong order.
  The same holds for a hard register's suggestion: an `or` into a
  pinned variable (`xy0 = lo | (y << 16);`, `xy0` pinned to `$t7`) where
  its first operand dies makes local alloc try `$t7` for it first, and the
  `andi` goes straight into `$t7`. With `KEEP_LIVE(lo)` after it the
  suggestion fails and `lo` takes a register of its own, as the
  original's (chunk_07b's `SkidMarks::DrawSeen`, group D64, with the same
  for `x1` and its `andi`: 18 to 15 aligned, 4 with the rest of the
  group).
- **A temporary in the register of a value that died just before
  (`KEEP_LIVE` on the neighbour).** The original's `andi` (x's low half)
  is in `$v1` and `dy` in `$v0`, where `dy`'s add comes before the `andi`.
  If nothing overlaps the temporary's life, local alloc gives it the
  first free register, `$v0`. A local can't get `$v1` while `$v0` is
  free. What worked for chunk_07b's `SkidMarks::DrawSeen` (group D69, 4
  aligned to a match):
  - The temporary is one variable set at both places (a global
    pseudo).
  - `KEEP_LIVE(dy)` goes between its set and its use. `dy` now conflicts
    with it, and no insn moves (a `do` around the add moves it instead:
    the loop note is a sched2 barrier, and the `andi` stays above the
    adds).
  - The `KEEP_LIVE`'s reads count as references: one at the first node
    and two in the loop put `dy` above the temporary in global alloc.
    `dy` takes `$v0`, and the temporary `$v1`.
  Check global alloc's order with `tools/regprio.py`. With `KEEP_LIVE`
  after the `or`, `dy`'s life is longer, its priority drops below the
  temporary's, and the two swap registers.
- **An asm's temporaries skipping a free register: a block-local kept
  live across the asm (`KEEP_LIVE`).** This is the same lever as the
  previous one, for local pseudos. An asm's early-clobber outputs have
  one reference each, so they are local alloc's last picks and take the
  lowest registers still free over the asm. When the original's skip
  one that ours take (`$a0`), find the value that held it just before.
  Read it into a block-local and add `KEEP_LIVE` on it after the asm
  (no instruction). It keeps that register over the asm, and the
  temporaries move one up. chunk_52's `Display::DrawArea` (group D72):
  the first link's `gOtBuffer` as `ob`, with `KEEP_LIVE(ob)` after
  `ADD_PRIM52`, gives `$t3`/`$t2` for `$t2`/`$a0`, 32 to 28 aligned.
  The local alone is no help. Inside a block that sched1 or sched2
  reorders, the volatile asm is a barrier: in chunk_17's `Cockpit::Draw`
  scaling, `KEEP_LIVE`s between the elements were 22 to 53 aligned.
- **A free register skipped because a lower pseudo prefers it: give that
  pseudo a hard conflict there (`KEEP_LIVE` on a local).** Global alloc's
  pass 0 leaves out of a pseudo's choice every register that a
  conflicting pseudo of lower priority prefers (prune_preferences'
  `regs_someone_prefers`). A preference comes from an insn's first
  operand (`andi $v1, b, 0xFFFF` gives `b` a preference for `$v1`), and
  prune_preferences drops it when the register is a hard conflict of
  the pseudo. So when the original's high-priority value takes a free
  register that ours skips, find who prefers it (`;; N preferences:` in
  the `.greg` dump of `tools/regprio.py --keep`), and keep a block local
  that sits in that register live over part of its life. chunk_57's
  `CModuleMr3::ProgressGaugeDraw` (group D73): the half width `h` skipped `$v1` for `b`;
  the product's copy (`int m = MULSHIFT(...)`, local, in `$v1`) behind
  `KEEP_LIVE(m)` after `w = b - a` makes `$v1` a conflict of `b`, and `h`
  takes `$v1` as the original's (with a `KEEP_LIVE(w)` making `y` skip
  `w`'s `$a2`: 52 to 46 aligned). With no block local at hand,
  `CLOBBER_REG` of the preferred register while the lower pseudo is
  live does the same: its second arm's `a` prefers `$a0` (its `sll`'s),
  and `CLOBBER_REG("$4")` after `b = a - 20` gives `w` the original's
  `$a0` (group D75). Where a barrier in that pseudo's life would reorder its
  block, pin it (and the higher-priority value that took the register
  first) to the original's register instead: chunk_07's `Particles::Draw`
  pinned the ramps' `c` and `w` (which prefers `$a2`) to `$a3`, and `d`
  took the original's `$a2` (81 to 66 aligned; `CLOBBER_REG("$6")` in
  `w`'s life 183-197, group D79).
- **Two globals swapped: move one between its neighbours' priorities
  with its life.** When the original's order of two globals is the
  reverse of ours, the one allocated first can be pushed below the
  other with a `KEEP_LIVE` that lengthens its life (priority is
  `floor_log2(refs) * refs / live`). Each `KEEP_LIVE` in a loop adds two
  references, so it may overshoot the next pseudo down as well; moving
  the variable's first read one block later (after an `if`) shortens the
  life by the few insns needed. chunk_57's `CModuleMr3::ProgressGaugeDraw` (group D75):
  `side` with `KEEP_LIVE(side)` at the arms' join (`skip:`) fell from
  7692 to 3830, below `b` (4286) but also below the racer pointer
  (3879); read after the colour's test, 4000, and `b`, `side` and the
  pointer take the original's `$t1`, `$t2`, `$t3` (46 to 40 aligned).
- **A copy before a packet step after a link: reload_cse's.** The
  `addu $v1, $s4, $zero; addiu $v1, $v1, N` after an `ADD_PRIM`-style
  asm whose input is a global (`gPacketNext`) is no copy in the RTL:
  the asm's `(mem)` input is reloaded into a spill register, and
  reload_cse turns the step's own load of the global into a copy of it.
  Where the original copies from a register that held a value just
  stored to the global, its load survived both CSE passes; ours folds
  it (`q + 8`). A `KEEP_LIVE` between the store and the load keeps the
  load through cse1, not always through cse2 (chunk_69's
  `MenuBdVitesseDraw`, chunk_52's `Display::DrawArea`, group D75, both
  still open). In chunk_69 the folding pass is cse2: a `do { } while
  (0)` around the link ends cse1's block at its loop note, cse2 ignores
  loop notes, and in GCC 2.91.66 no volatile asm between the link and the
  step stops it. A `const` asm alias for the step is hoisted out of the
  loop, and a non-`const` alias, a volatile read or a `"memory"` clobber
  keep the load but leave it an `lw`, since reload_cse then has nothing
  to copy (group D76).
- **A chain of ties into a dying pointer's register: one local worked
  on in place.** Where the original computes a whole expression in the
  register of the pointer its first load came from (`lbu $a1, 0xE($a1)`,
  then every step `$a1`), write it as one local updated statement by
  statement (`lim = r2->m_0E; lim -= e1; lim <<= 11; lim *= frac; ...`):
  each step's output is the dying input's quantity, so local alloc ties
  them all. A constant multiply GCC splits into shifts and adds keeps its
  last shift's output in a temporary of its own (`$v0`) unless written as
  the split (`lim *= 25; lim <<= 7;` for `* 3200`). chunk_42's
  `MotoAi::Steer` (group D41c), mode 2's bound: 64 to 47 aligned, the
  block matching; written as one expression, or split but not in place,
  62-73.
- **One register per column of a matrix: one `int` per column, reused
  for every row and shifted in place.** chunk_17's `Cockpit::Draw` scales
  `out`'s nine `short`s by 4 with `$a2`, `$a3` and `$v1` holding columns
  0, 1 and 2 of every row (`lh`/`lhu`, `sll 16`, `sra 14` into the
  column's register). `int c0, c1, c2;` set from a row, `c0 <<= 2; c1 <<=
  2; c2 <<= 2;`, then stored, three times: each column is one variable
  set six times, its `sra 14` writes the column's register instead of
  being tied to the `sll`'s temporary, and sched1 no longer bunches the
  loads (group D76, 22 to 8 aligned, the scaling matching). Eighteen `short` locals in any order
  (1200 random orders and a hill climb, group D52), the same columns as
  `short`s (31-32) or as `x << 2` in the stores (116): 22 at best.
- **PRE across a wrap: `OPAQUE` the index where only one path leaves
  it alone.** chunk_05's `Track::Seek` reads `t->m_lists[ns]` for a count
  test, sets `ns = 0` on one path, and reads `tab[ns]` again after the
  join; GCSE's PRE kept the test's `ns << 2` for the later read (with
  `0` copied in on the path that zeroes `ns`), where the original computes
  it again. Even with `ns` pinned (a hard register) PRE did it. An
  `OPAQUE(ns)` right after the count is read gives `ns` a new value on
  every path to the join, so there's nothing to share; placed at the join
  it works too, but an asm insn starting the join keeps reorg from
  filling the test's delay slot with the join's first insn (group
  D24b).
- **A pinned pointer is out of GCSE's sight.** egcs's global CSE
  works on pseudos only: a pointer that GCSE knew to be `&o->m` at later
  copies (after joins), so that CSE folded each copy's word at offset 0
  into `m($s0)` and read the others through the pointer, reads all three
  through it once pinned. chunk_49b's `CanimMove::Update` needed the pin
  (unpinned, the pointer outranked the object for `$s0`), so its three
  later copies go through inlines that read the first word as
  `o->m.vx` and the rest through the pointer, as the folded original
  (group D24b). Same block as the pointer's set, CSE still folds the
  pinned register (the copy right after the set kept `0x44($s0)`).
- **An asm's result added in place: a new variable for the sum.** `y +=
  MULSHIFT(...)` with `y` set in both arms before it puts the sum in
  `y`'s register, and the asm's early-clobber result goes through a
  copy. The original's `addu $a0, $a1, $a0` (the sum in the product's
  register) is `z = y + MULSHIFT(...);`, one instruction fewer (chunk_08's
  `Motor::Torque`, group D29).
- **A load folded into an asm's operand: pin it.** combine folds a
  word load into an `asm`'s `"r"` input as a `(mem)` operand, and reload
  then loads it right before the asm into an address register of its
  own. chunk_04's `CollEdgeDistances` passes `*(int *)b` to
  `GTE_SET_LIGHT`; read into a local pinned to the original's `$v1` (or
  through `OPAQUE`) it stays a load of its own. Pinned with the other
  operands (and the GTE results the macro reads out) in the original's
  registers, written in the original's order, the function matched
  (group D24).
- **A local skipping the register it wants: reuse it for the call's
  argument.** A pseudo that conflicts with lower-priority pseudos
  preferring `$a2`/`$a3` skips both in global alloc's first pass
  (`regs_someone_prefers`), however high its own priority. If the
  original's value sits in an argument register and the function ends by
  passing something derived from it, write that back into the same
  variable and pass it: the variable then dies into the argument
  register, which gives it a preference of its own. chunk_35's
  `CModuleMr3::EntryGateTime` keeps `other` (the racer at the other end of a gap,
  -1 when there is none) in `$a3`; `other = o->m_race->m_placeOf[other]
  + '1';` before `RaceGap::SetTime(..., other)` gave it `$a3` and moved
  the two values it had pushed out (`$t1`, `$t2`) back: 21 aligned to a
  match (group D29).
- **A pointer reused across packets or loops: split it, or share it.**
  One pointer variable stepped through several packets is a global
  pseudo with many references, the highest priority, and takes the
  first free register; when the original's packets each have their own
  register, give each its own variable. chunk_52's `Display::DrawArea`:
  `q` for each branch's second packet moved `p` to the original's `$t0`
  and the parameters' copies along (58 to 48 aligned, 12 to 6 runs out
  of place). The other way round when one register holds what the C has
  in two: chunk_58's `Mr3Pic::Draw` steps `d` through the scratchpad
  in one loop and read a pinned `sp` (the same base) in the next; `d`
  set again for the second loop takes the original's `$t0` with no pin
  (group D29).
- **A pin's register passed on through copies: pin the one that lost
  it.** Global alloc gives a pseudo copied from a pseudo that dies there
  the source's register preferences (global.c's copy preferences), and a
  pseudo avoids, where it can, every register a conflicting
  lower-priority pseudo prefers (`regs_someone_prefers`). A pin's copy
  can so move registers far from the pin: in chunk_06's
  `Frustum::ScanSpan`, `t` pinned to `$a1` (`x0 = t` is then a copy from
  `$a1`) made `skip = x0` prefer `$a1`, and the walk's `run`, higher
  priority, left `$a1` to it: `run`, `p` and `skip` rotated through
  `$a1`-`$a3`. `-dg`'s `;; N preferences:` lines show it. Pinning `run`
  to `$a1` as well put the three back; the one place where `run` dies
  into a temporary then needed that temporary pinned too (local alloc
  suggests a dying hard register to the insn's output), `register int d
  asm("$3") = run - skip;` (group D24c, 21 aligned to a match).
- **A value of its own kept in a variable set later: its priority.**
  The same function computes the row (`s->m_z / 4096`) before the
  columns' quotients; as a variable of its own (or in a `do { } while
  (0)`, which keeps the copy before the test) it outranks the quotients'
  temporaries and takes their `$v0`. Computed into `rp`, the pointer it
  indexes (`rp = (Row06 **)(s->m_z / 4096); ... rp = (Row06 **)((int)rp *
  4 + r->m_1C);`), it shares `rp`'s lower priority and gets the original's
  `$a1` once the temporaries have `$v0` (group D24c). Into `n`, set later
  to the count, it took `n`'s `$t2`. The integer sum with the index first
  also gives the original's `addu` operand order.
- **A pin that changes the frame.** Pinning a value to a saved register
  (`register MATRIX *pr asm("$19")`) in chunk_48's `TrafficCar::Update`, whose
  differences were only which saved register held which address, took it
  from 26 to 153-167 aligned, 7 to 11 instructions longer: the allocation
  around it changes wholesale. Pins work best on temporaries.
- **A pointer set after the loop's hoisted constants: index, don't step.**
  In chunk_61b's `SceneLayer::Draw` the original sets the tiles' pointer
  (`addiu $s2, $s0, 0x60`) after the constants loop.c hoisted out of the
  tile loop; a pointer variable set before the loop and stepped at its end
  is set before them, whatever register it's pinned to. `Tile61 *t =
  ((Tile61 **)&z->m_60)[i];` lets strength reduction make the pointer,
  which loop.c puts after the hoisted insns, as the original's (group
  D21). The same for a list filled under a condition: chunk_31's
  `Race::SortPlaces` pushes onto `a` with `*pa++` (`pa = a` in the loop's
  init), and the original sets `$s4` after the givs' inits (`r + 0x40`,
  `k + 4`); `a[na++] = ...` lets loop.c make the pointer, set with the
  givs, after them (group D23c, 14 to 13 aligned, then a match with two
  pins on temporaries).
- **A copy the original compares: both sides pinned, the copy behind
  `OPAQUE`.** chunk_73's `Card::DirRead` stores the count (`$a0`) and
  compares the index (`$v1`) with a copy of it in `$v0`, made in the
  index load's delay slot. Read back as a pseudo, CSE replaces the
  re-read with the count's register and combine folds the copy into the
  branch; a variable that CSE keeps as the class's first register
  (used again in the other arm) keeps the copy but in the block before
  the test. In a statement expression, `register int i asm("$3") =
  Card::s_dirIndex[0]; register int v asm("$2") = Card::s_dirCount[0];
  OPAQUE(v); i != v;`, the copy stays, and with both pinned sched1 keeps
  the source order (the index's load first; as a pseudo set once it is
  boosted to just above the branch and the copy comes out first). Each
  of the three is needed (12 to 16 off without one), and the other arm's
  count needed its own `$a0` pin only once its test was written this
  way (D20 had found that pin lengthened the multiply): 15 aligned to a
  match (group D20b). When a pin seemed to make things worse, try it
  again after the next fix.
- **A branchless abs test whose result isn't in the dying register.**
  chunk_18's `CrashBody::Move` tests `|x| > 3000` as `lw $v1; sra $v0,
  $v1, 31; xor $v1, $v1, $v0; subu $v1, $v1, $v0; slti $a0, $v1, 0xBB9`,
  and a pointer live across the tests sits in `$a1`. Local alloc ties the
  plain macro's chain into one register and the `slti` reuses it (`$v0`
  everywhere, the pointer in `$a0`). A statement expression with the
  field and the test pinned, `({ register int x_ asm("$3") = (v); int s_
  = x_ >> 31; register int c_ asm("$4"); x_ ^= s_; x_ -= s_; c_ = x_ <
  (k); c_; })`, gives all of them (the sign takes `$v0` by itself, and the
  pointer moves to `$a1` since `$a0` is busy): 42 to 12 aligned (group
  D78; one pin alone: 26 or 38).
- **A compare's constant pinned, so a call's result keeps `$v0`.** When
  the original tests `r = f(); if (r == -1)` as `addiu $v1, $zero, -1;
  bne $v0, $v1` and uses `r` in `$v0` in the other arm, but ours copies
  `r` to `$a0` and loads the `-1` into `$v0`: the constant is local to the
  block, so local alloc hands it `$v0` before global alloc sees `r`.
  `register int m1 asm("$3") = -1; if (r == m1)` frees `$v0` for `r`
  (chunk_18's `CrashBody::Move`, group D78).
- **A copy into a join's pointer, stepped at the join: both pinned.**
  chunk_57's `MapMarker::Draw` ends each arm with `addu $v0, $a0, $zero`
  (the draw mode packet's pointer copied to the join's) and steps the
  copy at the join (`addiu $v0, $v0, 8`, then the store of
  `gPacketNext`). Written `q = r;` in each arm and `gPacketNext = (u8
  *)(q + 2);` after, `q` and `r` share a register and the step is folded
  into each arm. Pinning `r` to `$a0` (a block local, `register u32 *r
  asm("$4") = (u32 *)gPacketNext;`) and `q` to `$v0` kept the copy and
  the step apart, and the pin on `q` also took `$v0` from the arm's
  last `ot`, which then took the original's `$v1` (17 aligned to a match;
  `r` alone 48 to 36, `q` alone 72). The copy before the last link
  instead (so `q` lives across it) puts `q` in the asm's input.
- **One shift statement split to order sched1's picks.** The same
  function computes two flags from one word, `edge = (fl >> 1) & 1` and
  `show = (fl >> 2) & 1`; the original computes `edge` first, so `edge`
  is live over `show`'s shift and takes `$t0`. Neither declaration order
  nor plain/`u32` types changed GCC's schedule (it always did `show`
  first, `edge` in `$v0`); `int edge = fl >> 1; edge &= 1;` did, and a
  pin of `fl` added for the same block was no longer needed (group D32).
- **One pointer for the array it fills and the list it walks.** The same
  function fills its markers through `m` and walks the sorted list
  after the call through `p`; the original has both in `$t2`. One
  variable for both (`for (m = list; m; m = m->m_0C)`) gave that, and
  made a loop's hoisted constants a few insns longer-lived, which moved
  the next loop's table address into `$t9`; reading that table through
  a pointer local to the loop body (`int *sh = &gMapDistanceShifts[s];`) put it
  back (group D32).
- **A `u16` local, sign-extended where it's used.** chunk_60's
  `WorldView::Draw` loads two `short` fields with `lhu` and sign-extends
  them (`sll`, `sra` 16) only where they're tested and divided by. A
  `short` local gives `lh` (MIPS promotes it at the load), and a test of
  `(short)h` is folded into a test of `h`; a `u16` local, extended into
  an `int` that is tested and divided by (`e = (short)h; b = e ? x / e :
  0;`), gives the original's. Read after the difference that uses the
  same field, or CSE reuses that load.
- **A call in both branches.** chunk_64's `AnimTrackPlayer::Start` passes either
  its argument or a field to one call; the original copies both
  candidates into registers before the stores ahead of it (the
  argument already in `$a1`). `if (b) f(p, b); else f(p, t->m_10);`
  gave it; choosing the argument first (an `if` or `?:`) didn't.
- **A flag set in an `if` with no `else`: a barrier in an `else`.**
  `c = 0; if (t) c = 1;` becomes a store-flag (jump.c finds the constant
  set of `c` before the `if`). `} else { DELAY_SLOT_BARRIER(); }` keeps
  the branch, and the 1 goes in a `j`'s delay slot over the empty arm.
  Unlike an `OPAQUE` on the 0, it adds no reference to `c`. It also
  blocks reorg from stealing the arm's next insn into the previous
  branch's slot. chunk_32's `CModuleMr3::Draw`, with the 0 set in the
  enclosing test (`if (q && (c = 0, !q[0]))`) to put it in that test's
  delay slot (8 to 7 aligned, group D25b). It matched without the barrier,
  with a value set in both arms (below, group D25c): try that first when
  the original has the arm's next insn in the previous branch's slot.
- **One variable for two blocks' values: a saved register shared the
  original's way.** When two values in different blocks take each
  other's saved registers, check whether the original keeps one of them
  in the register an earlier block's value used. If so, they may be one
  variable. chunk_32's `CModuleMr3::Draw` passes 0x100 to the first block's
  calls and a flag to the second's; with `c = 0x100;` before the first
  loop and `c` passed there, `c` is live beside the first block's `f` and
  can't take `f`'s `$s3`. The second block's hoisted 0x200 then gets
  `$s3`, as the original's, where by priority alone the flag (4
  references over 32 insns) outranked it (group D25c).
- **The same assignment in both arms: a branch, a `j` and both delay
  slots.** When the original has `bne` with a value in its slot, then
  `j` with the then arm's value in its slot, then the same value again
  for the other path, the source set it in both arms (`if (t) { w =
  0x200; c = 1; } else { w = 0x200; }`). The else arm isn't empty, so the
  jump pass keeps the branch (no store-flag) and the `j`; reorg fills the
  `bne`'s slot with the then arm's copy. Unlike a barrier in the else arm,
  it leaves reorg free: `stop_search_p` stops at any asm insn, empty or
  not (chunk_32's `CModuleMr3::Draw`, group D25c).
- **A loop that loop.c leaves alone: enter it at its test.** When the
  original's loop keeps its constants inside (nothing hoisted) but its
  values have a loop's register weights, write it as a real loop entered
  in the middle: `goto next; for (;;) { ...; next: c = *s++; if (c == 0)
  break; }`. The jump into the loop from outside makes loop.c skip it
  (no hoisting, no strength reduction), while flow still counts the
  loop notes' depth for global alloc. Entered at the top (`while`, `for`,
  `do`) loop.c hoists the constants; as a plain goto loop the values get
  no depth (the `do { } while (0)` in each arm that stood in for it).
  chunk_55's `Font::Draw` (six `do`s to one) and `Font::TextWidth` (#1617).
- **A pin that global alloc gives away: weight the value instead.** A
  local register variable (`register int lw asm("$30")`) isn't reserved:
  global alloc gave chunk_55's `Font::DrawKerned` giv for `&p[2]` the same
  `$fp`. Without the pin, more references to the line width raised it
  above the giv, so it took `$fp` and the giv went to the stack, as the
  original's (111 aligned to 7 with the shared glyph variable and plain
  `gOt` read, group D31). First with a `do { } while (0)` around its add and
  its test; since #1617 with each case of the switch advancing the pen and
  the width itself (`cx += adv; lw += adv; break;`) instead of once after
  the switch: flow counts each copy's references, and the jump pass's
  cross-jumping merges the copies after allocation (same size).
- **A copy of a pointer live across an asm: `OPAQUE` on the copy.** When
  the original keeps `p` in a second register past an `ADD_PRIM55` (its
  temporaries then skip that register), `u32 *q = p; OPAQUE(q);` before
  it keeps CSE from folding `q` back into `p`; the next pointer is then
  `q + 2` (chunk_55's `Font::DrawKerned`, 7 to 1 aligned, group D31).
  Where the original makes the copy after the asm, `OPAQUE(q)` goes
  after it, then a `DELAY_SLOT_BARRIER()` (group D31b, below).
- **A register held across an asm without changing its value's
  priority: copy it into a register variable, `KEEP_LIVE` after.** An
  asm's `=&r` temporaries (lowest priority, one reference each) take the
  lowest registers free over the asm. When the original's skip `$v0`
  because a value is still in it, keeping that value live (`KEEP_LIVE(v)`)
  stretches its life and lowers its priority, so the block's other
  constants take other registers; pinning it (`register u32 v
  asm("$2")`) makes its `sll`/`or` set a hard register, which changes
  sched1's order and the constants' registers again. Instead keep `v` a
  plain local and copy it into a register variable after its last use:
  `register u32 hold asm("$2") = v;` before the asm, `KEEP_LIVE(hold)`
  after. `v` dies in the copy, so local alloc ties it to `$v0` and
  deletes the move (no instruction), its life and priority unchanged,
  and `$v0` is live across the asm (chunk_55's `Font::DrawKerned`: the
  last packet's mode word, 4 aligned to 0, group D31b). The register held
  need not be live at the asm itself: local alloc widens each quantity's
  range by a few insns, so a value dying just before the asm keeps the
  temporaries out too. chunk_65's `RenderVertex::DrawQuad` (group D33, 17 aligned to
  0): the entry's offset `z * 4` pinned to the original's `$a0`, used by
  the entry's add (`register int z4 asm("$4") = z * 4;`), no `KEEP_LIVE`:
  a copy into `$a0` between the add and the asm made the entry's life
  longer and its priority lower than the temporaries', and it took `$a2`
  for `$v1`. The same function's FT4 held its 9 in `$v1` with the
  dying-copy form, so the code's shift skipped `$v1` for `$a0`.
- **A second set of a hard register moves the first one's insn.**
  sched1 ranks a set of a register whose `REG_N_SETS` is 1 as a birth;
  pinning a value to `$a0` in two branches makes it 2, and the first
  branch's `sll` into `$a0` moved to the top of its block (chunk_65's
  `RenderVertex::DrawQuad`, group D33). A `DELAY_SLOT_BARRIER()` after the store it
  followed in the original kept it there.
- **A load and a constant at the same priority: a `do` around each.**
  Two block-local pseudos of equal priority go in the order they are
  first set, so a load set before a constant takes `$v0` first. A `do {
  } while (0)` around the constant's store reorders them (the barrier
  changes the lives), and one around the load keeps the scheduler from
  putting the load between an earlier constant's `lui` and `ori`
  (chunk_55's `Font::Draw`, the icon's closing packet, group D29b).
- **A constant loaded in a branch's delay slot: set it in both arms.**
  When the original loads a constant in the delay slot of an `if`'s
  branch and both arms use it, setting it before the `if` puts it in the
  test's block, where sched2 can take it ahead of the test's other
  inputs (an insn independent of the last one scheduled ranks first),
  and the order around the test changes. Set at the top of both arms,
  it's out of that block, and reorg fills the slot from the fall-through
  arm. chunk_08's `Motor::Torque`: `s = 12;` in both arms of the power
  curve's test, the last step of 34 aligned to a match (group D29).
- **A zero in the `else`'s delay slot, and a `j` over it.** The same
  function's quotients are `beqz x, else` with the zero in the delay
  slot, the division, then `j join` with the join's first instruction in
  its delay slot: `a = x ? y / x : 0;`. As `a = 0; if (x) a = y / x;`
  there's no `j`.
- **One address unsplit: declare the symbol small.** When one address is
  an `la` the scheduler leaves alone (its `lui` not moved into a branch's
  delay slot) while the chunk's other addresses are split, declare that
  symbol as an object of 8 bytes or less (`extern int gCheatSeqs;`, passed
  as `(char *)&gCheatSeqs`): GCC accesses it `$gp`-relative, and maspsx,
  the symbol not being one of the chunk's small globals, expands that
  into one `la` (chunk_69's `MenuStartCheatKey`, from 86 off to 0 with two
  other changes).
  The same declaration is the fix when a global's address (or a pointer
  global's `lui`) is kept in a saved register across calls or hoisted out
  of a loop where the original builds it again at each use: each use is
  then its own `la` (or `lui`/`lw` for a read), which CSE and loop
  optimisation leave alone. chunk_58's `MapMarker::Reset` (2 off to 0),
  chunk_72's `Vrm::FillTable` (32 to 0: the sounds' data pointer read with
  its own `lui` in the loop), chunk_71's `Game::Setup` (21 to 12) and
  chunk_57's `Dashboard::Show` (142 to 99, the frame back to 0x28). Moving the
  calls into inline helpers doesn't help for a global's address: it is a
  constant to CSE, whatever the call's origin (#289's finding is about
  stack addresses).
- **The other way round: declare it unsized.** A global of 8 bytes or less
  that isn't one of the chunk's small globals is read `$gp`-relative by
  GCC, and maspsx expands that into a `lui` and a `lw` through the same
  register. When the original builds the high half in another register
  (`lui $v1, %hi(D)` then `lw $v0, %lo(D)($v1)`), it saw the global as a
  large object: declare it unsized (`extern Hook72 *Cd::s_readHook[];`, read as
  `Cd::s_readHook[0]`) and GCC splits the address itself (chunk_72's
  `Cd::ReadSectors`, from 2 off to 0). Check each read, not the global:
  chunk_34's `CModuleMr3::RaceOver` reads `gGameBonus` three times, the first
  split (the table form) and the other two through one register; with
  all three as a table, the two later loads took another register and
  their `-1` the second (group D32: 93 to 74 aligned with those two
  plain, 179 with all three plain).
- **An OR's operands in locals to keep their grouping.** GCC reassociates
  `(a << 16) | ((b << 8) | C) | d` and ORs the constant into the first
  operand. chunk_61b's `SceneLayer::Draw` ORs its code into the green, then
  that into the blue: `u32 b2 = a << 16; u32 c = (b << 8) | C; p[1] = b2 |
  c | d;` keeps it so, and lets two arms that differ only in `C`
  cross-jump from the OR on (group D32; `c` alone in a local is worse).
- **A packed word read as shifts, not bitfields.** When two branches each
  read a different field of the same packed word and the original keeps
  their code apart, read the word into a `u32` local in each branch and
  extract with shifts (`(int)(w << 10) >> 25`); as bitfields of one struct
  GCC merged the two branches' identical tails (chunk_61's `TrackCamAtPoint`,
  from 44 off to 0 with a shared `none:` exit for its two `return 0`s).
- **Per-function aliases of a global.** When only one function wants a
  global accessed the other way, alias the symbol for that function with
  `__asm__` instead of changing the chunk's declaration:
  `extern int D_800CB498_la __asm__("gHudSprites");` (used as `(Unit4C
  *)&D_800CB498_la`) makes it small for that use, one `la` each time;
  `extern int D_800D13D8_a[] __asm__("D_800D13D8");` makes a 4-byte global
  that isn't one of the chunk's small globals a split `lui`/`sw %lo`, not
  maspsx's `$at` form. chunk_45's `HudStaticInit`, `Sfx::LoadMenu`,
  `Sfx::FindBank` and `Sfx::LoadRace` matched with them.
  An array alias declared small fixes a loop's table too: chunk_38's
  `BikeControls::Combos` reads its `u16 [][9]` table in a loop where
  `-fmove-all-movables` hoisted the array's `%hi` out of the loop (then
  rematerialized through `$t8`); through `extern int D_800C6FD8_s
  asm("D_800C6FD8");` (read as `(u16 *)&D_800C6FD8_s`) it's one `la` in
  the loop, as the original's. (Since racebikes is built at -G5956 the
  table is small data itself: `gBikeCombos.m_keys[i][n]`, a struct's
  two-dimensional member indexed, adds the row's and the key's offsets
  first and the table's address last, as the original.) But a small alias whose address has a
  constant offset folded in (`((short *)&x)[i + 0x800]`) is a constant the
  loop pass hoists after all (chunk_42's `MotoAi::Turn`).
- **The base of an indexed address through an accessor.** When the
  original adds the index to the array's address (`addiu $v1, $s2, 0x470;
  addu $a2, $v1, $s4`) and GCC adds the field's offset to the index first,
  return the array from an inline accessor: `PlayerEntries(g) + i` (chunk_29's
  `CModuleMr3::SetPlayerEntry`).
- **A call's arguments read into locals in order.** `Display::DrawAreas`
  (chunk_52) matched once the four fields passed to a call were read into
  locals first; read in the call's argument list, GCC loaded the stack
  argument first, and hoisted a global's `%hi` out of the loop into a saved
  register.
- **The same statement at the end of both branches (cross-jumping).**
  When the original does something once after an `if`/`else` that GCC, given
  it once, folds into what comes before or after, write it at the end of
  both branches. Jump optimization merges the branches' identical last
  instructions into one tail after the join, late enough that combine has
  already run. chunk_71's `MenuOptionClose` passes `gGameSettings + 0xE0` as an
  `la` and an `addiu` of 0xE0 in the call's delay slot: `q = (u8
  *)&gGameSettingsSmall;` at the end of each branch, then `SoundSettingsApply(q +
  0xE0)`, matched; GCC folded the offset into the `la` every other way.
  chunk_65's `Vector3::ShiftTo22Bits` shifts a vector's components in both branches
  and stores them once: written `v->x <<= n; ...` in one branch and `v->x >>=
  n; ...` in the other, the stores are cross-jumped into one tail with the
  original's registers (12 off before, with locals stored after the `if`).
- **Which tails cross-jumping merges: what follows the `if` decides.**
  jump.c tries each unconditional jump against the code before its target
  label first (one matching insn is enough), and only when that fails
  against the other jumps to the same label (two needed). Jump threading
  runs first, so a jump to the end of an arm that is itself followed by a
  jump past the outer `if` is sent to the outer end, and is then merged with
  whatever precedes that: the last arm's call. chunk_27's
  `CModuleMenu::Start` prints the SDF file's name in two arms of `if
  (o->m_B4)`, the language number's test and the `sprintf` in each (an
  inline returning the number sets the name's address after the
  fallback's load, since the call's arguments are set at the join): with
  one `Sdf::Load` after the outer `if`, all three jumps went to the second
  arm's call. With the `Sdf::Load` written in both arms, nothing follows the
  inner `if`'s end, so its first arm merges with its fallback from the
  format's address on, and the two arms' loads then merge from the call
  on, the original's layout (4 to 2 aligned, group D20). When the
  original's arms share a tail but jump to a call in another arm, look for
  code after the `if` that the original had in each arm.
- **A value read once and stored twice.** When the original loads a word
  once and stores it to two places, read it into a local and store the
  local twice; a store from the copy already made (`q[3].m_08 =
  q[0].m_08;`) or a chained assignment orders the loads and stores
  differently. chunk_65's `RenderVertex::DrawEdge` (37 off to 0) builds a
  quadrangle's four vertices from two that way, with the same locals reused
  for the second vertex as the original reuses its registers.
- **A dead store makes CSE forget an address.** When the original stores
  through a pointer `q = &h->m_08` kept in a saved register, and GCC instead
  stores through `h + 8` and keeps `h` too, the first CSE pass has rewritten
  the store's address from its equivalence (equal address costs, the sum
  preferred). Assigning `h` again after `q` is computed, before the store
  (`h = 0;` after the first call), invalidates that equivalence; the store
  is dead and flow deletes it, so it costs nothing. chunk_69's
  `MenuSrChampPreOpen` matched (4 off) and `MenuSrSinglePreOpen` came from 70 to 7 off.
- **A loop's next value read in its test.** chunk_65's `BitStream::WriteVar`
  reads a varargs list until -1. Written `w = va_arg(ap, int); while (w !=
  -1) { ...; w = va_arg(ap, int); }`, the bottom load went straight into
  `w`'s register; written `while ((w = va_arg(ap, int)) != -1)`, it's loaded
  into `$v0`, tested, and copied to `w` in the back branch's delay slot, as
  the original's.
- **A constant stored in both branches.** `if (f) s->k = 0x1555; else s->k
  = 0x1000;` gives the original's `j` over the second constant, both in one
  register, and one store after the join (cross-jumped); `s->k = f ? 0x1555
  : 0x1000;` or a local gave a preset constant overwritten in the branch's
  delay slot (chunk_65's `Screen::AllocOt`).
- **A call's result stored after other stores.** When the original loads a
  later call's stack argument into a register other than `$v0` while `$v0`
  still holds an earlier call's result, the result's store comes after the
  other statements: `int t = f(...); D_a = 0; D_b = -1; D_c = t;` (chunk_71's
  `Game::Setup`, 12 off before).
- **A bit test as an empty `if`.** When the original tests a flag with
  `andi`, then `bnez` past the work, and GCC gives `xori`/`andi`/`beqz`
  for `if (!((f >> 1) & 1)) {...}`, write the test the other way with an
  empty body: `if ((f >> 1) & 1) {} else if (k < 2) {...}`. In chunk_71's
  `GameState::ChampRaceDone` that also gave the original's two saved registers (14
  off to 0, with the flags word a `u32` for the `srl`).
- **Case labels inside a fall-through chain.** When a jump table sends
  cases to different points of one run of tests (`if (r == 7) ...; if (r
  == 8) ...`), each case has its own label before its test and falls
  through: `case 7: if (r == 7) ...; case 8: if (r == 8) ...`. With the
  cases on one label the code is the same, but the table in `.rodata`
  sends them all to the first test; `tools/try_func.py` compares only the
  text, so only the full build shows it (chunk_70's `CardTask::SaveUpdate`).
- **A jump table from 0.** A switch whose table's first entry is the
  default's target and whose range test is `sltiu 7` (not `addiu -1`,
  `sltiu 6`) has a `case 0:`: spell it out on the default's body (chunk_57's
  `TrickMsg::Update`). The same for a table whose first two entries go to
  the end and whose range test is `sltiu 9` with no subtraction, though
  its lowest case is 2: an empty `case 0: break;` (chunk_20's
  `ScenePage::RunRules`).
- **A narrowed load and an inline.** A short set from an int field
  (`b.x = -o->m_298`) loads it with `lhu`; passed through an inline
  taking `int`s, it's the original's `lw` (chunk_41's `MotoAi::UpdateMatrix`).
  A plain `int` local does it too: chunk_57's `RaceGap::Slide` has
  `t->m_58[i] -= gTimerFrameMs;` (short minus a global int) as `lhu`, and
  `int d = gTimerFrameMs; t->m_58[i] -= d;` as the original's `lw`.
- **A result variable set at the top.** chunk_52's `Display::Clear` ends
  with `return 1`; it matched as `int ok = 1;` at the top and `return
  ok;` (the permuter). The constant is then set before the calls and kept
  in a saved register, as in the original.
- **A counter and an element pointer per loop, in a long function.**
  chunk_35's `CModuleMr3::BikesFrame` runs nine loops over the five bikes. With one
  `i` and one `b` for all of them, each loop's registers were off by one
  or two (100 off); each loop in a block with its own `int i; Bike35
  *b;` (and `b++, i++`) matched.
- **One counter per loop.** chunk_38's `BikeControls::Buttons` has a loop with
  no call and one with calls. One `i` for both put the first loop's
  counter in the second's saved register; a counter of its own left it
  in `$v1`.
- **One variable per path.** chunk_56's `ModelMesh::Part` allocates in one
  branch (the pointer kept across calls) and frees in the other (the
  pointer only read before them). One variable for both put it in a saved
  register on both paths; one declared in each branch left the freeing
  path's in `$a1`.
  chunk_60's `WorldView::MakePackets` is the same with a `switch`: its four cases
  each fill a packet, and their values declared once for the whole loop
  were long-lived pseudos that spilled; declared in each case's block they
  took the original's temporaries (312 off to 111).
- **Stack loads through one odd register are spills.** In a function with
  every saved register in use, `lw $t9, 0x10($sp)` before each use of a
  local (and `$t9` again for constants, `addiu $t9, $zero, 7`) is reload
  at work: `$t9` is the register it took, the values are pseudos with no
  register, and the stack words zeroed at the top are their spill slots.
  `WorldView::MakePackets`'s four list heads and tails looked like two arrays at
  `0($sp)` and `0x10($sp)`; they are eight scalars (`Prim60 *h0 = 0, ...`).
  Hoisted constants that get no register are reloaded the same way.
- **A constant argument through an inline function isn't folded.** GCC
  2.91.66 folds `1 < n ? 1 : n - 1` written as a macro into `slti $v1,
  $v0, 2`; through an inline function (`static inline int OtZ61(int z)`)
  the 1 is a pseudo by then and stays in a register for the test
  (`addiu $a0, $zero, 1`, `slt $v1, $a0, $v0`), as chunk_61's
  `SceneLayer::Draw` has it for its ordering table entry.
- **A flag set on every path before its `goto`.** The same function leaves
  its loop when a pool is empty, from any of four cases, and sets a flag.
  With `fail = 1;` once at the label the flag had three references and
  lost its saved register to the count; set in each case before the
  `goto` (the four `addiu $s3, $zero, 1` merged into one by
  cross-jumping), it has six and takes `$s3`, as the original.
- **Stack addresses kept or recomputed: inline functions.** GCC 2.91.66
  expands a call's arguments into pseudos, and CSE merges a local's
  address (`sp+0x58`) used by two calls into one pseudo, kept in a saved
  register across the calls between. Only the frame's first local escapes
  (its address is the frame register itself). Code inlined from an
  `inline` function is copied with each argument computed straight into
  its `$aN`, so CSE has nothing to merge: the address is computed anew at
  every call (`addiu $a0, $sp, 0x58`), as in many of the game's
  functions. A value passed into an inline function's parameter goes the
  other way: the parameter is a pseudo, so that address is kept. So when
  the original recomputes some stack addresses and keeps others, the
  recomputed ones are an inline function's locals or uses, and the kept
  ones its caller's or its parameters'. chunk_17's `Cockpit::PlaceCamera` matched
  with two inline helpers (a turn with its own matrices, the camera's
  offset with its own vectors), a caller-level matrix in a block passed
  into the first, and the translation passed through an inline accessor,
  `MatTrans17(&out)` (`return (Vec17 *)m->t;`), which kept `out.t` in
  `$s3` as the original does (found by the permuter, with the base built by
  the header-aware `mkbase_pp.py`). chunk_02b's three rotation functions
  came from 131 to 22 off with the whole body as an inline function
  called from the real one, the rotations through small inline helpers
  taking an `int` angle (the `lh` the original has) and the vector by
  pointer, and one translation through an accessor. No compiler or
  option changes this (2.7.2 to 2.95.2, GCSE, CSE options, `-O1`,
  `-fno-omit-frame-pointer`). In a loop the merged pseudo is also an
  invariant, which loop hoists into a saved register for the whole loop:
  chunk_06's `Particles::Emit` (group D50) had its two sums' `&q` in `$s7`,
  where the original has the constant 16 there and the distance in `$fp`.
  The first sum through an inline with its own `q` gave the original's
  three (96 to 75 aligned with the ramps' fixes). chunk_18's
  `CrashBody::Contact` case 0 (group D50, notes) is the same with `&r` and
  `&rc`, though the inline there moves the frame.
- **A bare stack address passed into an inline function is recomputed.**
  The inliner substitutes a constant-address argument (`&v`, `sp+0xA0`)
  into the body instead of making it a pseudo, so it is computed anew at
  each call inside, as a local's would be. To keep such an address in a
  saved register, as the original keeps some, hold it in a pointer local
  first (`pv = &v; px = &x;`) and pass or use that. chunk_31's
  `RaceEntry::Box` came from 118 to 87 off with the cross product's and
  the side vector's addresses in pointer locals (199 off with the two calls
  in an inline helper taking `&x, &v`).
  The other way, in a loop: where the original passes a block's
  matrices fresh to each call and ours has one hoisted pseudo per
  address (CSE merges the repeated `&r`, loop.c hoists it), put the calls
  in an inline taking the caller's matrices (`MulRotateTrans(&r, &t, &q)` for
  `MatMul` and the translation's `VecRotateGte`): the locals keep their
  slots, the addresses come out fresh, and the saved registers they had
  go to the original's constants. chunk_43's `MotoAi::Ground` (group D59,
  with the wheels' blocks moved, 135 to 101 aligned).
  The same shows in loads: a subtraction through an inline's pointer
  parameters reads every field at its stack offset, where the original
  reads the first at its offset and the others through the pointer
  (`addiu $v1, $sp, 0x44` then `lw 0x4($v1)`). Pointer locals in a block
  of the caller (`Vec40 *mt = (Vec40 *)r1.t, *et = (Vec40 *)m6.t;
  VecDiff(&d, mt, et);`) give that mix (chunk_38's `CModuleMr3::BikeDraw`; the
  same locals at function scope were hoisted too early).
  The other way round, stores at offsets from a saved register holding a
  struct's address (`sw 0x14($s0)`..`0x1C($s0)` for a matrix's
  translation) come from an inline taking the struct (`SetTrans40(mt,
  v)`): one taking `&mt->t` made a pointer to the member, which CSE then
  shared with a call's `&p->m_2A4.t` (chunk_38's `RaceEntry::CrashStep`).
- **A member array's address makes a pseudo of the struct's.** `(Vector3
  *)q.t` written in the caller is expanded as `&q` into a pseudo, plus
  the member's offset. CSE folds the sum to a constant, but keeps the
  `&q` pseudo, and from there to the end of the extended block it
  replaces every `sp+off` for `q`'s slot with that pseudo. That includes
  the constant addresses an inline passes bare, and another local's
  address if it shares the slot. Through an inline accessor (`return
  (Vector3 *)m->t;`, called `MatT43(&q)`) the address is formed inside
  with no `&q` pseudo, so the later uses stay fresh. chunk_43's
  `MotoAi::Ground` (group D80b): with the accessor, `x` (which shares
  `q`'s slot at 0x58) is passed fresh to the two calls of an inline and
  hoisted through a pointer set after it for the next two, as the
  original's. `-dt` (`gccdump.cse`) shows which insn sets the pseudo.
- **Where an inline's local goes in the frame.** An inline function's
  locals are given their stack slots when it is expanded, after every local
  of the caller's function body, and a caller's block-local declared after
  the call can share the inline's slot (its block ends there). So when the
  original's recomputed vector sits between two caller locals (chunk_49's
  `Traffic::Collide`: 0x60, the pushed direction at 0x70), declare it in the
  caller before the next one and pass its address in
  (`PlaceRef(em, ref, &v)`): a bare address is still recomputed at each call
  inside, and the slots come out in declaration order (218 off to 4).
- **An inline's local keeps its slot; a block's doesn't.** When a later
  block's locals skip a slot an earlier block had (chunk_35's
  `CModuleMr3::BikeEffects`: the second turn's `r` at 0x80 and `z` at 0xA0, 0x70
  never reused), the earlier block's local there is an inline's: the
  first turn calls `ForwardOfAngles(&r, &e, &d)` with `r` and `e` the block's
  (freed after it) and `z` the inline's (0x70, still taken). The second
  turn's `ForwardOfAnglesLocal(&e, &k)` has `r` and `z` the inline's, so they go after
  0x70 (147 to 99 aligned, the frame the original's).
- **An inline that reads its values itself.** chunk_29's
  `CModuleMr3::CameraAtPoint` (a view turned by two angles, then an eye placed and
  aimed) matched with chunk_17's recipe: the turn in an inline taking the
  player (`YawPitchView(p, &a, &out)`), the translations added in the caller
  through `MatTrans29`, and the eye in a second inline with its vector
  local and the result's address in a pointer local. With the two angles
  passed as `int` arguments both were loaded before the first call; the
  original loads the second after it, so the inline reads `p->m_140`
  itself. Its sibling `CModuleMr3::CameraBody` (two turns) gets its four turn
  locals in the original's four slots only with both turns in one inline:
  two calls of a one-turn inline share their locals' slots.
- **Only the part with the calls in the inline function.** With the whole
  body inline, the code after the calls (a copy of the real function's
  local, `cur`) read it at fixed stack offsets; the original reads it
  through a pointer (`lw 0x10($sp)`, `lw 4($v1)`, `lw 8($v1)`, an inline
  helper's parameter). chunk_02b's rotation setters matched with only the
  rotation inline and the rest in the real one, and the matrix the original
  keeps in a saved register (`mx`, the frame's first local) declared in the
  real function and passed in. chunk_09's `CobjetMotoHumain::MatrixFromAngles` (151 to 2 off)
  the same way, plus an inline taking `&w` to keep that address from the
  first call, as the original does.
- **A parameter copied into a local.** When two saved registers are swapped
  between a parameter and a value computed from it, copy the parameter into
  a local first and use the copy (`Arg22 *cc = c; g = cc->m_04;`): chunk_22's
  `SceneKeyUp` and `SceneKeyDown` matched (12 off each before). A sweep
  over a chunk's parked functions trying each parameter copied is cheap and
  found that one; on others it only came closer.
- **A value assigned to a second variable as well.** When the original
  copies a register (`addu $a2, $a0, $zero`) and reads one field through the
  copy after a branch, assign the load to a second, otherwise unused
  variable too (`r = run = o->m_378; r->LengthFromLaps();`, `run` declared early).
  chunk_37's `CModuleMr3::RaceInit` matched this way (3 off before; from the
  permuter).
- **A parameter copied away in a function of one block.** When the
  original moves an argument out of its register (`addu $a2, $a0,
  $zero`) and uses the argument register for a value, but the function
  has no branch, the parameter was a global pseudo: there was a branch
  that the jump pass took out after flow had split the blocks. Two
  identical arms (`if (o->m_matp) { A } else { A }`) do that: the arms
  merge and the test goes with them. chunk_02b's `Cobjet::GetPosition` matched
  this way (16 off before; from the permuter). The test should be a
  value the arms use anyway, or its load stays.
- **A frame-time sum loaded in the original's order.** `p->m_30 +=
  gTimerFrameMs` loads the field first; when the original loads the global
  first, read it into a local before the `+=` (`int t = gTimerFrameMs;
  p->m_30 += t;`). chunk_08's `RiderState::AnimRide` (two of its last 22).
- **A pointer re-read where the next block starts, not where the last
  one ends.** A field pointer reloaded after calls (`m = b->m_5CC;` at
  the end of an `if` arm that calls) makes `m` a merge of two values at
  the join, which changes its life and the registers around it. Reading
  it again just before the block that uses it (`m = b->m_5CC; if
  (m->m_18) ...`) instead gives one value per block. chunk_12c's
  `CobjetMotoHumain::Springs` went from 20 to 6 aligned this way (from the permuter,
  which wrote it as `b->m_5CC->m_18` in place).
- **The permuter's uninitialised-variable finds are invalid.** It often
  scores best by reading into a copy of an uninitialised local
  (`r = da; GTE_GET_MAC13(r, db); ... d[0] = da;`), or by moving a GTE
  operation after the reads of its results; check that a candidate
  still means the same before reading its diff for an idea
  (chunk_04's `CollEdgeDistances`).
- The permuter (`tools/permuter_setup.py`) is the tool for this. Most of
  its suggestions are noise (dummy variables, `x++; x--;`); keep the idea
  behind a good one, written plainly (the `ClearFlags` case above).

### A store in a do-while (0)

A statement in `do { ... } while (0)`, as a macro of the SDK's kind wraps it,
puts loop notes around it, and GCC's scheduler doesn't move insns across
them. `LzssDecompress` (both executables' copies) stores each word through a
packed struct (common.h's `STORE_UNALIGNED`: GCC's own `usw`); written as a
plain statement or through an inline function, the scheduler puts the loop
counter's decrement before the store, and in the do-while (0) it stays after
it, as the original's (found by the permuter; issue #1589).

## Assembler-level fixes

### The match.h macros

| Macro | What | Case |
|---|---|---|
| `DELAY_SLOT_BARRIER()` | An empty `asm`: no instruction, but neither the scheduler nor reorg moves insns across it. | `RenderVertex::FaceOnScreen` (chunk_65): the `return 1` after the last test stays in the `jr`'s slot, the branch's slot a `nop`, as the original's. `RenderVertex::SplitEdge`, `RenderVertex::SubdivTri`: the first statements stay after the prologue's stores; `RenderVertex::SubdivQuad`: the last stores before the epilogue's loads. chunk_04's `CollPos::Move` (group D23): the first call's arguments after all ten saves (7 to 4 aligned); the parameters' copies are emitted before the body, so they still move up among the saves, and copying them into locals after the barrier gives the original's prologue; matched (group D23b) with `t` copied behind `OPAQUE` and `v` pinned to the original's `$s5` with no `OPAQUE` (Register allocation, "A pinned copy of a parameter that doesn't take"). |
| `OPAQUE(x)` | An empty `asm` that reads and writes `x`: GCC no longer knows what it holds. | chunk_55's `Font::TextWidth`: the string's copy out of `$a1` at the entry (Register allocation, "A parameter copied out of its register at entry"); chunk_52's `Model::DrawSprite`: an insn of its own between two neighbours ("An insn between two neighbours"). |
| `CLOBBER_REG(r)` | An empty `asm` that clobbers register `r`: GCC forgets what it held. | chunk_65's subdivisions: the original moves a parameter's copy into `$a3` (`$a2`) again for a call, where GCC sees the argument register still holds it and drops the move. chunk_43's `MotoAi::Lean` (group D20d): a global pseudo that prefers `$a0` (it is shifted from a byte loaded into `$a0`) takes `$a0` where the original's takes `$v1`; `CLOBBER_REG("$4")` while it is live makes `$a0` conflict with it, and it takes `$v1`. chunk_34's `CModuleMr3::RaceOver` (group D34b): the race pointer, kept from `$a0` the same way, takes the original's `$t0` ("A global pseudo kept off a register"). |
| `KEEP_LIVE(x)` | An empty volatile `asm` that reads `x`: no instruction, `x` stays live up to it. | chunk_43's `MotoAi::PickLane` (group D28): the lane index read again after its `<< 2`, so local alloc doesn't tie the two (Register allocation, "A local tied to what it's computed into"). |
| `KEEP_LIVE_G(x)` | `KEEP_LIVE` with a `"g"` operand: reload may give the asm `x`'s stack slot, or for a pseudo set once to a symbol the symbol itself, so it never loads `x` for it: no instruction where `KEEP_LIVE` costs a `lui`/`addiu`. | chunk_31's `CamCollider::ProbeFloor` (group D60): the four table pointers kept live past the second loop, so loop.c builds both loops' givs from them and reload rematerialises them through `$t6` ("Keeping a constant pointer live without a load"). |

### The GTE and other inline assembly

`lib/psyq/include/inline_c.h` has the GTE (coprocessor 2) as the game's code drives it
(`CobjetModel::DrawPrim`):

- **Single moves** (`GTE_CTC2`, `GTE_MTC2`, `GTE_MFC2`, `GTE_CFC2`): one
  instruction per `asm` statement, with registers GCC chooses, as the
  original's are.
- **One `mtc2` per `asm` orders the values' registers.** chunk_58's
  `WorkBuf::Rgb24To15` sets IR1-IR3 from a pixel's red, green and blue and reads
  ORGB back; with the three moves in one `asm` (three inputs) all three
  values die at it, red (loaded first) lives longest and global alloc gives
  it the last of the three registers (`$a1`, the original's `$v1`). As
  three `GTE_MTC2`s red dies at the first, the three live as long, and the
  tie goes to the first declared: 124 off to matching. The same function's
  copy to the scratchpad loads the four words into locals before storing
  them (both are `u32 *`, so the stores can't pass a later load), and a
  loop's count stepped before the last `mfc2` is `k--` written there,
  with `} while (k);` (it was 20 off as `while (--k)`).
- **A `nop` between a load and a GTE command: a macro with one `nop`.**
  maspsx adds a load-delay `nop` only when the next instruction names the
  loaded register, and a command written as `.word` names none. ASPSX
  didn't add one for a command either: chunk_54's `Model::DrawGT4Cell` has
  `lw $a2, 0($sp)` right before an `rtpt` and chunk_65's `RenderVertex::DrawQuad` an
  `lw` before an `avsz4` (a maspsx rule putting a `nop` before every
  command after a load breaks both). So where the original has a load,
  a `nop` and a command, the `nop` was the macro's: chunk_07b's
  `SkidMarks::DrawSeen` (group D64) has `lh $t2` (the next node), `nop`,
  `rtpt`, and takes a `GTE_RTPT_1()` (`"nop\n\t.word 0x4A280030"`, as
  chunk_54's `GTE_RTPS_1` and `GTE_CC_1`). Its asm with `next` as an
  input operand, or `%0` in a comment, adds nothing.
- **The drawing loops are C, with a copy for the `swc2`s.** chunk_53's
  and chunk_54's model loops (24 functions marked hand-written) project
  faces with `lwc2`, `rtpt`, `nclip`, `avsz3` and `swc2` and no `nop`s
  before the operations: local macros without them, the original putting
  the next face's index arithmetic there. Each stores the screen
  coordinates through a copy of the packet pointer (`addu $v1, $t0,
  $zero`): `q = p;` written after the `nclip`, `GTE_STSXY3(q, ...)`. With
  `p` itself GCC makes no copy; with `q = p` at the top of the loop the
  loop pass gives `q` a register of its own, stepped with `p`
  (`Model::DrawFT3`; issue-54-langimg-chunk53.md). The vertices are loaded
  one `lwc2` per `asm` (chunk_53's `gte_ldv3`, six `GTE_LWC2`s) and the
  screen coordinates stored one `swc2` per `asm` (`GTE_STSXY3`, three
  `GTE_SWC2`s: `Model::DrawFT4`'s store pointer needs it), the
  packet linked with a statement-expression `ADD_PRIM`, the depth limit
  written in its test (`z >= len - 5`) for `-fmove-all-movables` to
  hoist: with those `Model::DrawFT3` and `Model::DrawGT3` matched. A bit
  tested as `if (!((k >> 30) & 1)) continue;` gives `srl`, `xori`,
  `andi` and a branch on non-zero; where the original has `sra`, `andi`,
  `beqz` (chunk_53's quads, signed flags) it's the bit tested for the
  other branch: `if ((k >> 30) & 1) { ... } else { continue; }`.
- **A constant's two halves around another insn: the high half, `OPAQUE`,
  then the low half.** chunk_53's four quad loops (`Model::DrawG4Semi`,
  `Model::DrawGT4`, `Model::DrawFT4`, `Model::DrawF4Semi`) set the flags mask
  with `lui $s2, 0x7FC7`, then copy the face pointer (`addu $t5, $a3,
  $zero`), then `ori $s2, $s2, 0xE000`. GCC splits `int mask =
  0x7FC7E000;` into the same two insns, but both scheduling passes break
  ties on position and kept them together, before or after the copy, for
  every order of the declarations (the permuter found nothing either).
  They matched first (#363) with the halves as two instruction-emitting
  `asm`s; D35b replaced those with C:
  `mask = 0x7FC70000; OPAQUE(mask); g = f; mask |= 0xE000;`.
  `OPAQUE` stops CSE folding the or into one constant. The place of the
  `OPAQUE` is what matters: combine substitutes the constant into the
  asm's (tied) input, and reload then loads it into the mask's register
  right before the asm, so the `lui` lands wherever the `OPAQUE` is.
  With the `OPAQUE` after the copy (`mask = 0x7FC70000; g = f;
  OPAQUE(mask); mask |= 0xE000;`), the copy came first (2 off each); a
  `DELAY_SLOT_BARRIER()` after the set didn't help, for the same reason.
  A second `OPAQUE`, or a `KEEP_LIVE(mask)` after the set, gave the mask
  another register (16 to 49 off). So when a constant set seems to move
  past an `asm` that reads it, look at the `.combine` dump: the set may
  have been folded into the asm and rebuilt by reload
  (issue-54-langimg-chunk53.md).
- **A constant rebuilt in the loop: read it through a pointer set at the
  top.** chunk_53's code-table loops (`Model::DrawFT3Cell`, `Model::DrawGT3Cell`)
  hoist all their constants into saved registers but load the scratchpad's
  shift with `lui $v0, 0x1F80; lw $v0, 0($v0)` inside the loop. Read as
  `*(int *)0x1F800000` there, `0x1F800000` is a loop movable, hoisted after
  the others, so its life is the shortest and its priority the highest, and
  it takes a register another constant needed. `int *spad = (int
  *)0x1F800000;` at the top, with `spad[1]` and `spad[0]` for the reads,
  makes it one pseudo live from the start: the lowest priority, no
  register, rematerialised at its use as the original's.
- **A pointer's copy declared before the loop.** In a loop `g = f; f = g +
  1;` then loads through `g`, CSE names the pair by the register that lives
  longer: with `g` a loop-local that's `f`, the loads become `f - 0x1C +
  off` and the loop makes induction pointers of them (two extra registers,
  `Model::DrawFT3Cell` 162 off). Declared at the top (`Face53 *g = f;`, still
  reassigned in the loop), `g` is mentioned before the CSE block and is
  kept, and the loads stay `off($a1)` as the original's. `gccdump.loop`
  (`--cflags=-dL`) shows it as "dest address src reg" givs of `f`.
- **A copy made after the test it would overlap.** chunk_53's
  `Model::DrawGT3Cell` copies the packet pointer for its `swc2`s in the flags
  test's delay slot. Written before the `if (fl & mask) continue;`, the
  copy's register conflicts with the flags', and the register it gets
  instead pushes three other values out (the table spilled to the stack);
  written after the test, the delay slot filler still moves it into the
  slot and every register matches.
- **Two values set from locals, one move each.** chunk_61's
  `WorldView::DrawSectors` sets the Z averages' scale factors from two divisions:
  `GTE_SET_ZSF(a / x, b / y)` (one statement) or two `GTE_CTC2`s of the
  expressions swapped `$v1` and `$a0`; the quotients in locals first,
  then `GTE_CTC2(a, 29); GTE_CTC2(b, 30);`, matched.
- **Outputs listed in reverse for the saved registers.** chunk_53's
  `ModelMesh::DrawFT4Faces` saves the Z scale factors (`cfc2` from 29 and 30) in
  `$s2` and `$s3` across a call; two `GTE_CFC2`s, or one statement with
  its outputs in order, swapped them. `GTE_GET_ZSF(a, b)` reads both in
  one statement with `b`'s output listed first, which gave the original's.
- **Three values moved one statement each.** chunk_52's `Model::DrawSprite`
  reads MAC1-3 and sets them as the translation: with `GTE_GET_MAC(x, y,
  z); GTE_SET_TRANS(x, y, z);` (three outputs born in one insn, three
  inputs dying in one) local alloc gave them `$a1`, `$a0`, `$v1`, with any
  order of the outputs; three `GTE_MFC2`s and three `GTE_CTC2`s gave the
  original's `$v1`, `$a0`, `$v0` (10 to 6 off). `GTE_SET_TRANS` stays
  right where the original's moves can't be told apart from one
  statement's, so try both.
- **GTE loads and stores from memory.** `lwc2` and `swc2` with an offset
  from a pointer are `GTE_LWC2(r, off, p)` and `GTE_SWC2(r, off, p)` (the
  store clobbers memory), and depth cueing is `gte_dpcl()` with its two
  `nop`s; chunk_54's `Model::ApplyColour`, marked hand-written by splat, comes
  out as the original's loop with them (parked on registers only).
- **Fixed sequences** where the original's registers never change:
  `GTE_SET_ROT` loads the matrix through `$a1` and `$a2` in pairs;
  `GTE_SET_TRANS` and `GTE_SET_ZSF` move several values in one statement.
  chunk_56's `Shadow::FitGround` loads the matrix the same way through `$v0`
  and `$v1` (`GTE_SET_ROT_V`), then the translation shifted right by 4,
  alternating `$v0`, `$v1`, `$v0` with `$a0` free, which GCC doesn't do:
  `GTE_SET_TRANS_V` is that sequence as one `asm` (an assumption: a
  macro of the game's, like libgte's `gte_SetTransMatrix` with the
  shifts).
- **Constants through one register**: the original loads every vertex
  constant into `$t1` (`lui`/`ori`, `addu $t1, $zero, $zero` for 0, and
  reuses a 0 still there). That's plain constants, `GTE_MTC2(0xFF00FF00,
  0)` ... `GTE_MTC2(0, 5)` and `GTE_MTC2(0, 0)` again in the later block:
  CSE makes the 0s one value, live into that block, and GCC picks the
  instructions and `$t1` (group 1ac; until then a `register int r
  asm("$9")` set before each move, which a variable of its own set to 0
  can't replace: it lands in `$a2`, 8 aligned).
- **Short GTE functions are often C.** splat marks any function with a
  `mtc2`/`mfc2` hand-written. chunk_62's `SquaredLength3` (three `mtc2`s,
  `sqr`, three `mfc2`s and two adds) matched with `GTE_MTC2`,
  `gte_sqr0()` and `GTE_MFC2`, the first add written between the second
  and third `mfc2` (`a += b;`) where the original has it. One that ends
  with a `nop` in the `jr`'s delay slot GCC could have filled (chunk_65's
  `RenderVertex::ProjectVertex`) isn't.
- **The maths library's GTE functions are C, too.** chunk_67's vector and
  matrix products (`VecRotateGte`, `VecRotate`, `MatMulGte`) are
  single moves and `.word` operations without `nop`s between C that GCC
  schedules; the original's registers came from reusing variables as its
  registers are reused (a word of the input, then its shifted half, then the
  packed vector, then a column read back, all one variable: GCC 2.91 keeps a
  variable in one register for its whole life). A fixed sequence with
  scratch registers the original changes between functions is one `asm` with
  scratch outputs (`"=&r"`) instead of named registers (`GTE_SET_ROT_R`).
- **A copy of a pointer for one late use.** chunk_67's `MatMul`
  had two of its words in swapped registers (`$t0`/`$t1`) until the last
  `swc2`'s base was a copy of the output pointer taken a few statements
  before (`e = d; ... GTE_SWC2(11, 16, e);`, from the permuter). The copy
  costs nothing (it's coalesced), but it changes the order in which the
  pseudos are allocated.
- **Moves through one fixed register.** chunk_65's `RenderState::FaceIsFront` moves
  every value between the GTE and the stack through `$t3`, with other work
  scheduled between a move and its load or store: a `register int t
  asm("$11")` local and one single-instruction macro per move (`t = e.x;
  GTE_CTC2(t, 0);`, `GTE_CFC2(t, 0); m[0] = t;`).
- **Functions that look hand-written because of fixed registers.**
  chunk_67's `MatRotation` and `MatRotationV` read every GTE result
  through `$t4` and `$t5` and keep a `mult` apart from its `mflo` across
  GTE moves: two `register` locals in `$12` and `$13`, and the multiply and
  `mflo` as `asm`s of their own, give both exactly.
- **A column's two moves in one `asm`.** chunk_62's `AnimChannel::IkTurnTwoBones`
  rotates a matrix column by column, each column's two words loaded
  before both `mtc2`s (`lh`, `lh`, `lhu`, `sll`, `or`, `mtc2 $0`, `mtc2
  $1`): `GTE_SET_V0(xy, z)` and the like for vectors 1 and 2. As two
  `GTE_MTC2`s the third load waits for the first move (the `asm`s are
  volatile). The third word passed as a `short` is loaded with `lhu`;
  `(int)m->m[2][0]` gives the original's `lh`.
- **Two reads in one `asm` for two registers.** Two `mfc2`/`cfc2`s in a
  row whose results are both live get one register each only as one `asm`
  with two outputs (chunk_65's `GTE_GET_FLAG_MAC1`, as `GTE_GET_ZSF`).
- **A register variable set by an `asm`.** chunk_65's `World::Draw`
  points `$t9` at the scratchpad first thing (`lui $25, 0x1F80` as an
  `asm`, the `register` variable never assigned in C): assigned in C, the
  scheduler moved the next global's load above the prologue's stores.
- **A register the caller sets: a local register variable.** chunk_65's
  subdivision functions read the renderer's state through `$t9`, which
  their caller set, also after their own calls. `register Rnd65 *g
  asm("$25");` declared in each function, never assigned, reads it, and
  GCC doesn't save it around calls. cc1plus refuses a global register
  variable in a `.cpp` ("global register variable follows a function
  definition", even as the file's first line). For the permuter, the
  base declares a plain `Rnd65 *g;` and `compile.sh` adds the `register
  ... asm("$25")` back with `sed` (pycparser doesn't read it).
- **The stack on the scratchpad: C for the save and restore, an asm for
  the new `$sp`.** Several of the race's frame functions run calls with
  `$sp` in the scratchpad: `sw $sp, %lo(gSpadStackSave)($sN)` (the `%hi` in a
  saved register, hoisted), `li $sp, 0x1F8003F8`, the call, `lw $sp,
  %lo(gSpadStackSave)($sN)`. `SPAD_STACK(top)` and `SPAD_STACK_END()` in
  `include/langimg/spadstack.h` give it: the store and the load are C
  through a register variable (`register int sp_ __asm__("$29");
  gSpadStackSave[0] = sp_;`), so GCC splits the global's address itself;
  the `li` is an asm whose output is `sp_`, which GCC can't split but the
  scheduler moves other instructions around (the original's argument
  loads land between the store and the `li`). An asm `sw` with an `"m"`
  operand addressed through a full `la`; `sp_ = 0x1F8003F8` in C was split
  into `lui` and `ori`, the `ori` in the call's delay slot; a volatile
  asm kept the arguments after it (chunk_35's `CModuleMr3::BikesFrame`, chunk_33's
  `CModuleMr3::Frame`).
- **A `mult` inside an `asm` and the HI/LO hazard.** maspsx puts the
  `nop`s ASPSX needs between a `mfhi`/`mflo` and a `mult` only before a
  `mult` it recognises: `mult` and a tab. `MULSHIFT` wrote `mult %2, %3`
  with a space, so after a division by a constant (`mfhi`, one
  instruction, then the macro's `mult`) the original's `nop` was missing
  (chunk_15's `CobjetMotoHumain::SteerDigital`); the macro now writes `mult\t`.
- **Handwritten functions with an `asm` macro.** splat marks functions
  "handwritten" when they hold instructions GCC doesn't emit (here `sub`
  in a fixed-point multiply). They can still be C: the game used an `asm`
  macro, `MULSHIFT` (`include/mulshift.h`), and GCC built the rest around
  it (chunk_08).
- **A volatile `asm` makes GCC load constants again.** CSE forgets its
  values at a volatile `asm`, so a constant operand used by two of them is
  loaded twice; with a plain `asm` it's loaded once. `MULSHIFT` is
  volatile (`Motor::SpeedToRpm`).
- **The shape around `MULSHIFT`s shows in the shift's loads.** Three
  products in one expression load the constant shift once
  (`Plane::Dist`); three products in three locals, then summed, load it
  for the first two and again for the third (`Plane::SetPoint`); a sum built
  with `d = ...; d += ...;` keeps it in the result's register
  (`Plane::DistXZ`, chunk_65).
- **A copy out of a spill register after an asm: its output is its
  input's variable.** When the original's asm result lands in a spill
  register (`$s0`, saved but otherwise unused) and is copied straight
  back into an input's register (`or $s0, ...; addu $v0, $s0, $zero`),
  the asm's early-clobber output and that input were one pseudo: they
  get one register, and reload moves the output through a spare one.
  A macro writing its result into a variable, used as `MULSHIFT_TO(p,
  p, w, 13)`, gives it; `p = MULSHIFT(p, w, 13)` doesn't when `p` is
  block-local (the macro's own `r_` is another pseudo, and local alloc
  keeps it off the input's register). The constraints don't matter here:
  without the `&` the code is the same. chunk_15's `CobjetMotoHumain::SuspensionPitch`
  (107 to 15 aligned, group D86; matched in D86b); the constraints
  measured on every parked `MULSHIFT` user are in issue-65's Group D86.
- **A 64-bit square as an `asm` macro, its sum in C.** chunk_68's
  squared lengths do `mult x, x; nop; nop; mflo; mfhi` (the two `nop`s
  before `mflo`, not after: not GCC's `long long` multiply), then add the
  halves with GCC's registers: `lo = a + b; hi = c + d; hi += lo < a;`.
  `SQR64(lo, hi, x)` in `src/langimg/chunk_68.cpp` gives that shape with
  the halves as `u32`s; adding `long long`s orders the carry
  differently. When the original keeps each square in a register pair
  (`$t0`/`$t1`), a `long long` output (`"=r"(p)`, `mflo %0; mfhi %D0`)
  gives the pair. Read the halves through a union (`struct { u32 lo, hi;
  }` over the `long long`): `(u32)(p >> 32)` costs a `srl $x, $y, 0` and
  a zero. In chunk_68's `VecLengthSqShr` the pairs then came out right,
  but the sums didn't reuse them (21 off, from 14). Still about 18 instructions off in registers (four parked).
  To permute such a function, prepend the macro in `compile.sh` and leave
  the call in `base.c`: pycparser sees a call to an undeclared function.
  For a chunk's whole set of `asm` macros at once (`lib/psyq/include/inline_c.h`,
  `include/mulshift.h`, a chunk's own `GTE_` defines, `ADD_PRIM`),
  preprocess the base against empty stand-ins for those headers, so the
  macros stay calls, and prepend the real headers and defines to
  `compile.sh` (the second wave's group 3 did chunk_52's `Model::DrawSprite`
  and chunk_51's `SpriteDraw` so).
- **`abs` as a macro.** `sra`, `xor`, `subu` is `((x ^ (x >> 31)) - (x
  >> 31))`; GCC's `abs()` branches (chunk_68's `ABS`).
- **Divides and multiplies by hand: `asm` for each step.** Where the
  original has work scheduled between a `div` and its `mfhi` (`mflo $t0;
  sw $t0, 0($a1); mfhi $a0`), or between a `multu` and its `mflo`, the
  divide or multiply is an `asm` statement of its own and each move out of
  `LO`/`HI` another, all `volatile` (`DIV`, `DIVU`, `MFLO`, `MFHI`
  in chunk_74; `DIVU67`, `MULTU67` in chunk_67). A C division is one insn
  to GCC, its two moves together; a `long long` product takes a register
  pair (and the parameters out of their registers). A constant divisor
  passed as `"r"(10)` is loaded into a register at each statement: that is
  the "reload" the originals showed (`addiu $t0, $zero, 10` before each
  `div`), which a C variable (`int base = 10;`) kept in a register and a C
  constant turned into a multiply. chunk_67's `MathDiv64` and
  `MathSqrt64`, chunk_74's `TimeSplit`, `IntToStr` and
  `IntToStrPad` matched this way (from 75, 16, 24 and 16 off), and
  chunk_38's `FaceAnimSetFrame` (two loads between the `div` and its `mfhi`,
  then the `mflo`: the loads written in C between the `asm`s); maspsx
  adds the `nop`s before a `mult\t` after an `mflo` itself. A multiply with
  its `nop`s written before the moves (`multu; nop; nop; mflo; mfhi`) is
  one statement (chunk_68's `SQR64`, chunk_67's `MULTU67_LH`).
- **Two nops between `mflo` and a multiply.** The R3000 needs two
  instructions between a move from HI/LO and the next `mult`/`div`;
  ASPSX fills them with `nop`s, and so does `--div-no-checks`
  (`Motor::RpmToSpeed`).
- **Old-style varargs.** A list started from the last named argument's
  address, `(char *)&c + sizeof(c)`, stores that argument to its home
  slot a second time; `__builtin_next_arg(c)` doesn't (`CModuleGameMenu::SetText`).
- **Two styles of vector copy.** A copy written field by field (`d->vx =
  s->vx; ...`) interleaves loads and stores and lets GCC reuse values it
  knows; one read into locals first loads all three, then stores. Both
  occur, sometimes in one function; with many copies, try each site both
  ways (a small script, flipping one at a time and keeping what helps,
  took `CobjetMotoHumain::Place` from 161 to 71 off).
- **Several flags variables.** Reusing one local for three reads of the
  same flags word ties them to one register; the original read each into
  its own (`CobjetMotoHumain::FrameStart`).
- **A callee's return type.** A call to a function declared `void` and
  one declared to return something compile differently around the call,
  even when the result is unused: `$v0` is live afterwards in the second.
  `VecShr` (a vector shifted right) and `Ease::Ease` (a
  constructor) return their first argument, and `CobjetMotoHumain::PlaceWheels` and
  `__16CobjetMotoHumain` match only with that; `VecAddTo` must stay `void`
  for `CobjetMotoHumain::PlaceWheels`. The permuter finds these by changing declarations.
- **Divisors from the magic number.** A division by a constant is a
  multiply by `2^(32+s) / d`; compute `d` from the multiplier and the
  shift rather than guessing a round value nearby (`CobjetMotoHumain::ControlsStep`: 820,
  not 819).
- **Operands load in the order they're written.** `a > b` and `b < a`
  are the same test, but GCC loads `a` first in the one and `b` in the
  other (`CobjetMotoHumain::CrashedStep`).
  The same holds for a branch's registers: chunk_20's `ScenePage::GroupShow`
  compares with `bne $s4, $v0` (the found item first), which `p ==
  &s->m_4C[g].m_08[j]` gave; the other order swapped them.
- **Add into the locals, then store.** chunk_62's `AnimChannel::TreePositions` adds
  an offset to a vector into a local: with the three loads first, `x +=
  b->vx; y += b->vy; z += b->vz; t.vx = x; ...` matched, `t.vx = x +
  b->vx` took other registers. chunk_44's `HudItem::Place` the same with
  two coordinates (`a += oa; c += ob; o->m_34 = a; o->m_36 = c;`): with the
  sums in the stores even the function's first loads swapped registers.
- **Chained assignments for a reset.** chunk_48's `TrafficCar::Reset` zeroes
  a vector and an identity matrix's off-diagonal terms last field first:
  `v->vx = v->vy = v->vz = 0;` and `m->m[0][1] = m->m[0][2] = m->t[0] =
  0;` per row, in inline functions taking pointers (the first store at
  the field's offset, the rest through the pointer).
- **Field-by-field inlines for vectors.** `v->vx = 0; v->vy = 0; v->vz =
  0;` stores in that order, where a chained assignment stores the last
  field first; and a field-by-field copy lets GCC reuse values it knows,
  where a struct copy loads every field (`RiderState::Reset`).
- **An address computed through an inline.** A struct member's address
  inside an array element can come out as `p + (i * size + offset)` or as
  `(p + i * size) + offset`; the second came from an inline taking the
  member's address, where the same statements written in place gave the
  first (`SkidMarks::Start`'s `VecCopy`).
- **An undeclared clobber.** A macro that uses a register without
  declaring it changes GCC's choices around it; `GTE_SET_LIGHT_M` uses
  `$v0` and `$v1` but declares only `$v1`, as the original's must have
  (`Frustum::CullBegin`).
- **Operands of `short` type** are loaded with `lhu` for an `asm`; cast to
  `int` where the original has `lh` (`CollEdgeDistances`).
- **`mfc2` and `cfc2` have a load's delay.** The original has a `nop`
  between `mfc2 $v0, $24` and the `blez` reading `$v0`, and none where
  the next instruction doesn't read it: the assembler's load-delay rule.
  `tools/maspsx_plus.py` adds both to maspsx's loads.
- **`swc2`'s first operand is a GTE register.** GCC names CPU registers by
  number, so after `mfc2 $12, $24` (into `$t4`) a `swc2 $12, 8($4)`
  (GTE register 12) looked to maspsx like a read of `$12`, and it put a
  `nop` between them that the original doesn't have (chunk_52b's
  `Model::DrawG4`). `tools/maspsx_plus.py` now looks only at `swc2`'s base
  register.
- **The mesh drawers** (chunk_52's `MeshQuad::Draw`, chunk_52b's six: flat,
  Gouraud, semi-transparent triangles and quads) are C around single GTE
  instructions: `GTE_LWC2` for the points, `gte_rtpt` or `GTE_RTPT_B`
  (without the two `nop`s, where the loop's own pointer steps fill the
  delay: `t = c++;` between the loads and the `rtpt`), `GTE_CFC2` of the
  flags tested against a mask kept in a local (`int mask = 0x7FC7E000;`,
  loaded once at the top), `gte_nclip_b`, `GTE_SWC2` through a copy of the
  packet pointer (`s = p;`), `gte_avsz3_b`/`gte_avsz4_b` and `GTE_MFC2` of OTZ.
  The depth's bias is computed step by step into its own variable before
  the `mfc2` (`b = flags << 19; b &= 0xC0000000; b >>= 25;`, then `z = b +
  otz`): one expression, or the steps in `z`, gave other registers. The
  next face's point pointers are computed after the `rtpt`, so the loop is
  software-pipelined as the original.
- **A constant `asm` operand is a reload register.** An `"r"` operand
  that is a constant gets no pseudo: reload loads it into a spill
  register, which can be a saved register nothing else uses (an `addu
  $s4, $zero, $zero` before the moves) and which is marked used, so it's
  pushed. Three operands of 0 (`GTE_SET_TRANS(0, 0, 0)`, or a local 0)
  take three spill registers, two of them pushed and never used; one
  operand used three times (`GTE_SET_TRANS_0()`) takes one. That gave
  chunk_07's `Particles::DrawLines` and `Particles::DrawStreaks` their length. The
  spill registers also explain an argument copied away at the start for
  no reason (chunk_04's `CollFace::Height` copies `$a1`: it's the reload
  register for `GTE_SET_IR`'s 0). `-dg` (`gccdump.greg`) lists them
  ("Spilling reg 20").
- **Six differences, then six shifts.** The original's vertices relative
  to the camera subtract all six coordinates, then shift all six: six
  locals assigned the differences, then `x >>= 5` each
  (`Particles::DrawLines`). `(e->x - cx) >> 5` per local gives sub/shift pairs.
- **A loop entered at its test, with a block before it.** chunk_04's
  `CollFace::PushOut` lays out its "first try" block before the loop body and
  jumps into the loop's test from the top: `goto test; first: ...; goto
  done; do { ... test: ... } while (m < 0); if (tries == i) goto first;`
  gave that shape (the plain `for (;;)` with the block inside it put the
  block after the loop).

`ADD_PRIM` (chunk_02) links a GPU packet into the ordering table with
`lwl`, `sll`, `swl`, `swl` on the 24-bit links. PsyQ's `addPrim`
(`P_TAG` bitfields) compiles to masks and merges with every compiler
here, so the original's was hand-written: one `asm` statement with GCC's
registers (`UiListDraw`). The `P_TAG` forms tried again (24-bit
bitfields, packed bitfields, a 3-byte struct copied) give `lw`/`and`/`or`
or byte loads and stores, never the `lwl`/`swl` pair, so the `asm`
statement stays.

**GPU packets: a draw mode just past a primitive.** Many HUD functions
(chunk_57, chunk_70 and others) add a primitive, then a draw mode packet
right after it. The original's draw mode block, for a primitive of N
words, is

```
addu   $v0, $t2, $zero        # the packet pointer, read again for the link
sw     $t4, 4*N($v0)          # the draw mode's tag, through the old pointer
addiu  $v0, $v0, 4*N          # the pointer stepped in place
sw     $t0, 0x4($v0)          # the mode word
lw     $v1, gOt        # the ordering table
sw     $v0, gPacketNext        # the pointer stored before the link
...ADD_PRIM(ot, $v0)...
addiu  $v0, $v0, 8
sw     $v0, gPacketNext
```

and it comes from setting the draw mode through a helper on `p + N`,
then stepping `p`, the link reading the global:

```c
p = (u_long *)gPacketNext;
SetDM(p + N, mode);          /* p[N] = 0x01000000; p[N + 1] = mode; */
p += N;
ot = gOt + 1;
gPacketNext = (u8 *)p;
ADD_PRIM(ot, gPacketNext);
p += 2;
gPacketNext = (u8 *)p;
```

Linking `p` instead of the global drops the store before the link (GCC
sees nothing read it); `p = (u_long *)(gPacketNext + 4 * N)`, or
`gPacketNext += 8` after the store, gives the stepped pointer its own
register and computes the last store as the old pointer plus `4 * N + 8`. Checked in a test file, and in
chunk_57's `RaceGap::Draw`, whose packets come out as the original's
(the function is parked for its text measuring). When another primitive
follows the draw mode (chunk_70's `CardTask::DrawGaugeAt`), GCC still gives the
stepped pointer its own register; that part isn't solved.

chunk_68's `MenuCurveDraw` has a line after its draw mode whose tag goes
through the old pointer (`addu $a2, $v1, $zero; addiu $v1, $a2, 8; sw
$v1, gPacketNext; sw $t4, 8($a2)`, the other words through `$v1`). That
copy comes from stepping the pointer with the old one kept in a second
local:

```c
r = q;
q += 2;
gPacketNext = (u8 *)q;
r[2] = 0x03000000;   /* the line's tag */
q[1] = ...;
```

(`gPacketNext += 8` and a read back makes the copy the other way round,
the stepped pointer the copy.) The original then reads the global again
for the line's link; GCC doesn't (parked, 81 off; matched since, see "A
copy and a step from it" above).

**A constant address built again for each asm: reload.** When the
original builds the same constant (`lui`/`ori` of a scratchpad address)
in two temporaries, once per few loads, and the loads are tied to `ctc2`s
in the GTE macros' order, the loads are asms of their own with the
address as an `"r"` operand: reload loads a constant operand into a
reload register for each asm and reuses that register while it still
holds the constant, so the `lui`/`ori` turn up between the asms. In C the
loads fold the address (`lui $v0, 0x1F80; lw $v0, 0x3E0($v0)`), and one
asm with the address as its operand keeps it in one register (chunk_53's
`Model::SetMatrix`, 69 to 41 aligned; which reload register each load gets
isn't the original's yet).

**The big drawing functions, written from scratch (chunk_63's
`Anim::DrawKind1`, `Anim::DrawKind1Lit`).** What got two 640- and 850-instruction
GTE functions to the original's size and frame, in the order it mattered:

- **A constant in a reload register inside a loop means
  `-fmove-all-movables`.** `lui $t8, 0x700; sw $t8, 0($t3)` (the tag of
  each packet) and `lui $t8, 0xFFFF; and ...` in the loop body: a hoisted
  constant whose pseudo got no register, rebuilt by reload at its use.
  With the flag the face loop's other constants (0x09000000, 0xC0000000,
  the depths' table) went into saved registers as the original's, and
  `Anim::DrawKind1` went from 349 to 245 aligned; the chunk's six other
  functions still match with it. chunk_65's `World::DrawObjects` compares
  with -1 through `addiu $t2, $zero, -0x1` (`$t2` a reload register):
  the same flag gave it (46 to 42 aligned), where a local `int none =
  -1;` was the workaround that did the same.
- **Spilled locals' slots tell the declaration order.** A long function
  spills many locals (here ten, at 0x28 to 0x4C, each read through
  `$t5`/`$t8`/`$t9`); declared in the order of their slots (the points,
  the two Z scale factors, the channels, the count, ...) they took the
  original's slots and the frame came out right ("Declaration order sets
  stack slots" above).
- **The scratchpad base as a variable nothing keeps.** Reads like `lui
  $v0, 0x1F80; lw $v0, 0x3F0($v0)` in a loop, the base built again at each
  use, come from `u8 *spad = (u8 *)0x1F800000;` at the top and `*(int
  *)(spad + 0x3F0)`: a long-lived pseudo with few references gets no
  register and is rebuilt per use (the same as chunk_53's code tables
  above). As `*(int *)0x1F8003F0` in the loop, the whole address is a
  loop constant and `-fmove-all-movables` hoists it into a saved register
  (`Anim::DrawKind1Lit` grew 100 instructions and spilled its arguments). If
  the pointer has many references it gets a register after all
  (`Anim::DrawKind1Lit`'s, with 17, takes `$s7`; still open).
- **A copy right before the first use: the value in a variable of its
  own, assigned to the long-lived one there.** `addu $t2, $a0, $zero`
  just before `sra $v0, $t2, 8`, `$a0` holding `0x1000 << sh` since the
  top: `sc = 0x1000 << sh;` early and `scale = sc;` at the first use.
  `scale` lives past later branches, so CSE makes it the first register
  of the two and keeps the copy (and `$a0` dies there, free for the next
  value); written as one assignment there's no copy
  (`Anim::DrawKind1`/`Anim::DrawKind1Lit`).
- **`goto` the inner loop's test, not `continue`, when the original fills
  a branch's delay slot with the inner loop's count = 0.** `bnez $v0,
  .L...; addu $t6, $zero, $zero` at the top of the outer loop: `nf = 0`
  is live into the branch whose early exits jump into the face loop's
  test with `nf` still 0 (their targets are just inside it). With
  `continue` the `nf = 0` is dead on every path and goes.
- **Two tables 5 bytes apart are two pointers.** The original hoists both
  0x1F8003D0 and 0x1F8003D5 for `tab[(f >> 14) & 7] + tab5[(f >> 22) &
  7]`; `tab[((f >> 22) & 7) + 5]` folds the 5 into the load's offset and
  hoists one.
- **A `do { } while (0)` macro with an `if`/`else`, in a loop, can lose
  an arm to the end of the function.** chunk_60c's `SPLIT60` (a value
  split into 15-bit halves, an `if`/`else` on its sign) compiled in place
  in its function, but in `Anim::DrawKind1`'s loop the jump pass moved one
  arm of each of the three to after the function's epilogue (a `j` there
  and back). As a statement expression (`({ ... })`) both arms stay in
  place, as the original's.
- **A constant address through an inlined function's argument.** With
  `-fmove-all-movables`, `*(int *)0x1F8003DC` in a loop is hoisted (the
  address is put in a register when the RTL is made, a movable), and
  `spad + 0x3DC` gives `spad` a register if it has many references. A
  `static inline int LoadWord(int *p) { return *p; }` called with the constant
  keeps the address a constant (the inliner substitutes the constant for
  the argument, no register, nothing to hoist): `lui $t8; lw $t8,
  0x3DC($t8)` per read and `sw` through `$at` per store, as chunk_63's
  `DepthSteps` stores had been all along (`Anim::DrawKind1Lit`, 498 to 413 with the
  next).
- **A loop invariant copied to a stack slot at the loop's entry is the
  loop pass's, not a variable.** `sw $s5, 0x50($sp)` after the loop's
  `beqz`, `$s5` holding `ng - 1` from `i = a->m_00 + ng - 1` above: the
  loop compares `i == ng - 1` and `-fmove-all-movables` hoists the
  subtraction as a copy of the value CSE already had. A `last` variable
  set at the top computed it once into its own slot instead; `{ int t =
  ng - 1; i = a->m_00 + t; }` with `i == ng - 1` in the loop gave the
  original's frame (`Anim::DrawKind1Lit`, 385 to 268).
- **Loads before stores: the values in locals first.** The original
  loads three or four shorts from the scratchpad, then stores them into
  the packet; through `p[6] = *(short *)(a + 6)` each store waits for its
  load (`lhu`, `nop`, `sh`: the stores may alias the next load). `int c0
  = ...; int c1 = ...; p[6] = c0; ...` gives the original's `lh`s
  together, then the `sh`s.
- **A word load folded into an asm's operand.** Combine substitutes a
  pseudo set by a word load into an `asm`'s `"r"` input as the `(mem)`
  itself (a halfword's extension isn't a general operand, so it stays a
  pseudo), and reload then loads it right before the asm, into a
  register of its own address when that dies there (`lw $a2, 0($a2)`,
  then a nop before the `ctc2`). Written in a local first, the load is
  folded all the same. The sign of the original keeping one as a pseudo:
  that load sits among the others, in a register that isn't its
  address's. `*(volatile int *)` keeps it out of combine (chunk_04's
  `CollEdgeDistances`, group D11b: the four loads then come out in the
  original's order), but what the original wrote to get that is open.

### Hand-written assembly

**What splat's `/* Handwritten function */` means.** spimdisasm
(`mips/symbols/MipsSymbolFunction.py`) prints it when any one instruction
of the function passes rabbitizer's `isLikelyHandwritten()` (and tags that
instruction `/* handwritten instruction */`). In the devshell's rabbitizer
1.16.2 that's true for `add`, `addi`, `sub` (and `neg`, a `sub` from
`$zero`), the coprocessor moves `mtc2`, `mfc2`, `ctc2`, `cfc2`, `mtc0`,
`mfc0`, for `rfe` and `syscall`, and for an I-type instruction with `$k0`
or `$k1`. Not for branch-likely, `$at`, `break` or `jr` through another
register. Every GTE register move and every `MULSHIFT` (its `sub`) sets it,
and both come from C here: 131 of the game's matched functions, as built,
would get the marker (`Motor::SpeedToRpm`, `Frustum::ScanTriangles`,
`CobjetModel::DrawPrim`, ...). It's no evidence by itself. Group H1 checked the 18
marked parked functions and the other 49 parked ones for what GCC 2.91 and
maspsx don't emit: `add`/`addi`/`neg`, or a `sub` outside `MULSHIFT`'s
`ori $x, $zero, 0x20; sub`; branch-likely; `$at` outside the assembler's
`sw sym` and `div` macros; `$k0`/`$k1`; a `jr` that isn't
`$ra` or a jump table's; a load's result used in its delay slot; a `mult`
or `div` within two instructions of an `mfhi`/`mflo`; a branch into another
function; `bgez $zero` for `b`; a register outside the arguments read
before it's set. Each one hit only the functions already in
`config/langimg/handwritten.txt`. Their frames are all GCC's (`$ra` in the
top slot, then `$fp`, `$s7` down to `$s0`, stored in that order except for
the registers the scheduler moves up to before their first write), so none
was added. `$t9` read without being set (chunk_65's `Rnd*`) is the
caller's `register ... asm("$25")`, not a sign: the matched functions of
that chunk read it the same way.

**Check "hand-written" GTE loops for GCC's tells first.** chunk_60c's
`WorldView::Project` was listed as a loop software-pipelined by hand and
entered in its middle. It's a `do { } while` entered by a `goto` to the
middle of its body. Its second `swc2` goes through `addiu $v0, $v1, 4`
(an `asm` taking `q + 1` as a register, where hand-written code would
use `4($v1)`), and the loop's -1 is rematerialised inside it. It matched
first try. `addi`, `add`, `sub` and `neg` in ordinary code (not
`MULSHIFT`'s `sub`), a hand-made `$sp` frame, or `$ra` used as a data
register are what mark the truly hand-written ones (chunk_74's six,
chunk_61's strips: `addi $a2, $zero, -0x10`).

**A scratch register spilled to and reloaded from the frame is reload's
spill register.** chunk_07's `SkidMarks::DrawSeen` was listed as hand-written
for `$s6` loaded from and stored to 0 to 0x28 between uses: a leaf with
more live values than registers, whose pseudos without a register get
those slots (in declaration order) and go through the spill register at
each use. Its parked C gives the frame and the first 95 instructions
(group D22). A frame like that, or a parameter kept in the caller's slot
(`lw $s6, 0x58($sp)`), is GCC's.

Stays assembly: it becomes a source of its own, `src/<target>/<name>.s`
(a `hasm` segment, an object in link order; docs/decomp.md, "Hand-written
assembly"), cleaned up: named labels, symbols, a header. One between two
functions of a C file that can't be its own object would be assembled in
its place by a top-level `.include` statement (chunk_65's
`ClipPolygonPlane` was, until #1968 found its C: a `div` read six GTE
moves later is mulshift.h's `DIV` and `MFLO`, not hand scheduling).

## Data

- **A short literal kept in `.rodata`.** With `-G8` a string literal of
  8 bytes or less goes to `.sdata`, where the original may have it in
  `.rodata` (chunk_65's `gCdRootPath`, the `"\\"` of an inlined
  `strcpy`). A `const char D[4] __attribute__((section(".rodata"))) =
  "\\";` gives the place, but where its initializer is visible GCC reads
  the contents, not the array, and makes a fresh literal (in `.sdata`
  again): declare it `extern` before the function that reads it and
  define it after (chunk_65's `Cd::ReadVolume`).
  Where a function after the definition reads it, define the array
  without `const` under a name of its own, labelled with the original's
  (`char D_8014C3C0_def[] asm("gVabTransBodyFailedMessage") __attribute__((section(".rodata")))
  = "...";`): the functions read the `extern` declaration, whose contents
  GCC doesn't know (sces chunk_01b's `gVabTransBodyFailedMessage`, chunk_73's
  `gCardRootFormat`; with `const` the boot executable's `.rodata` grew by a
  second copy of the text).
- **A local array's initializer is `.rodata`.** `int t[3] = {2, 1, 0};`
  is copied from an anonymous word triple in `.rodata` (three loads, three
  stores), which is what an unnamed `D_800B7B14` before a function is
  (chunk_71's `GameStateCurrentName`).
- **A string later in `.rodata` than its code.** GCC 2.91 writes a
  literal out when it expands it, so the strings follow the source order.
  The boot executable's movie loop (`MoviePlay`) has `"Retry \n"`
  after the DPS check's strings though the retry code comes first (a
  loop's rotation would explain it, but a real loop weighs the references
  double and the registers come out wrong). A block-scope static array is
  written out where it's declared, so: the code reads the string through
  `extern const char retryMsg[];` (declared before the function), and a
  block after the check declares `static const char m[]
  asm("retryMsg") = "Retry \n";`. The loads are the same `%hi`/`%lo`
  pair as a literal's. A workaround: comment it.
- **A `char[]` initialized from a string in `.data`.** langimg's literals
  are in the disassembled `.data`, so until the chunk owns that `.data`
  (see "A chunk's literals as its own `.data`") a local `char name[0x20] =
  "CanimVertex";` can't be written as such. GCC copies the literal's
  bytes (`lwl`/`lwr` pairs, then `lb`/`sb` for the rest) and clears the
  tail with `memset`. The same comes from a copy of a byte-aligned struct
  of the string's length, `*(Str28<12> *)e.m_name = *(Str28<12>
  *)gCanimVertexClassName;` (`template <int N> struct Str28 { char m_c[N]; };`), and
  an explicit `memset` of the tail. GCC's own clears are library calls with
  no value: an explicit `memset` declared returning `void *` sets `$v0`,
  which moved a neighbour's register; one declared `void` (an asm alias of
  `memset`) doesn't. chunk_28's `RaceSlots::Load`.
  Since #1731 `RaceSlots::Load` is written as the original was: an array
  `SdfClass cls[11] = {{"CanimVertex", ...}, ...}` initialised in place
  (each element cleared, its name copied, the tail cleared by GCC's own
  `memset`s), its literals in `.data` after the level file's data, defined
  just before it.
- **A C++ struct's aggregate initializer clears it first.** `Pair p = {a,
  b};` in C++ is a `memset` of the whole struct, then the stores, even
  with every field given: C++ puts the class's own name in its field list,
  so `store_constructor` counts fewer initializers than fields. An array of
  such structs clears each element (chunk_28's `RaceSlots::Load`: eleven
  0x24-byte `memset`s).
- **An array's initializer starts with a clobber; a struct's doesn't.**
  With every element given, an array isn't cleared, and `store_constructor`
  emits `(clobber (mem:BLK array))` instead: no code, but a memory write
  to the scheduler, so stores before it stay before it and nothing moves
  above it that depends on memory. A struct given whole is a `memset`
  plus stores where an array of one is a clobber, a `memset` and the same
  stores, and the instructions around it are scheduled differently. When
  a callee takes a pointer and a count (`Sdf::Load`'s lists), a count of 1
  is a hint the argument is an array of one: chunk_28's `RaceSlots::Load`
  matched from 4 aligned with `Pair28 p[1] = {{x, y}};` for `Pair28 p =
  {x, y};`. chunk_27's `CModuleMenu::Start` matched from 2 aligned with the
  same clobber from its class table's initializer, `SdfClass syms[10] =
  {{"CanimVertex", ...}, ...}`, once its literals were its own data (next
  bullet).
- **A chunk's literals as its own `.data`.** langimg's game code was built
  with `-fwritable-strings`: its literals are `.data` (lui/addiu, even
  the short ones), and two identical literals in one file are two copies
  (`"%d"` twice at 0x800C92C0). A chunk given that flag emits its literals
  into its `.data` in source order, and a `.data` subsegment for it in the
  splat config places them (chunk_27, docs/decomp.md "Data"). A string
  used twice but stored once was then one object, not a literal written
  twice: `CModuleMenu::Start`'s SDF formats, each read by two `sprintf`s,
  are block-scope `static char fmt[] = "...";` (emitted where declared,
  so in order with the literals). A `const char *` local for it is
  hoisted instead, and an inline taking it changes the branches.
- **A table's shared strings are named.** `-fwritable-strings` doesn't
  merge identical literals even inside one initializer, and a table's
  literals are written out just before the table. Where the data has a
  string once but a table holds it twice (chunk_70's `gMenuHooks`,
  "STANDOPEN"), or two tables share it (`gOptionActions` has two of
  `gMenuActions`' names), the strings were named arrays: all of that table's
  are `char gMenuStandOpenName[] = "STANDOPEN";` defined before it, in order (a named
  array is emitted at its definition, so mixing in literals would put them
  after). A table with no shared string takes literals.
- **Vtables as tables.** GCC 2 writes a file's vtables at its end, after all
  its other data, as `{delta, index, function}` entries after an empty one.
  Until the classes are real, a vtable is a table of those structs in C,
  defined after the chunk's other data (chunk_60's `_vt.8OtBuffer`,
  chunk_46's bike sounds'). All of these are real virtuals now (#1561);
  `include/langimg/vtable.h`'s `VtEntry` remains only for display.h's
  `DISPLAY_VT`, CardTask::DrawGaugeAt's SelectScreen call with its method
  pinned to `$v0` (a plain `g->SelectScreen(0)` leaves 11 of its 217
  instructions different).
- **A symbol inside an array, read apart.** Where splat has labels inside one
  object (`D_800C75F6` and `D_800C75F7` in chunk_38's 8-byte `gCrashFallTrack`),
  the original read the array's elements through $gp: the array is small
  data to that file. Declaring it sized (`s8 gCrashFallTrack[8]`) before
  the header's unsized declaration, and listing it among the file's small
  externs, gives `gCrashFallTrack[2]` as the original's `$gp` load.
- **Short literals and small variables in the chunk's `.data`.** With
  `-G8`, GCC puts a literal of 8 bytes or less (`"%d KMH"`) and an
  initialized variable that small in `.sdata`, the rest in `.data`. The
  original has them in one section among the rest, so maspsx's
  `--data-as-sdata` (every game object's, the Makefile's
  `langimg_MASPSXFLAGS`) writes the file's `.data` as `.sdata`
  (docs/decomp.md, "Data"; chunk_14, chunk_19).
- **A table defined in the chunk but reached as small data.** Once a
  table is defined (chunk_56's `int gTrackSpeedLimits[18] = {...}`), GCC knows
  it's 72 bytes, not small, and with split addresses builds its address
  as `lui %hi` and `addiu %lo` apart, where the original has an unsplit
  `la` (as for a 4-byte `extern int`). The function reads it through
  `extern int D_800C8AC4_la __asm__("gTrackSpeedLimits");`, a one-int
  declaration of the same symbol (`RacePanel::SetTopSpeed`). Since
  racepanel is built at -G5956 the table itself is small data, and the
  function indexes it (`gTrackSpeedLimits[gGameState.m_track]`).
- **A table built in a temporary and copied is one initializer.** When
  an array's initializer reads memory through pointers and the array's
  address is taken, GCC builds it in a stack temporary and copies it in
  (the word loop of a struct copy). Written as a temporary and a struct
  assignment it builds the same, without the clobber above.
- **Orphan literals.** Identical string literals are merged within a
  source file, so an unreferenced copy of a string belongs to the next
  file. Until the chunks follow the original files such data is spelled
  out (`gMr3DatFileName` was, after `Startup`; it opens `chunk_01` now, the
  file after it). The same for strings nothing uses at
  all (the CD audio's "Pause Play", ...): an `extern const char`
  array after the function whose strings they follow; while that function
  is parked, inside its `NON_MATCHING` block, because its `.s` carries
  them (splat migrates unreferenced `.rodata` to the function before it).
- **A symbol inside another.** splat names an address it sees loaded, even
  inside another object: chunk_14's `D_800D4799` is `gTextWork`'s buffer
  plus 1 (a sign, then the text). Written as `&gTextWork + 1`, the
  original's scheduling came out; through the separate symbol it didn't.
- **Static object init/fini** (GCC's `_GLOBAL_.I`/`.D` functions) come at
  the end of the file that defines the object; inside a chunk they're
  written as plain functions that construct or destroy it. The boot
  executable's are still (`PictureBufStaticInit`, `PictureBufStaticFini`, the end of
  `chunk_01`): GCC 2.91.66 writes `_GLOBAL_.D` before `_GLOBAL_.I`, the
  original has them the other way round, so `chunk_01` defines the object
  as plain storage (`int gPictureBufStorage[2] asm("gPictureBuf")`).
- **A jump table 4 bytes late: `--jtbl-align=2`.** GCC puts a jump table
  in `.rdata` with `.align 3`, and the assembler aligns it from the start
  of the object's `.rodata`. When the chunk's `.rodata` starts 4 bytes off
  the original file's 8-byte grid (chunk_73's at 0x800B7B9C, the file's at
  0x800B7B20 in chunk_72), the table lands 4 bytes after the original's and
  every later `.rodata` and `.bss` address moves with it: `try_func`
  passes, `make` fails, `diff_func` shows every `%lo` 4 off.
  `tools/maspsx_plus.py --jtbl-align=2` in the chunk's maspsx flags aligns
  the tables to 4, where the original's fall (`Card::FileReadAll`). A chunk
  split at the file's start wouldn't need it.
  That's right only for a table that happens to fall 4 bytes past one of
  the object's 8-byte boundaries; `--jtbl-bias=4` aligns every table to 8
  counted from 4 bytes before the object's `.rodata` (an `.align 2` and a
  `.space` of 0 or 4 measured from a label at its start), as the original
  file's `.align 3` did. chunk_73 uses it now: `Card::Update`'s three
  tables, each 4 bytes off one way or the other with `--jtbl-align=2`.
- **A base pointer kept across field stores: read it through a cast.** An
  array element (`Card::SndEngine::s_slots[0]`, a global array of struct pointers) is a
  `MEM_IN_STRUCT_P` load to GCC 2.91, so any store to a field through a
  varying address may alias it and it's loaded again after each. Read
  through a cast (`(*(Card73 **)Card::SndEngine::s_slots)[n]`), the same load is a
  scalar at a fixed address, which such a store can't change, so the base
  stays in its register. Same address, same symbol: CSE shares the `%hi`
  and the loads with the array form (an `__asm__` alias of the symbol gets
  a `lui` of its own). chunk_73's `Card::Update`, from 4 instructions long
  to matching in two states. (#1731: `Card::SndEngine::s_slots` was a scalar pointer all
  along, 4 bytes, the word after it the next array's alignment to 8:
  declared so, every reader and chunk_27's allocation match without the
  casts or a second name.)
- **`const` arrays in C++ copied into literals.** A `const char x[] =
  "..."` defined before the function that reads it is folded: the function
  reads a `$LC` copy of the string, and the array is emitted besides, so
  `.rodata` has the string twice. Define it after its use, or write the
  literal in the call (chunk_73's `"%d %d\n"`, once read through an
  `__asm__` alias of an array, is a plain literal in `Card::Update`'s call
  since #1731: in the -G0 file it stays in `.rodata`).
- **Uninitialized globals: `.sbss`, in declaration order.** A chunk owns
  its part of `.sbss` by defining its globals without an initializer
  (`int x;`, not `int x = 0;`, which is data): GCC writes them at the end
  of the file in the order the file first declares them, a header's
  `extern` included, so the header's order is the layout's (chunk_64's
  `Pose::s_default*`: anim.h reordered). In `.bss` instead: a `-G0` file's,
  a file static over 8 bytes (`.lcomm`: chunk_65's CD volume) and the two
  globals over 0x1000 bytes (maspsx_plus.py's `SBSS_MAX`: `gParticles`,
  `gSndWorld`). A word inside one is read as its field
  (chunk_06's `gFrustum.m_far`). One of 8
  bytes or more is aligned to 8, as ASPSX did, so a word nothing reads
  before it is padding, not a variable (chunk_06's after `gFrustumRefs`).
- **Finding a `-G0` file: compile it both ways.** A `-G8` file's function
  that reads a global GCC knows is small builds its address in one `la`;
  compiled with `-G0` it builds it in two halves, scheduled apart, and the
  function changes. A `-G0` file's code is the same either way. So
  building a chunk again with `-G0` (and `--space-to-bss` for
  `--data-as-sdata`) and comparing each function with the normal object
  (relocations and branch targets ignored) shows the `-G0` runs exactly:
  chunk_52's `Display::ApplySettings` to `Display::DrawArea` and not
  `Camera::SetGteMatrix` after them; chunk_71 from `MemCopyBack` and chunk_72 up
  to `GameStateInit`. The data then confirms it (docs/data_map.md,
  ".bss").
  docs/data_map.md, ".bss".

## NON_MATCHING

A function that was understood but didn't match after a real effort was
parked: its C under `#ifdef NON_MATCHING`, with a comment saying what
still differed, and its `INCLUDE_ASM` (the disassembly) under `#else`.
None is parked now, and with the disassembly gone there's nothing to put
under `#else`: a rewrite that doesn't match yet stays on its branch.
`make NON_MATCHING=1 build` still has to build (CI runs it).

## Pitfalls

- **A match.h macro in a chunk that doesn't include it.** g++ 2.91
  takes `DELAY_SLOT_BARRIER()` (or `OPAQUE(x)`) with no declaration as
  an implicit call and only warns, so the build gets a `jal
  DELAY_SLOT_BARRIER` and a call's worth of register changes. chunk_27
  doesn't include `match.h` (group D24). When a macro's result looks
  odd, grep the chunk for the include before reading the diff.
- **A switch's jump table isn't compared by `tools/try_func.py`.** It
  compares instructions; the table is `.rodata`, and its entries are
  relocations. Swapped case labels give the same code, laid out in the
  source's order, and a table pointing each case at the other's code:
  0 aligned, and `make` fails on a few bytes of data. chunk_59's
  `ScreenList::SetLayout` had modes 1 and 2 swapped in its parked C (group
  D17). When a function with a `switch` matches by try_func but not
  linked, `cmp -l` the binaries and look at the jump table first; when
  writing one, check the table's entries (the original's `.rodata`:
  `objdump -s -j .rodata` of a matching build's ELF) against the labels.
- **The permuter's parser and C++ it can't read.** `tools/permuter_setup.py`
  keeps a macro whose body has an asm in it as a call and has compile.sh
  define it again. In a scratch copy, a pointer-to-member call can be hidden
  that way: a block holding an asm-labelled extern declaration (no code)
  and the call,
  `#define PMCALL40(a, m) { extern int perm40a __asm__("perm40a"); ((a)->*(a)->m_2C)(m); }`
  (chunk_38's `CModuleMr3::BikeDraw`, same code as without the macro). An asm
  statement in the function (chunk_55's empty asms on `len`) goes in a
  macro as is.
- **A greedy sweep's swap of two `va_arg`s.** `tools/sweep.py`'s swap
  checks only that neither statement names what the other assigns, so
  `x = va_arg(ap, int); y = va_arg(ap, int);` swapped passes and reads
  the arguments the other way round (chunk_59's `ScreenList::SetLayout` came out
  61 aligned better that way). Read each kept swap; calls with side
  effects (`va_arg`, `p++` in both) never commute.
- **A sweep's narrower type that the original doesn't mask.** An
  `int` local made `u16` can drop the aligned count only because it
  reshuffles the registers, while it adds `andi 0xFFFF`s the original
  doesn't have. #920's leads for chunk_56's `Shadow::Update` (51 to 31),
  chunk_08's `Motor::Torque` (34 to 30), chunk_32's `CModuleMr3::DrawBikes` (180
  to 172) and chunk_57's `MapMarker::Draw` (164 to 154) were all this
  (Group D9). Before keeping a type, grep the original for the masks and
  sign-extensions it would need (`andi`, `sll`/`sra` by 16), and check
  the loads (`lhu`/`lh`).
- **A macro whose header isn't included.** `MULSHIFT` without
  `mulshift.h` compiles as a call to an undeclared function, with a
  warning `tools/try_func.py` doesn't show: chunk_07's first draft of
  `Particles::Draw` was 328 off that way, 263 with the header. Grep
  `make NON_MATCHING=1 build`'s output for "implicit declaration".
- **A chunk that doesn't compile.** `tools/try_func.py` once reported
  matches for a file with errors: the compile pipeline's status was the
  assembler's, and cc1 had left out the broken functions. It runs the
  pipeline with `pipefail` now.
- **Comparing the asm with itself.** A function that's still an
  `INCLUDE_ASM` in the file compiled (or parked, compiled without
  `-D NON_MATCHING`) assembles the original's instructions, so a
  comparison always "matches". `tools/try_func.py` refused that case; it
  didn't at first, and three functions were unparked on false matches.
  (There's no `INCLUDE_ASM` left: try_func compares with the original's
  bytes now.)
- **A size change moves everything after it.** While a chunk doesn't
  link to the original size, `tools/diff_func.py` shows differences in
  every later function (their relocated addresses moved). Compare with
  `tools/try_func.py` until the chunk is back to size.
- **A struct's padding moves a stride.** A struct of 0x35 bytes holding
  a pointer pads to 0x38. Nested in chunk_38's bike, it made the bike
  0x56C bytes: its index's multiply was wrong while everything else
  matched. Compare the stride's shifts with the asm's.
- **The original's own bugs.** chunk_38's `PadHandlers::Frame` fills a local
  copy of the pad with a bit masked out, then passes the pad itself on.
  The dead stores stay in the original, so the C keeps them too.
- **Call targets aren't compared.** `tools/try_func.py` compares
  instructions, not relocations: a `jal` to `__builtin_vec_new` where the
  original calls `__builtin_new` reports 0 differences, and `make` fails
  on one byte. `cmp -l` of the two images gives the offset. The same
  goes for a ternary between two addresses written the wrong way round:
  chunk_38's `CModuleMr3::BikeDraw` was parked with `m_304 ? &Anim::DrawKind1 :
  &Anim::DrawKind1Lit` reversed, and only `tools/diff_func.py` on the
  linked build showed the two `%lo`s swapped.
- **A chunk's flags changed in the Makefile don't rebuild it.** The
  objects depend on their sources, not on the `_CFLAGS` lines: after
  changing one, touch the chunk's source (or `make clean`) before trusting
  `make`'s `OK`. Group D22 read chunk_07 as matching with split addresses
  from a stale object (its `SkidMarks::Cull` doesn't).
- **`make` stays the judge.** An object compiled by hand, or by a
  permuter script, can differ from the build's in flags; `make` with both
  `OK` lines is the only proof.

## When a flag fixes one function and breaks another

A library is built with one set of flags, so a flag is only right if
every matched function still matches with it. Two have each matched one
parked function of the sound engine and broken a matched one:

| Flag | Matches | Breaks |
|---|---|---|
| GCC's default split addresses (no `-mno-split-addresses`) | `SndEngine::VolumeAt` (the table address as `la` + `addu`) | `SndEngine::SetOutput` (a `lui` stolen into a branch delay slot) |
| `-fno-rerun-cse-after-loop` | `SoundSlot::FreeAll` (with `ClearFlags`; each field's pointer from its own `la`) | `Dir::Find` (4 bytes longer), `Voice::StopAll`, `Voice::UpdateAll`, `SndEmitterFacingVolume` |

Either the functions come from source files built with different flags,
or there is a source shape that matches both ways; until one is shown,
the library keeps the flags under which everything matched so far.
In the sound engine it was the files: cut at the ranges below into chunk_00b
(split addresses) and chunk_00c (`-fno-rerun-cse-after-loop`), both
functions matched with their parked C, nothing else changing (group D1,
libraries.md). The second flag turned out to be a stand-in: cc1's `-G1024`
gives `SoundSlot::FreeAll` its `la`s with the second CSE pass on, so chunk_00c
now builds with the library's flags (group D1b), and the first flag came
out too: chunk_00, 00b and 00c are one object with split addresses, the one
function that wanted an `la` (`SndEngine::SetOutput`) given it by declaring its two
tables small. A flag that fixes one
function may be fixing it for the wrong reason: when one does, look for
what else gives the same code. Test a
flag on the whole library (`make`), never on the one function.

To see where the conflicts lie, compile every function with and without
the flag (`tools/try_func.py NAME -D NON_MATCHING --cflags=...`, a
matched function's `.s` restored from git for the test) and look at the
addresses: in the sound engine they fall in ranges, the shape of several
files (issue-1-langimg-sound.md, "The flags, function by function").

A quicker check for the matched side, without restoring any `.s`:
compile the chunk with the flag by the Makefile's command (try_func's
`compile_cmd` with `cflags`) and compare each function's words with the
build's object for the chunk (`object_words` and `same` from
try_func.py, so relocated jumps don't count). Group 1aj re-checked
chunk_03 to chunk_08 and chunk_13 this way (#735's idea, a flag picked
on older C): each chunk's `-fmove-all-movables` still changes one to
three matched functions when dropped and helps none of the parked ones.

Group 3ai swept chunks 15 to 56 the same way, adding `-mno-split-addresses`
(each chunk's own CFLAGS replace langimg's, so most chunks build with split
addresses) to the flags tried. chunk_27's `CModuleMr3::Attach` matched with it
as it was (19 aligned: an `la` kept whole); the flag changed one matched
function of the chunk (`CModuleMenu::Destroy`, a `%lo` in a delay slot), so the
chunk was cut at `CModuleMr3::Attach` (chunk_27b, as chunk_54b; joined again
with split addresses and `gFrustum` through its small alias, now in chunk_27a). chunk_48 took
`-fmove-all-movables` (no matched function changes; `TrackSections::WalkToNext` 24 to
18 aligned). A flag that only helps parked code a little but changes
matched functions (chunk_50's `-fno-gcse`, chunk_56's
`-fno-rerun-cse-after-loop`, chunk_31's unsplit addresses) is left out.

### Helpers the original inlined: write the matched function as an inline

When a parked function does inline what a matched function does as a call
(the same loads, op and stores, three times), make the matched function's
body a `static inline` in the chunk and call it. chunk_50's
`CanimMove::Line` turns its angles with code that reads like chunk_68's
`SVecAdd`/`SVecSubTo`/`SVecAddTo`; written as those bodies inlined (and a
`SVecNe` compare returning int, which gives the original's flag in a
register) it went from 47 aligned, after several sweeps, to 35 at once,
then matched once each product was kept in a `short` local before its
store (group D2).

### Porting a sibling: written out, not through the inline

A matched sibling's inline (chunk_38's and chunk_64's `VecSub`, taking the
destination's address) can fix the order and the registers and still leave
the destination's stack address in a register of its own: the inline's
parameter is a pseudo that lives until the last store. chunk_53's
`Model::SetMatrix` took the sibling's shape (pointer locals to the two
vectors, six loads, three differences, three stores) written out in a
block, storing to `d.x` directly: 22 aligned through the inline, 2 written
out.

### A packet's tail: copy a matched function's

The packets the game appends to `gPacketNext` (a primitive, then a draw
mode packet, each linked into the ordering table) are written the same
way across chunks, so a parked function's tail can be copied from a
matched one with the same packet. chunk_22's `Scene::DrawButtons` (17 aligned)
matched with chunk_44's `HudFeed::Draw`'s mode packet: the pointer copied
from the global, its tag, step and word, the global stored, the link
through the pointer, the step in a `do { } while (0)`. Grep the packet's
constants (`0xE1000240`, `0x2A101010`) to find the siblings.

### Mirror functions: the other direction's matched twin

Menus, cursors and histories often come in pairs (next and previous,
record and play) written by the same hand. chunk_20's `WidgetList::FocusPrev`
(the cursor stepped back, 62 aligned) matched at once with the shape of
chunk_19's `WidgetList::FocusNext` (stepped on), which was matched: locals, their
types, statement order and the inline for the view all carried over. A
quick way to find candidates: compare the called functions, globals,
field offsets and constants of a parked function's C with every matched
function's and rank by overlap (Jaccard); the twin ranks high even across
chunks.

### Twins by their opcodes, not their C

The C-side ranking (calls, globals, offsets, constants) finds functions that
touch the same things, which can still be written quite differently. A
twin that ports whole also has the same instructions in the same order, so
compare opcodes: for each word take the major opcode (with the `funct`
field for SPECIAL and `rt` for REGIMM, registers and immediates ignored),
the target's from the `.s`, each matched function's from its built object
(`object_words` from try_func.py), and rank by `difflib.SequenceMatcher`
ratio. `find_longest_match` gives the longest shared run, for a shared
tail or block rather than a whole twin.

How high a real twin scores: chunk_20's `WidgetList::FocusPrev` against chunk_19's
`WidgetList::FocusNext` (the mirror that matched it) is 0.95. The siblings that
lent a part score low as wholes: chunk_22's `Scene::DrawButtons` against
chunk_44's packet tail is 0.32, chunk_53's `Model::SetMatrix` against chunk_38's
`VecSub` is 0.22. Group 3aj ranked every parked function of chunks 15 to 56
(40 instructions or more) against every matched one of both executables,
and against each other. The best whole-function score is 0.58 (chunk_38's
`MotoBase::Reset` and chunk_08's `RiderState::Reset`, 73 instructions each, already
4 aligned) and most are under 0.45. No two parked functions score above 0.5
against each other. So no mirror is left to port whole in that range. The
longest shared runs (chunk_27's `CModuleMenu::Start` and chunk_24's
`CModuleGameMenu::Start`, 66 opcodes) are table stores that already match.

Group 1ai ran both rankings for the 15 parked functions of chunks 02a to
14. The only pair above 0.5 between a parked and a matched function is
chunk_03's `Cobjet::ScreenPosition` against chunk_02d's `CobjetModel::DrawPrim` (0.68),
whose shape it already took (group 1ac). chunk_08's `Motor::Torque`
scores 0.68 against chunk_68's dot products, but only for the `MULSHIFT`
blocks they share. chunk_07's `Particles::DrawStreaks` and `Particles::DrawLines` are
twins (0.95), both parked. The far ones score under 0.5 against
everything: `Track::Seek` 0.46, `Particles::Emit` 0.36, `Particles::Draw`
0.48 (against the parked `Particles::DrawStreaks`), `CollFace::InsideLocal` 0.43,
`CobjetMotoHumain::GroundContacts` 0.28. On the C side the best is `CobjetMotoHumain::GroundContacts` against
the matched chunk_14 `CobjetMotoHumain::Landing` (0.32, 40 features shared: the same
vector helpers and fields), but what `CobjetMotoHumain::GroundContacts` still has wrong is
registers in blocks that `CobjetMotoHumain::Landing` doesn't have (the `|s|` copy,
the suspension's tail). So there is no sibling to port in that range
either.

The same group swept the flags the earlier sweeps left out, each one alone
and with GCC 2.91.66: `-fno-cse-follow-jumps`, `-fno-cse-skip-blocks`,
`-f(no-)exceptions`, `-f(no-)schedule-insns`, `-fno-peephole`,
`-fno-thread-jumps`, `-fno-force-mem`, `-fforce-addr`, `-fno-regmove`,
`-fno-caller-saves`, `-fno-strict-aliasing`, `-fno-expensive-optimizations`,
`-fno-defer-pop`, `-fno-inline-functions` and `-fno-function-cse`. Over the
55 parked functions only two moved, each by little: chunk_24's
`CModuleGameMenu::FillResultPages` went from 113 to 110 aligned with
`-fno-expensive-optimizations`, and chunk_31's `Race::SortPlaces` from 85 to 84
with `-fno-cse-follow-jumps`. GCC 2.91.66 by itself changes none of them.

### Two parked twins: diff them against each other

When both twins are parked, neither can lend its shape, but they can be
compared. Diff the two originals instruction by instruction (registers
renamed in your head): where they're the same, the C is the same, so make
the two C bodies the same there, taking from each the part its build
already gets right. Then look for what is wrong at the same spot in both
builds: one cause, and a fix must move both. chunk_07's `Particles::DrawStreaks`
(10 aligned) and `Particles::DrawLines` (14) had, after 1000+ variant sweeps and
permuter runs each, their loop counters too high in global alloc's order.
`tools/regprio.py` gave the window each counter's live length had to land
in (empty `__asm__ volatile("")`s as a probe: N more RTL insns before the
camera's reads), the two windows overlapped, and the GTE asms split into
single instructions (more insns, the same code) landed both in it. With
the rest of each body copied from the other (the read order of `cx`/`cy`
from `FEE4`, the table entry's local from `FCC8`, the lens's `do` and
`h` from `FEE4`), both matched (group 1ak). A fix that helps one twin and
not the other points at a place where their sources differ.

A partial twin counts too, across chunks. Rank every pair of parked
functions by their longest common opcode run, then, for each run, count
each side's wrong instructions inside it: a run that one build gets all
right and the other all wrong is C to copy. chunk_17's `Cockpit::Draw`
(117 aligned) shared a 37-opcode run with chunk_38's `CModuleMr3::BikeDraw` (4
aligned) where 618BC's build was right: its subtraction (`VecDiff`, both
vectors through pointers, all six reads first) fixed the run, and reading
the rest of that stretch of the original with the run as a key (the values
stored twice from one register, `&out` held in `$s0`) took it to 42 (group
1al). Most long runs aren't worth it: when both builds already get the
run right (chunk_27's `CModuleMenu::Start` and chunk_28's `RaceSlots::Load`, the
same class-table idiom), or the far side is off only by registers chosen
globally (chunk_55's `Font::DrawKerned`, chunk_50's `CanimMove::Curve`), the twin
has nothing to lend. Nor does a fix that moved the twins' globally
allocated registers when the third function's are wrong for another
reason: chunk_07's `Particles::Draw` shares the two twins' prologue, but
`GTE_SET_ROT_VA_SPLIT` took it from 104 to 112 aligned (group 1am), as
its differences are in its own loop.

### A singleton's getter as a call's object: the other arguments first

A global's load as a method call's object (`gRaceGap->Place(i, f,
gDisplay->m_screens.Get(m_hudScreen[i]), c)`) is scheduled after the other
arguments, calls included; the inline getter that replaces it
(`Singleton<RaceGap>::Get()->Place(...)`, #1887) is expanded first, so its pseudo lives
across the argument's call and takes a saved register: CModuleMr3::Draw grew
two instructions with `$s2` to `$s5` renumbered, and CModuleMr3::Frame's
`Singleton<TrickMsg>::Get()` test took `$v0` for `$a0`. The argument in a temporary of
its own, then the call (`Screen *w = gDisplay->m_screens.Get(...);
Singleton<RaceGap>::Get()->Place(i, f, w, c);`, and Frame's `RaceEntry *e`), gives the
original's code. A getter whose call has no call among its arguments
(`Singleton<SkidMarks>::Get()->Draw()`, `Singleton<RacePanel>::Get()->UpdateRow(-1, this)`) needs
nothing.

### Asm loads from a constant address: grouping them picks the registers

With each `lw` from the scratchpad an asm of its own taking the address as
an `"r"` operand, reload loads the constant afresh for each asm and
alternates between two registers (`$t2`, `$t1`, `$t2`, ...). Two loads in
one asm share one register, so the grouping sets the pattern: chunk_53's
`Model::SetMatrix` has `$t2, $t1, $t2, $t2, $t1` for the rotation's five words,
the words at 8 and 12 in one asm.

### Sony's GNU toolchain: a volatile field, an array's base, a module's .bss

From libpad (PADMAIN, PADIF, PADPORTD, `lib/psyq/src/libpad/`), with
cygnus-2.7.2's cc1:
- A `volatile` pointer field keeps its store out of a loop's pointer
  family: PADPORTD's `PadInitDirect` sets the answer buffer's pointer
  through `p + 0x3C` (`$s0`) where the original goes through the next
  field's pointer (`-4($a0)`). PADCMD needs that field `volatile` (it
  loads it again after each store), the other modules don't
  (`LIBPAD_RX`).
- An array's element through a pointer of its own (`res =
  &_padFixResult[chan]`) loads the index's shift before the array's
  address; the same element written `_padFixResult[chan]` each time gets
  the address first (loop-invariant motion builds the pointer itself).
- Stores to distinct globals can come out of their order: the scheduler
  moves them. The original's `_padInfoDir = padPorts` is after six other
  stores in its code and first in its C (its address then loaded right
  after the call before them).
- A module's `.bss` padding as a `.space` in `.bss` lands before cc1's
  statics, which come out at the end of the file (in `.bss`'s subsection 1):
  `lib/psyq/pad16.s` aligns that subsection at the end instead.
- `section` attributes aren't supported for this target, and
  `-fno-common` puts a global without an initializer in `.data`: a
  function still in asm reaches a static by a label set in a top-level asm
  (`D_800DE440 = padBlockPtr`, the game's PADCMD before all of it was C).
- Cross-jumping picks the return that stays: jump2 replaces the earlier of
  two identical `return 0;` tails with a jump to the later. PADCMD 4.3's
  blocks' receive function keeps the one right after its loop (`if
  (p->count2 != 0) { ret0: return 0; }`), the next block's return a `goto
  ret0`. That return's jump is also a barrier before the code after it: dbr
  finds a label's live registers from the basic block after the last
  barrier, and without it the loop's counter looks live where the loop's
  break goes, so its decrement isn't moved into the break's delay slot.

## Open problems

- **Loops from 0 over a global array** (the sound engine), each field's
  pointer from its own `la`: **solved** by cc1's `-G` (above, "Arrays small
  to cc1 only"): with the slot array small to cc1 an `la` costs what an
  `addiu` does and CSE leaves them. `SndEngine::FreeAll` matches, and
  `SoundSlot::Collect` and `Voice::Collect` match too (a pointer biv stepped
  first, Loops; `-fmove-all-movables`), and so does `Voice::Reset`. chunk_45's
  `Sfx::FindBank` and `Sfx::LoadRace` may be worth a `-G` try.
- **Stack addresses kept in registers**: largely solved, see "Stack
  addresses kept or recomputed: inline functions" under Register
  allocation. chunk_03's `Cobjet::ScreenPosition` matches (group D25c).
  Still parked: chunk_41's `MotoAi::UpdateMatrix`.
- **A loaded value used through a copy** (chunk_67's `VecSetLength` and
  chunk_68's `VecSetLength64`, the same code, 4 off aligned; chunk_73's
  `Card::DirRead`; chunk_72's `Archive::FindEntry`, now matching; chunk_68's
  `MenuCurveDraw`, a pointer stepped from its copy, below): the original loads a value
  into one register and copies it into another right away (`lw $a0`, then
  `addu $a1, $a0, $zero`), the rest using the copy (or the compare using
  the load and the loop's variable the copy, in `Archive::FindEntry`'s
  delay slot). Here the load goes into the variable itself. Not given by
  a second variable, an inline taking the value, a statement expression,
  reading the memory again in each arm (to make GCSE's PRE copy), an
  assignment as the loop's condition, `unsigned` or the CSE and GCSE
  flags. The pointer copy below may be the same problem.
  Group 2z: reading each component through a `volatile` cast (`q =
  ((volatile Vec67 *)v)->y; v->x = r; t = q;`) keeps the second
  component's copy (combine won't merge a volatile load into its copy)
  but not the first's, 10 to 11 aligned; a register variable in `$a1`
  (the copy's register) collides with the call's second argument. The
  copy for an asm's input in `VecLength` was solved by a register
  variable (above).

  Group 2ad: which variable takes each load and its result decides it.
  In `VecSetLength` each component read into a variable, copied into the
  working one and its abs back into the read variable (`a = v->x; t = a;
  a = ABS67(t);`, the original's `lw $a0`, `addu $a1, $a0`, the abs into
  `$a0`), the next component the same in another variable (`b = v->y; v->x
  = r; t = b; b = ABS67(t);`), keeps both copies and their registers (10
  to 4 aligned). Reading a later component into an earlier one's variable
  keeps the later copy and loses the earlier; found by a sweep over the
  choices (`tools/sweep.py edits` with a generated spec), not by hand.

  **Solved case** (chunk_60's `WorldView::Draw`, a maximum taken against a
  copy, `addu $a0, $a2, $zero` after a division): `k = s; if (u < k) u =
  k; o->m_5C = u; k = 0;`. The dead `k = 0;` (removed by flow, after CSE)
  makes the copy live past the end of the CSE block and longer than `s`
  (rule 2 below), and the division between is enough for rules 1 and 3.
  The maximum must be taken in the quotient's variable, a new one (`u`).

  **Solved shape: the copy in a loop's delay slot** (chunk_72's
  `Archive::FindEntry`, `lw $v0`, `bne $t0, $v0` back to the top with `addu
  $a0, $v0` in its slot, the loop's next compare on `$a0`): read into a
  variable of its own, copy, then test the read value, `y = p->m_hash; x
  = y; if (hash == y) break;`. `y` is used after the copy, so it doesn't
  die there (combine leaves it) and is the later-used register (CSE keeps
  it for the test). 34 to 20 off aligned with the rest of that loop.

  What the dumps show (group 5, `-ds -dG -dt -dc` on `VecSetLength`):
  three passes each remove a source-level copy `A = mem; B = A;`, and the
  original's copy has survived all three.
  1. CSE's first pass rewrites a copy whose source was set by the insn
     just before it into a load of the copy's register itself (`t = mem;
     q = t;`), so a copy straight after the load never survives; something
     must come between (the limit's `1 << (30 - s)` is enough).
  2. CSE (both passes) then makes one of the two the class's head, and
     every later use goes through the head. The copy's destination `B`
     wins only if it lives past the end of the CSE block (`;; Processing
     block from N to M` in the dump) and longer than `A`; being born
     before the block isn't enough. Otherwise the uses go back to `A` and
     the copy is dead.
  3. Combine merges `A = mem` into `B = A` whenever `A` dies there, even
     with other insns between, unless a store (or a call) comes between
     them. So the original's copies with nothing but arithmetic between
     the load and the copy are not explained yet.
  In `VecSetLength` the second and third components' copies follow
  the previous component's store, and the C that gives exactly their
  shape (`lw $v1, 4($s1)`, `sw $v0, 0($s1)`, `addu $a1, $v1`, all later
  uses from `$a1`) loads the next component before storing the previous
  one: `q = v->y; v->x = r; t = q;`, with a separate load variable for
  each component (a reused `q` lives until the last copy and wins rule 2)
  and `t` living past the last component (a dead `t = 0;` at the end:
  dead stores survive until flow, after CSE). The first component's copy
  has no store before it, and nothing natural found gets it past
  combine; an empty `asm volatile("")` between the load and the copy does
  (and moves the limit's computation ahead of the load), the opaque
  `asm("" : "+r"(x))` of parameter copies doesn't (the two share one
  register).
  chunk_68's `MenuCurveDraw` has rule 2 alone: `r = p; p += 2;` in a
  loop body, the original steps `p` from the copy (`addu $a2, $v1;
  addiu $v1, $a2, 8`), GCC from `p` itself. `r` declared at function
  scope with a later use, or with a dead `r = 0;` after the loop, makes
  it the head and gives the original's `addiu`, but `r` is then global
  and takes other registers; a block-local `r` can't outlive the block.
  Group 2u: a dead `r = 0;` after each loop, `r` declared just outside
  it, keeps `r` local (flow deletes the store) and the head, but `p`
  then dies twice and is global alloc's ("A block local that dies twice
  is global alloc's", above); with the line's pointer a variable of its
  own, local alloc ties `r` to `p` and the copy goes.
  Group D5, what that leaves: in the original `p` dies at the copy and
  the stepped pointer takes its register, so local alloc saw a copy whose
  source dies there and still didn't tie it. `combine_regs` only refuses
  that when the destination isn't local alloc's (it lives in more than one
  block or dies more than once) or already has a quantity, so `r` was most
  likely global; but a global `r` takes the dying `p`'s register by copy
  preference (`r` and `p` merge, 466 instructions) unless the stepped
  pointer already holds it, and then local alloc has to give `p` and the
  stepped pointer the same register, which it did only with `p` one
  variable (its 26 references put it first). With the stepped pointer a
  variable of its own, `r` reused for the tick's line (two lives, so
  global) 52 aligned, one `r` over both loops 40, an `r` per loop with a
  dead store after it 14: the copy goes in each. A sweep of 336 forms of the draw mode's block (the
  pointer stepped from `p`, the copy or the global, the copy read from
  `p` or `gPacketNext`, `ADD_PRIM68` given either, the tag through `r`,
  `*t` or the line, the global's store before or after it, the `ot`
  block or not) has none under 2. The step as a post-increment of an
  8-byte pointer (`r = (u32 *)d++;`, the matched `Pose::Blend`'s and
  `Anim::SetPoseListed`'s `move`/`addiu` from the copy) is the same code,
  as there the stepped pointer is a loop's global.
  Group D5b: a function-scope `d` (global, and CSE's head) with the line
  pointer separate (`d = p; l = d + 2;`) is the original's RTL exactly, but
  global alloc gives `d` the dying `p`'s register and the copy goes (40
  aligned); `d = p;` before `gPacketNext = (u8 *)p;` keeps the copy and
  the step from it, `d` in `$t0` (36). A local `d` that CSE keeps as the
  head always ties to `p` (local alloc); the one fit left is a local `d`
  that already has a quantity at the copy. Details in
  docs/matching/issue-69-langimg-chunk68.md.
- **A pointer copied right after its load** (chunk_16's `CobjetMotoHumain::Drift`
  and `CobjetMotoHumain::Turn`; chunk_15's `CobjetMotoHumain::PoseParts` matched with no local for
  the motor at all, see "Pointers and locals"; group D8 then got
  `CobjetMotoHumain::Drift`'s copies and roles right that way in every arm, 3
  aligned, the rest of this entry is from before): the original loads the motor (`lw $a0,
  0x5A0($s0)`), copies it (`addu $a2, $a0`) and reads one field through
  the copy past an `if`, the rest through the first register. Reading
  `b->m_motor` again there makes GCSE's PRE insert exactly that copy
  (`PRE: ... copying expression ... to reg N`), but its copy propagation
  pass then folds it back (`COPY-PROP: Replacing reg N`). Inline
  functions taking the pointer, a second local, a function-scope local
  set in every arm and the CSE path flags don't keep it. What the dumps
  show (group 2i): with `-fno-gcse` there is no copy at all (the reads
  reload `b->m_motor`), so it is PRE's. The pass that folds it is the
  last copy propagation, which `gcse_main` runs after its PRE pass
  (`CPROP ... pass 2` in `-dG`); it replaces the copy's register in a
  use only when the copy reaches the start of the use's block on every
  path and the source register (`m`) isn't set in that block before the
  use. A dead `m = 0;` just before `hi = b->m_motor->m_13C;` blocks it,
  and the copy then survives GCSE; but CSE's second pass makes the copy
  the canonical register when it lives longer than `m` (cse.c's
  `make_regs_eqv` rule) and moves every later use onto it. With `m`
  function-scope (set in every arm, so it lives longer) and the dead
  store, arm 2 has the original's shape, `addu` of the motor in the
  `m_16C` test's delay slot and the 0x13C read through the copy (other
  registers, 49 off). So the original's source sets the motor's register
  (or the copy's) between the copy and the use in some way flow later
  deletes as dead; no natural form of that has been found, and arm 1
  reads 0x120 through `m` after the copied 0x13C read in the same block,
  which rules out a dead store there. Group D5: with no local at all in
  arm 1 (every read written `b->m_motor->...`) the copy survives
  copy propagation and sits in the `m_16C` test's delay slot as in the
  original (26 to 22 aligned). A sweep over which of the arm's six reads
  go through `b->m_motor` (63 subsets) shows that what keeps it is the
  `d` term's 0x13C and the 0x120 both read that way; the rest can use a
  local or not. The roles come out swapped, though: here 0x13C goes
  through the first load and 0x120 through the copy, where the original
  reads 0x13C (both times) through the copy.
- **A constant argument after an address** (chunk_45: `Sfx::LoadMenu`,
  `Sfx::LoadRace`): the original sets a call's third argument (a table's
  address) before its second (the table's count); GCC sets them in
  order. Not the parameters' types, a variadic declaration, or the
  tables' types and sizes.
- **All constants hoisted** (`UiListDraw`): the original keeps 8
  constants in saved registers through its loop; as loop-local variables
  five are hoisted, but not the switch's `1` or the two sprite codes a
  ternary chooses between.
