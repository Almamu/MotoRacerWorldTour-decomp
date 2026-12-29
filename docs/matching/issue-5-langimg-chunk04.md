# The game's chunk_04: sequences, ranges, grids (#5)

More of the code GCC 2.91.66 built between the classes: the sequence set
(started, stepped, searched by name), ranges with a needle and a sprite,
and grids of 32-unit cells with a coarse index and GTE plane tests.
One file, `src/langimg/chunk_04.cpp`, 0x8001983C-0x8001B778.

34 functions: 26 match, 7 are parked, 1 is still asm.
over the large functions).

## The settings

As chunk_03: GCC 2.91.66, `-G8`, split addresses, no small externs, and
divisions without checks (`--div-no-checks`): `CollEdgeRatio`'s division
is a bare `div`/`mflo`, and no function of the chunk has ASPSX's checks.

The sequence types moved to `include/langimg/seq.h` (`Seq` is a `CName`,
found through `CName::Get`; `SeqSet` holds them along `Seq::m_next`).

## Second pass

- `Seq::Step`: chunk_04 built with `-fmove-all-movables`, the constants written as literals again, and the seen table indexed by bytes (`(char *)seen + (t << 2)`).
- `CollPos::Move` (new, parked): a position walked through the grids,
  ten steps at most: the cell tested, else the nearest side crossed into
  its neighbour (never back to the last two), or the position put on a
  side with no neighbour; when that fails, the set's grid holding it. The
  blocks are in the original's order (a `while` whose condition makes the
  two calls, the no-neighbour side as the `else`); left are registers: the
  chunk's `-fmove-all-movables` hoists `-1` into a saved register, which
  pushes the walk itself onto the stack (207 off).

## The functions

| Function | State | Notes |
|---|---|---|
| `Seq::Step` | matches | a sequence's frame; registers only (6 off) |
| `Seq::FlagObjects`, `Seq::ResetLinks`, `Seq::TurnLinks` | match | flags, links and direction of a sequence's entries |
| `SeqSet::Find`, `SeqSet::Start`, `SeqSet::StartNamed`, `SeqSet::Reset` | match | find by name, start, reset |
| `SeqSet::Step` | matches | the set's frame; the state read into a local |
| `Dashboard::Init`, `Dashboard::SetScale`, `Dashboard::SetPosition`, `Dashboard::SetRevs` | match | a range set up from its definition, moved |
| `Dashboard::Draw` | matches | the range's draw (`sprintf`); the font read through a pointer (the permuter's finding) |
| `Dashboard::DrawNeedle` | match | the needle: a quad turned by the value |
| `Dashboard::DrawSprite` | matches | the range's sprite: the links as `ADD_PRIM_E` (group 1n) |
| `CollPos::CollPos`, `CollPos::~CollPos` | match | a pair's constructor and destructor |
| `CollFace::Contains`, `CollSurface::FindFace` | match | a position in a grid, in a set of grids |
| `CollFace::FindIn` | matched | the first of n grids |
| `CollFace::FindNearFace` | match | the grids' search (a grid, its neighbours, theirs) |
| `CollFace::InsideLocal` | matches | whether a cell is inside a grid's four sides (GTE) (group D40) |
| `CollEdgeDistances` | matched | a plane test through the GTE (group D24: register pins) |
| `CollEdgeRatio`, `CollLerp`, `CollEdgeClamp` | match | a ratio, an interpolation, a plane crossing |
| `CollFace::ToLocal`, `CollFace::FromLocal` | match | positions to cells and back |
| `CollFace::Height` | matched (group 1ad) | the floor's height under a position, by the slope of the cell's half (GTE) |
| `CollFace::PushOut` | match | a position put back on the floor along the slope's normal (GTE; group 1ab: the light matrix as five `GTE_CTC2`s) |
| `CollPos::Move` | parked | a position walked through the grids: the blocks in the original's order, registers (the walk spilled where the original spills the side vectors; 73 aligned, group 1u) |
| `Track::GroupAi`, `Track::HasGates` | match | the race entries sorted by kind |

- **Bitfields read into a local.** `if (s->m_state)` on a signed 2-bit
  field compiles to `andi 3`; the original extracts the field (`sll 30`,
  and `sll 28; sra 30` for the next one) and tests that, which
  `int st = s->m_state; if (st)` gives (`SeqSet::Step`,
  `Seq::Step`). chunk_03's `Cobjet::ApplyAnim` wrote the shifts by hand
  for the same thing.
- **Where the loop pass puts constants.** In `Seq::TurnLinks` the shifted
  direction is hoisted after `0xFFF000` and `-1` and before `-0xF01`: in
  the order the loop's statements first use them. Declared as a local in
  the innermost block, after the id test, it lands where the original has
  it; before the loop, or at the top of the body, it doesn't.
- **A `while` whose condition calls a function.** `CollFace::FindIn` tests
  the count and calls at the top of the loop, with the increments before
  the test: GCC doesn't copy an exit test that contains a call, so
  `while (n && (r = f(g, v), g++, !r))` keeps that layout; the comma puts
  `g++` after the call, where the original has it.
- **Skipped, not returned.** `if (r >= 0) r += c[0]; return r;` rather
  than `if (r < 0) return r;`: the delay slot filler takes the shared
  return's copy into the branch (`CollSurface::FindFace`).
- **4-byte struct copies.** A struct of shorts and bytes is copied with
  `lwl`/`lwr`; the original's `lw`/`sw` copy needs an `int` member to
  align it (`RangeDef::m_00`, `Dashboard::Init`).
- **An unused first parameter.** `CollEdgeRatio` and `CollLerp` take
  their values from `$a1` on: a method's `this`, written `void *self`.
- **A parameter used as two things.** `CollEdgeClamp` passes its second
  argument on as a pointer and uses its value as an angle; written so,
  with a comment.
- **GTE.** `include/gte.h` has more multi-operand moves:
  `GTE_SET_V0`, `GTE_SET_BK` (the `mvmva` addend), `GTE_SET_LIGHT`,
  `GTE_GET_MAC13` and `GTE_MVMVA_LV0TR`. An `asm` operand of a `short`
  is loaded with `lhu`; cast it to `int` for `lh`.

## Group 1: the GTE functions (`CollFace::InsideLocal`, `CollFace::Height`, `CollFace::PushOut`)

All three written and parked. `Grid` now has its floor: two slopes of
four shorts at 0x14 and 0x30 (x, y, z and a height, in the light
matrix's rows), and at 0x2C the line between the cell's two halves (an
angle in the low 12 bits, a distance in the high 16, bit 15 set when
there's one slope). The GTE does the arithmetic: the slopes go in the
light matrix and the background colour, the position in IR, and `mvmva
1, 1, 3, 1, 0` (`GTE_MVMVA_LIRBK`) gives the side of the line in MAC1 and
the slope's height there in MAC2/MAC3.

- `CollFace::InsideLocal`: the four sides' planes in the background colour and
  the light matrix (sines from `gSinCosTable`), the cell in V0; the fourth
  plane only when its bit 15 is clear. The fourth plane's three moves are
  one `asm` (as three, GCC can't fill the branch's delay slot). One
  variable for both planes' words gave the original's `$t2`. Left: the
  table loads, interleaved with the address arithmetic in the original,
  and other registers throughout.
- `CollFace::Height`: as eight `ctc2`s, the original loads all the slope's
  halves first; here the last one loads between the two groups.
  `GTE_SET_LIGHT_BK` (all eight in one statement) or `(int)` casts (to
  load them early with `lh`) run out of registers and save `$s0`. The
  normal's stores are read into locals first (the original's order: y,
  x, z).
- `CollFace::PushOut`: the same set-up and a loop of at most two tries
  (one per half). Its shape came from entering the loop at its test
  (`goto test; do { ... test: ... } while (m < 0);`) with the first
  try's height computed in a block before the loop body (reached by a
  `goto`, as the original lays it out), the eight moves as one statement
  with `(int)` casts, and the normal computed into the position's own
  locals. Left: `$a2` holds a slope value, so `out` is copied to `$t8`,
  one instruction more, and every register after that differs. In the
  original, `$a1` and `$a2` are the reload registers for the asm's
  constant 0 (the second IR), which is why it copies `v` to `$t8`.

The permuter wasn't available in this pass (see the PR).

## Wave 4, group 1: `CollFace::FindIn`

The test of `n` after the loop is now kept on the call's exit, as the
original has it, with the test through a flag: `r = !n; if (r) i = -1;`
(the permuter's find). Tested directly, GCC drops it on that path: with
`-fno-rerun-cse-after-loop` it stays, so it is the CSE pass after the loop
pass that knows `n` is nonzero there. Still 7 off, all in the prologue: the
original sets `i` (`$s2`) before copying the arguments.

Group 1b: the prologue matches with the three arguments copied into locals
declared after `i` (`int i = 0; Grid *p = g; Vector3 *w = v; int k = n;`,
any order with `i` first and `p` before `k`): 7 to 1 off. The one left is
the loop's own test of `k`, which jumps to the test after the loop where the
original's, threaded, jumps past it to `i = -1`. The flag keeps the second
test but stops the threading; `if (!k)` threads it but loses the test on
the call's exit (1 off, a run out of place). A `while (k) { if (f(p++, w))
break; ... }` keeps both but copies the exit test to the loop's top (9
off); a condition with `p++` in the call's argument is 17 off.

## Wave 4, group 1: sweeps on `CollFace::PushOut` and `Dashboard::DrawSprite`

A greedy run of `tools/sweep.py` (dowhile, swap and split, the best kept
each round):
- `CollFace::PushOut`, 123 to 25 off: the loop count's copy `i = tries;` in a
  `do { } while (0)` (123 to 52, and the length right), the normal's
  words shifted as statements of their own (`x = a[0]; x <<= 12;`), `z`
  read after the first store, the second store in a `do { } while (0)`.
- `Dashboard::DrawSprite`, 80 to 30 off: the order-table entry as `ot =
  gOt; ot += 1;`, the step `p += 2` and the first word's store in
  `do { } while (0)`, the second packet's two words stored in the other
  order.

`CollFace::Height` went from 66 to 36 off the same way: the two zeroed light
words and the GTE read each in a `do { } while (0)`, and the normal's
first word shifted as its own statement.

## Wave 5, group 1c: `CollFace::FindIn` matches

The loop written as a `do { } while (--k)` under `if (k)`, the call and the
`break` in its body, and `if (!k) i = -1;` after it. The loop's own test of
`k` is then the `if`'s, which jumps straight to `i = -1`, and the test after
the loop stays on the call's exit, because `k` is decremented at the
bottom, past the call's exit, rather than tested at the top. Found by a few
loop shapes compiled side by side. The `while (k && ...)` form with
`-fno-rerun-cse-after-loop` also matches, but that flag breaks
`Seq::Step`, `Dashboard::SetRevs` and `CollLerp`.

## Wave 9, group 1m: `CollFace::PushOut` (23 aligned to 11)

- **The zeroed lights' order.** `bk1 = 0;` first in the `w & 0x8000`
  arm gives `l0` and `bk1` the original's `$t2`/`$t3` (their priorities
  are within a few insns of live range of each other); the five zeroing
  moves then come out in another order than the original's (l0, l1, l2,
  bk0, bk1), but every register in the set-up is right (23 to 18). The
  other arm's statement order (bk1 before or after the table read, 24
  orders with the zeroes as the original's) didn't move them: 23 at best.
- **The light colour's three words as locals**, read `a[3]`, `a[2]` then
  the packed `a[0] | a[1] << 16` (18 to 16). Still the original's `$v1`,
  `$a0`, `$a1` for the packed word, `a[2]` and `a[3]` aren't reached.
- **`out->vy = (g->m_y >> 8) + (y << 5);`** (16 to 14): the two operands
  take the original's `$v0`/`$v1`, though the sum then goes to `$v1`.
- **The normal's three words shifted in place, in order** (`x = a[0]; x
  <<= 12; y = ...; z = a[2]; z <<= 12;`, then the stores, `n->vy`'s in the
  sweep's `do { } while (0)`): the loads and shifts in the original's
  order (14 to 11). Shifting into new values (`x = a[0] << 12`) or storing
  `x << 12` puts the whole function in other registers (48 or more).
- Left: the zero moves' order, the colour's registers and `out`'s last
  two sums: in the original `$v0` is still busy when `g->m_z` is loaded
  after `out->vy`'s store (so `m_z` takes `$a0` and `z << 5` `$v1`).
  Every order of the three `out` stores and the sums in temporaries are
  13 to 40.

## Wave 9, group 1m: `CollEdgeDistances` (still 28 off, 23 aligned)

The original is 37 instructions for our 35: two of them are hazard `nop`s
the assembler put in, after `lw $a2, 0($a2)` (`*a`, loaded last, straight
before `ctc2 $a2, $8`) and after `mfc2 $a0, $27` (the `xor` right after
it). So in the original nothing was scheduled between the loads and the
light matrix's `ctc2`s, nor between the `mfc2`s and the sign test; the
stores of `d` come after the result (`sw` in the return's delay slot).
With `-fno-schedule-insns` the tail is the original's (the `mfc2`s, the
`nop`, `xor`, `srl`, the two stores), which points at the scheduler, but
chunk_04's other functions need it. The four loads come out as `b->vz`,
`*a`, `a->vz`, `*b`; the original's are `a->vz`, `*b`, `b->vz`, `*a`. In
locals in all 24 orders, through single `GTE_CTC2`/`GTE_MFC2`s, with the
zero as a literal: 20 to 27 aligned.

## Group 1n: `CollEdgeDistances` under `-fno-schedule-insns` (20 aligned)

- **Which functions the flag changes** (#428's method, the chunk's object
  built both ways and compared function by function): nearly all of the
  matched ones (`Seq::Step` to `Dashboard::Init` but `Seq::FlagObjects`
  and `SeqSet::Reset`, `Dashboard::SetRevs`, `Dashboard::Draw`, `CollSurface::FindFace`,
  `CollFace::FindIn`, `CollLerp` to `CollFace::FromLocal`). Unchanged next to
  `CollEdgeDistances`: `CollEdgeRatio` only, so a cut would be chunk_04b
  with `CollEdgeDistances` and `CollEdgeRatio` and the flag, chunk_04c from
  `CollLerp` without it. Not cut while the function doesn't match.
- **The light matrix's loads** without scheduling come out in the order
  local alloc's `update_equiv_regs` leaves them: the two `lhu`/`lh` (a
  zero or sign extension, no memory equivalence) where the source has
  them, the two `lw` moved down to the asm (in operand order). The
  original's `a->vz`, `*b`, `b->vz`, `*a` is given by locals in that order
  with `*b` read through a `volatile int *` (no equivalence, so it stays
  second; `*a` is moved last, next to the `ctc2`s, which is where the
  original's hazard `nop` comes from): 37 instructions, the original's
  shape but for the first lines, 20 aligned. All 24 orders of plain
  locals under the flag were 19 to 21.
- Left: the registers at the top (the original has `*plane` in `$t0`,
  the zero in `$a1`, the sine in `$a0`, and the table's address and the
  zero set before and after the load of `*plane`), which says the zero
  is allocated before `p` and the sine before the distance. The zero
  as a literal (17 aligned), set after `p`, and `p >>= 16` in place of
  `dist` didn't give it.

## Group 1n: `Dashboard::DrawSprite` matches

The texture (`t`) and the ordering table entry (`ot`) had each other's
registers: `ot` had 15 references (each `ADD_PRIM`'s `do { } while (0)`
counts as a loop, and the asm's input appears in both of its outputs'
sets) against `t`'s 8. All three links as `ADD_PRIM_E` (the statement
expression) bring `ot` down to 9 and give the original's registers (30 to
13 off); wave 4's `do`s around `p[0] = 0x01000000;` and `p += 2;` are
then no longer needed. The last packet's words are stored `p[0]` first
(11 off), and the draw mode word is built from two locals, `tp =
t->tpage & 0x1FF;` then `m = ((abr & 3) << 9) | 0xE1000000;` and `p[1] =
tp | m;`, which matches. In one expression GCC moves the `0xE1000000` to
the outer `|`. With `m` alone in a local, `t` lives 3 insns longer
and loses its register to `ot` again (25 off).

## Group 1n: `CollFace::Height` (still 36 off, 31 aligned)

The original's registers say how its light matrix was set: `a[2]` and
`a[3]` are loaded after the join, with `lh` into `$a0` and `$a1`, before
the first `ctc2`. They are block-local values that local alloc places
first, so the arms' globals keep off `$a0`/`$a1`: `l2` `$t1`, `b`
`$t2`, `l1` `$t3`, `l0` `$t5`, `bk1` `$t6`, `bk0` `$t7`, `v` `$t8`.
Here global alloc gives `l1` and `l2` `$a0`/`$a1`. With all eight words
in `GTE_SET_LIGHT_BK`, with `(int)` casts, or with `a[2]`/`a[3]` in
locals before the two asms, the inputs no longer fit and `$s0` is saved
(94 instructions, 42 or 43 aligned). The loads are probably folded into
the asm's operands, so they never become local pseudos. Not tried: the
words read through a pointer the asm takes (a memory operand).

## Group 1n: `CollFace::InsideLocal` (still 48 off, 43 aligned)

A greedy sweep: the first sine's load before `GTE_SET_BK` is 35 aligned
(48 by position). It gives `p1` and `p2` the original's `$v1`/`$a2`, but
the table address is then set up before the loads, where the original
sets it up after the background colour's `ctc2`s. A `do { } while (0)`
around `d[2] = z;` is 40. The second plane's word in a variable of its
own (`w`, `p1` or `p2` instead of `p`, so that `p` stays in the first
block) was 35 to 48. Left: `p` in `$t2` (here `$t3`, or `$t0` with the
swap), and the sines' loads interleaved with their addresses.

## Group 1n: `Dashboard::DrawNeedle` (141 to 140 off, 69 to 52 aligned)

A greedy sweep ranked by the aligned count did this: the angle read as
its own statement (`i = r->m_3A; i &= 0xFFF;`, which gives the
original's `lh` for our `lhu`), `y1` and `y3` computed after `x2` and
`x4`, the third corner's store in a `do { } while (0)`, and the free
pointer stored before the link. The original also saves `$s3`, one
register more than here, so everything after the prologue is one
instruction off by position.

## Group 1o: `Dashboard::DrawNeedle` matches

The extra saved register is the ordering table: the original loads
`gOt` after the tag's store and keeps it in `$s1` to the end, adding
the 4 after the colour's store. Written `ot = gOt;` after `p[0] =
...;` and `ot++;` after `p[1] = ...;` (and the link through `ADD_PRIM_E`),
it takes `$s1` and the other three move up to the original's (140 to 106
off, the prologue right). With `ot = gOt + 1;` in one statement,
anywhere, the load sinks to the link and no fourth register is saved. A
greedy sweep then dropped the older `do { } while (0)` around `p[4]` and
moved `p`'s declaration up (31 off, 27 aligned); the colour word in a local
before the stores (`u_long c = r->m_def.m_1C;`, which takes the original's
`$a2` and gives `len` its `$a1`) left 15, and `p` declared before `x4`
then 12, the ordering table's two statements the rest.

## Group 1o: `CollEdgeDistances` (unchanged, 25 aligned under the flag)

Under `-fno-schedule-insns`, `p >>= 16;` in place of `dist` (after the
sine's load, or after `GTE_SET_V0`) gives `p` the original's `$t0`; the
zero is then set at the top of the function, before `*plane`'s load (the
original sets it after), and takes `$t1`. The table's address in a local
before `p` gives the original's first lines (`lui`/`addiu`, then the
load), 27 aligned with `p` in `$t1`. None better than before.

## Group 1o: `CollFace::Height` (unchanged, 31 aligned)

With `a[2]` and `a[3]` as block locals (`{ int a2 = a[2]; int a3 = a[3];
GTE_SET_LIGHT_BK(...); }`) no global takes `$s0`; the zero for `GTE_SET_IR`
does (local alloc: `n` moves from `$a2` to `$t7` to let `a2` have it, and
`l2` still has `$a1`), 94 instructions, 43 aligned. Through a `volatile
short *` 47; a greedy sweep from the block-local form found nothing.

## Group 1o: `CollFace::FindNearFace` matches (191 off, 67 aligned, to 0)

The first draft already had the original's frame and spills; three edits
did the rest:

- **One exit.** The original returns `r` from one place: `if (!g)` and the
  loops' `if (r != -1)` tests branch to `addu $v0, $s7, $zero` before the
  epilogue, and the first hit stores `r` and jumps there too. Written as
  `return r;` each, GCC returned the constant -1 for the first (it knows
  `r` there) and laid the exits out otherwise. As `goto done;` (and `r =
  g - base; goto done;`) with `done: return r;` at the end: 59 off. The
  `if (r != -1) return r;` between the loops stays a return, as the
  original's `bne` with the copy in its delay slot.
- **The neighbour as `if`/`else`** (`if (g->m_nb[i] == -0x7FFF) h = 0;
  else h = g + g->m_nb[i];`) and not a `?:`: the zero arm falls through,
  as the original (48).
- **One `h` for both loops**, at function scope: the second loop's grid
  then shares the first's `$s1`, and the other saved registers fall in
  the original's order (0).

## Group 1p: `CollPos::Move` and the chunk's flag

Built with `--cflags=-fno-move-all-movables` (appended after the chunk's
`-fmove-all-movables`, so it wins) the function comes out word for word
the same (207 off, 85 aligned; only the `j` targets into the other
functions move). The flag isn't what puts `-1` in a saved register, so a
cut without it (the #428 method) wouldn't help this function.

## Group 1r: `CollFace::PushOut` (still 11 aligned)

The light colour's three words in all six orders, with the packed word
either way round (`a[1] << 16 | (u16)a[0]`): 11 every time. In the
original's registers `a[0]` is `$v1`, `a[2]` `$a0` and `a[3]` `$a1`
(loaded in that order). Here they are `$a0`, `$v1` and `$a1`, loaded
`a[0]`, `a[3]`, `a[2]`, whatever the order of the statements.

## Group 1s: `CollFace::Height` (still 36 off, 31 to 29 aligned) and `CollFace::InsideLocal`

`CollFace::Height` with one `ctc2` per `asm` (techniques, "One `mtc2` per
`asm`"), `a[2]` and `a[3]` in block locals before the eight moves: 29
aligned, the `lh`s for `a[2]`/`a[3]` as the original's and no saved
register. The slope's word (`(u16)a[0] | (a[1] << 16)`) is still built
between the first three moves and the fourth, so the arms' `l0`-`l2`
live across fewer of the join block's locals and take `$t0`, `$t2` and
`$v0` (the original's `$t5`, `$t3`, `$t1`: there every value is built
before the first move). The word in a block local as well, before or
after `a2`/`a3` (93 built: `$s0` saved again), the background colour
as one `asm` after five single moves (91), the light matrix as one `asm`
and the colour as three (93), and `a3` declared before `a2` (29) were
no better; with the eight moves as single `asm`s and `(int)` casts but
no locals, 92 built.

`CollFace::InsideLocal` the same way: the background colour as three `ctc2`s
48 aligned, the light matrix as five 50, both 51, and the third sine
read between the second and fourth moves 48 (from 43). In the original
`p1` and `p2` are in `$v1`/`$a2` and the three `sra`s in `$v0`, `$a3`,
`$t0`, which is not local alloc's order for this block whichever way
the moves are split.

## Group 1t: `CollFace::PushOut` and `CollPos::Move` (unchanged)

- `CollFace::PushOut` (11 aligned): the original zeroes the lights in
  declaration order (`l0`, `l1`, `l2`, `bk0`, `bk1` into `$t2`, `$t1`,
  `$t0`, `$t8`, `$t3`); written in that order, `l0` and `bk1` swap
  registers (16 aligned), as one chained assignment either way 14 and
  16, after `tries = 1` 17. The light colour's three locals in the other
  five orders: 11 to 13.
- `CollPos::Move` (85 aligned): the original computes the slopes'
  address (`d`, `sp+0x30`) inside the outer loop, at the call
  (`addiu $a2, $sp, 0x30` in its delay slot) and before the inner loop
  (`$t0`); here it is hoisted out of the outer loop and spilled (0x50),
  which costs `t` its saved register (`$s6` in the original, the argument
  slot 0x80 here). The loop's test through an inline function taking
  `d` (so the call's address is recomputed): the call's address is, but
  the inner loop's base is still hoisted (83; 85 with `&c` in a pointer
  local). The outer loop as a `goto` loop (no loop notes): 134.

## Group 1u: `CollPos::Move` (85 to 73 aligned)

The sides' loop as a `do { } while (--i != -1);`: the original has no
entry test for it (ours compared `i` with `k`'s -1), and with the
`for` gone the slopes' address (`sp+0x30`) is built in the outer loop
before the inner one (`$t0`), as in the original, and the function is
the original's 217 instructions. A pointer local to `d` (`int *pd = d;`
set in the body, before or after `i`) with the `for` was 71 aligned: CSE
folds it back to the frame address. The neighbour's test the other way
round (`nb != -0x7FFF ? cur + nb : 0`) is the same; as an `if` 91.

Left: the walk `t` (14 references, live over the whole function,
priority 1273) is global alloc's last and is spilled, so `n`, `best` and
the rest are a register along. The original has `t` in `$s6`, above `n`
(1985 here) and the two side vectors' addresses (1613, 1449), which it
spills.

## Group 1v: `CollPos::Move` (73 to 7 aligned)

The original's copy at the cell test (`t->m_08 = *v` when the position
is in the cell) stores through the loop's hoisted `&t->m_08` (`$s3`, the
first word through `8($s6)` as CSE folds it), so that copy is inside the
loop. As a statement after the `while` it is outside, and it computed
the address again with `t` spilled. In the loop's condition, `while (k =
-1, CollFace::ToLocal(...), !CollFace::InsideLocal(...) || (VecCopyL04(&t->m_08, v),
0))`, the test rotated to the loop's bottom keeps the copy in the loop:
29 aligned, with `t` in `$s6`. Each found branch copies and leaves (`goto
out`) itself; cross-jumping merges their stores with the exit copy's, as
in the original. A `for (;;)` with the test and copy at the top isn't
rotated (82); the test and copy at the bottom with a `goto` to them
leaves no loop notes (111).

Then: the neighbour's test as an `if (nb == -0x7FFF) next = 0; else next
= cur + nb;` (the ternary was the branch the other way round, 27 to 24);
`n = 10;` after the `memset` (the original's `li` is in its delay slot);
and `k = -1;` set in each of the lookup's two branches, not once before
them. That gives `k` the reference that puts it (6614 before) above the
hoisted address `d` (6829), into `$s2` as the original (24 to 7).

Left (15 off, 7 aligned): the prologue. The original saves all ten
registers before copying `t` and `v` and setting `memset`'s arguments;
here the copies and arguments are scheduled among the saves. An empty
`asm` at the start can't help (the parameters are copied before it, 4
aligned with the parameters copied into locals after it). The `sweep.py`
swaps and do-whiles found nothing.

## Group 1w: `CollPos::Move` (still 15 off, 7 aligned)

- **No flag**: `-fno-schedule-insns2` gives 54 aligned and
  `-fno-schedule-insns` 71 (the body changes), so a cut wouldn't help.
  The chunk's matched functions all have their parameter copies
  scheduled among the saves, as here.
- **The first load as a scalar** (`*(Grid **)t` for either or both of
  `u.init`'s words): the same code. So a memory dependence from the
  saves to `t`'s load isn't what keeps the original's saves first.
- **Volatile `asm` barriers**: parameters renamed and copied into
  locals after an empty `asm volatile("")`: 4 aligned (13 off), the
  saves in the original's order but the copies still before them
  (global alloc gives `t0` and `t` the same `$s6`, so the copy stays
  before the barrier). The copy itself as the `asm` (`asm volatile("addu
  %0, %1, $zero" : "=r"(t) : "r"(t0))`) puts every save first, but the
  barrier stops CSE sharing `t->m_00` (loaded twice) and the registers
  move: 35 to 46 aligned whichever way `v` is copied.

## Group 1x: greedy sweeps (aligned ranking)

`tools/sweep.py greedy NAME --keep DIR` on every parked function, each
kept rewrite read against the original (all swaps here are of adjacent
stores or loads with no call between them).

- `CollFace::InsideLocal`: 43 to 35 aligned (48 by position): `d[2] = z` in a
  `do`, the table read `s = ...D_800BF3A0[p & 0xFFF]` above `GTE_SET_BK`.
- `CollEdgeDistances`: 23 to 13 aligned (28 to 20): `GTE_SET_V0` and
  `GTE_SET_LIGHT` each in a `do`.
- `CollFace::Height`: 29 to 23 aligned (36 to 30): `a = b` in a `do`.
- `CollFace::PushOut`: 16 to 15 by position (11 aligned): `l0 = 0` before
  `bk1 = 0`.

## Group 1y: hand edits on the swept source

- `CollFace::PushOut`: 11 to 6 aligned, 15 to 10 by position. The floor's
  height in a variable of its own (`int gy = g->m_y >> 8; out->vy =
  (y << 5) + gy;`) gives the sum the original's `$v0` and fixes the last
  store's registers. The zeroes in the original's order (l0, l1, l2, bk0,
  bk1) swap l0 and bk1 (`$t2`/`$t3`): bk1 zeroed last has 20 insns of life
  to l0's 23, and the two tie at 23 only as now; moving bk1's read in the
  else branch doesn't lengthen it. Chained assignments, the light words'
  six orders and an inline `GTE_SET_LIGHT_BK` don't give c3 `$v1` (c4 has
  the shortest life and takes it in local alloc). Both sweep `do`s are
  needed (77 and 18 aligned without them).
- `CollEdgeDistances` (13 aligned): the original's loads for `GTE_SET_LIGHT`
  end with `*(int *)a` into `a`'s own register and a nop, the sign of a
  reload: the two word loads are folded into the asm and loaded by reload
  in ours too, but `*(int *)b` is a pseudo (`$v1`) there. The 48 orders
  of the four as variables, with and without the `do`, loading `b`'s word
  before `GTE_SET_BK` or `GTE_SET_V0`, and the scheduling flags don't
  reproduce it (16 aligned at best). With `-fno-schedule-insns` the end
  takes the original's shape (the stores after the xor), so the stores'
  order is sched1's.
- `CollFace::Height` (23 aligned): `CollFace::PushOut`'s one-asm
  `GTE_SET_LIGHT_BK` form gives the original's order (all eight words,
  then the eight ctc2s) but runs out of registers (`$s0` saved for the
  IR's 0, the normal's pointer copied): 94 instructions, 45 aligned at
  best, with any zeroing order or the `do`s dropped.
- `CollFace::InsideLocal` (35 aligned): `GTE_SET_BK` first, as the original,
  gives its first ten instructions but 40 aligned (the plane words in
  other registers).

## Group 1z: `CollFace::PushOut` (still 10 off, 6 aligned)

- Its lights' priorities are from sched1's order (sched recomputes live
  lengths), so moving `bk1`'s read in the else branch (first, second)
  doesn't change its 20 insns once zeroed last. `l0` computed last in the
  else branch makes it 126 instructions (74 aligned); `l0` as `s` itself
  (`l0 = *(int *)...; l1 = (l0 & 0xFFFF) | ...; l0 = (u32)l0 >> 16;`) 16
  aligned; `l0 = s; l0 = (u32)l0 >> 16;` is combined back (3 refs, 11
  aligned with the original's zeroing order).
- The light colour: `c3` built in two statements (`c3 = (u16)a[0]; c3 |=
  a[1] << 16;`, either half first) or with the shift in a variable of its
  own (#686's form), before or after `c7` and `c4`, are all 6 aligned. A
  swap sweep finds nothing.

## Group 1ab: `CollFace::PushOut` matched, the GTE splits tried on the rest

- `CollFace::PushOut` (6 aligned to 0): the light matrix's five words as
  single `GTE_CTC2`s and the background colour as `GTE_SET_BK` (one asm
  with all eight inputs gave `c3` and `c4` each other's registers, 6 to
  2 aligned); then the arms' zeroing in the order the words are written
  (`l0`, `l1`, `l2`, `bk0`, `bk1`) and `c4` read before `c7`, which the
  eight-input asm had made worse, matched it. All eight as single moves,
  or the light matrix split in two asms, are also 2 aligned before the
  reordering; the background colour as single moves is no better.
- `CollFace::Height` (still 23 aligned): the same form as `CollFace::PushOut`
  (all eight single moves, the zeroing without its `do`s) puts the arms'
  words in the original's `$t5`/`$t3`/`$t2`/`$t7`/`$t6` (19 aligned), but
  then every `$t` register is taken where `GTE_SET_IR(dx, 0, dz)` needs a
  register for its 0, and reload takes `$s0` (three instructions more,
  for its save). The original's 0 is in `$a1`, `m`'s register, so there
  it isn't a reload: a variable set to 0 is folded back into the
  constant (`dy = 0` before, or in both arms, 28 aligned or worse).
- `CollFace::InsideLocal`: splitting `GTE_SET_BK`, `GTE_SET_LIGHT`, the fourth
  plane's three moves or `GTE_GET_MAC`, in all 15 combinations, is at best
  34 aligned (`GTE_GET_MAC` alone, not kept); `CollEdgeDistances`'s four
  macros split in all combinations are 15 aligned at best (13 now).

## Group 1ac: `CollFace::Height` (23 to 3 aligned)

- `CollFace::PushOut`'s form (the slope's three words read into `c4`, `c7`,
  `c3` first, all eight as `GTE_CTC2`s, the zeroing without its `do`s)
  was 19 aligned with `GTE_SET_IR(dx, 0, dz)`'s 0 a reload's `$s0`. As
  three `GTE_MTC2`s with the 0 a variable `dy` set to 0 between `dx` and
  `dz` it is 10 aligned: the 0 is a pseudo of its own, born where the
  original's `addu $a1, $zero, $zero` is, and local alloc gives it `$a1`
  (set after `dz`, it's `$v0` and 14; before `dx`, 40; `GTE_MTC2(0, 10)`
  is the reload again). A constant in `GTE_SET_IR` or a `dy` passed to it
  is folded back.
- Then `bk0 = 0;` before `l2 = 0;` in the zeroing arm (a swap sweep)
  shortens `l2`'s life so that it's allocated before `b`: `b` and `l2`
  get the original's `$t2` and `$t1` (3 aligned), but those two zeroes
  are now in each other's order.
- Left besides: the quotient in `$a0` (local alloc ties it to the
  dividend; the original's is the divisor's `$v1`). The quotient or
  divisor in variables, `m <<= 12` first (that ties it to the divisor,
  but in `$v0`, 10 aligned) or `d` reused for it are no better.

## Group 1ad: `CollFace::Height` matched (3 aligned to 0)

- The zeroes back in the original's order (`l2` before `bk0`) make `l2`'s
  life one insn longer (prio 2000), under `b`'s 2105. `b`'s priority came
  down instead: `a = b;` without its `do` (one reference fewer: 5 refs,
  1754), declared before `a` and with `l1`'s half read as `g->m_30[0]`
  (each needed: either back gives 4 off). `l2` then gets `$t1` and `b`
  `$t2` with the zeroes in order (2 off).
- The quotient: the original's `$v1` is the divisor's, and `q << 5` is in
  `$a0`, not tied to `q`. Both ties fail when the dividend and the shifted
  quotient are one variable set twice in the block (two deaths, so global
  and not tied): `int h = m << 12; h = (h / a[1]) << 5;`. The quotient is
  then tied to the divisor (`$v1`), `g->m_y`'s `$v0` comes before it, and
  `q << 5` falls to `$a0`. Reusing `d` for it is the same but moves `d`'s
  earlier `mfc2` into `$a0`; `m` reused, 4 off.

## Group 1ae: `CollEdgeDistances` (still 13 aligned), the newest leads

- **Constants in the moves (#717)**: `zero` as a literal 0 in
  `GTE_SET_BK`, in `GTE_SET_LIGHT`, or both: 14, 14 and 18 aligned.
- **Block-local loads (#716)**: the light matrix's four loads as block
  locals in the original's load order (`a->vz`, `*b`, `b->vz`, `*a`) or
  source order, with or without the `do`: 19 aligned (20 with the 0 a
  literal). The original loads all four ahead of the one asm with the
  last load right before it (its `nop`) and computes the `xor` before
  `d`'s stores (the `mfc2` delay's `nop`); ours schedules both away.
- `CollFace::InsideLocal` and `CollPos::Move`: no lead from #704 (tried in 1ab),
  #706, #716, #717 or #722 applies (no division, no constant GTE input;
  `CollPos::Move`'s 7 left are the prologue's saves).

## Group 1af: `CollEdgeDistances` (13 to 11 aligned, the permuter)

The permuter (`-j1`, score 840 to 635): `a->vz`'s zero-extended half read
into a variable of its own just before `GTE_SET_LIGHT`, inside its `do`
(`az = (u16)a->vz;`), 13 to 11 aligned. Its other finds there (`db ^ da`
for `da ^ db`, the xor in `r` before the shift, a dead `p = ` inside
`GTE_SET_V0`'s operand) are 13-14 aligned and dropped.
A second run from that base (22 min, 635 to 260) only found invalid
candidates: `GTE_GET_MAC13` into a copy of the uninitialised `da` (so
`d[0]` stores garbage), or `GTE_MVMVA_LV0TR` moved after the reads. The
valid parts (`b->vz` read into a `short` before the `do`, `a` through a
copy) are 16 aligned.

## Group 1ah: `CollEdgeDistances` on the permuter (unchanged, 11 aligned)

30 minutes at `-j1` (base 635, best 260). Every candidate under 545 got
MAC1 into `r` and stored `r` to `d[0]` after the `>> 31` (or copied `da`
before it was set): invalid, `d[0]` is the distance itself (the
original's `sw $v1` of MAC1 after the `xor`). By hand: the result
returned directly, `(da ^ db) < 0`, `(da < 0) != (db < 0)`, and the two
`mfc2` in asm statements of their own, 11-13 aligned and 35-36 built.
The original has two load-delay `nop`s ours fills: after `*(int *)a`'s
load (its last, so the light's first `ctc2` waits) and after MAC3's
`mfc2` (the `xor` before `d[0]`'s store).

`CollEdgeDistances` swept over every valid assignment of its eight values
(the plane word, the table entry, the distance, the zero, `a->vz`, MAC1,
MAC3, the result) to variables, each value fresh or in any variable
dead by then (637 variants, group 2's technique): none is at the
original's length (37), none under 11 aligned (the current one's).
What's left is scheduling (the two load-delay `nop`s), not registers.

## Group 1ai: `CollPos::Move` on the permuter (unchanged, 7 aligned)

30 minutes at `-j1` (base 725, best 630). Its one find, the first
entry's copy (`u.init.m_04 = t->m_00; last = u.init;`) in a `do { }
while (0)`, is 216 built by try_func (215 off by position, 7 aligned),
as is the copy alone in one. Not kept.

## Group 1aj: the chunk's flag again (unchanged)

`-fmove-all-movables` checked against today's C: without it the parked
`CollFace::InsideLocal` (35 aligned), `CollEdgeDistances` (11) and `CollPos::Move` (7)
are the same, and `Seq::Step` and `CollFace::FindNearFace` (matched) change.
`-fno-gcse` and `-fno-strength-reduce` make `CollPos::Move` worse (84,
43); `-msplit-addresses` changes nothing. The flag stays.

## Group 1am: `CollPos::Move` and `CollEdgeDistances` on long permuter runs (unchanged)

`CollPos::Move`: 90 minutes at `-j4`, 73k iterations (base 725, best 630):
the second `u.init` store in a `do { } while (0)`, or an empty one after
the first; 7 aligned as now (215 off by position). The original saves
every register before the parameter copies; ours puts the copies of `t`
and `v` in among the saves.

`CollEdgeDistances`: 90 minutes at `-j4` with `--keep-prob 0.8`, 100k
iterations (base 635). Below the base only invalid finds: `da` read
before `GTE_GET_MAC13` sets it, `d[0]` storing the shifted result, the
`mvmva` moved after the reads. Two valid leads, by try_func:

- `u32 x = da ^ db; x = x >> 31; r = x;` (from the find at 245): the
  tail in the original's order (`mfc2`, `mfc2`, nop, `xor`, `srl`, the
  stores), 20 off, 12 aligned, 2 runs out of place (from 4); not kept,
  as the aligned count is one up: the `mfc2`s write `$a0`/`$a2` where the
  original has `$v1`/`$a0`. `GTE_GET_MAC13(d[0], d[1])` and the xor of
  `d[0] ^ d[1]` also gives that order, with two copies more (13 aligned).
- `b->vz` in a local set before `GTE_SET_BK` (555): 16 aligned.

The other half is the operands' loads: GCC puts the two halfword loads
first (`a->vz`, `b->vz`) and then the words, in any of the 48 orders of
the four in locals (with or without the `do`, 10-12 aligned); the
original loads `a->vz`, `*b`, `b->vz` and then `*a`, with a nop before
the `ctc2`s.

## Group D2 (tries, nothing kept)

- `CollEdgeDistances` (11 aligned): the four operand loads as statements
  in every order (24), one or all in a `do`, three tails (504 variants):
  9 aligned at best, by different instructions; not kept. Whichever
  register `*b` gets decides the order: in `$a3` it must load after
  `b->vz`, while the original's `$v1` leaves it free.
- `CollFace::InsideLocal` (35 aligned): the background colour set first
  (as the original, before any table address) is 40 aligned. With it, the
  variables of the four table reads, the fourth plane's and the lookups'
  order (384 variants): 36 at best.
- `CollPos::Move` (7 aligned, the prologue): the original's saves-first
  prologue is unique among the 3+-save functions of the built `langimg`
  (a scan of every prologue). No matched function shows how to get it.

## Group D2b (tries, nothing kept)

- `CollPos::Move` (7 aligned, the prologue): no flag gives the saves-first
  prologue (`-fargument-noalias`, `-fexceptions`, `-fno-sched-*`, the
  usual ones). An `asm volatile("")` barrier at the body's start doesn't
  either: the parameter copies come before it and are still scheduled
  among the saves. The saves-first prologues in the build (`TrackPlaceBike`,
  `Anim::DrawKind0`, `CModuleMr3::BikeEffects`) all store their arguments to the stack
  rather than copy them into saved registers.
- `CollEdgeDistances` (11 aligned): the four loads as statements in all 24
  orders, in a block or a `do`, times two tails (96 variants), 9 at best.
  A `do` around the result's `xor` keeps `d`'s stores after it, as the
  original, but the registers are then further off (21).
- `CollFace::InsideLocal` (35 aligned): `GTE_SET_BK` first is needed for the
  original's order (the asm is a barrier, and the table address comes
  after it there), but it's 40 aligned. A greedy sweep from it reaches 37.

## Group D11 (notes, nothing kept)

`CollPos::Move` (7 aligned, the prologue). In the original even `li $a2,
8`, which depends on nothing, comes after every save: that is a
scheduling barrier between the prologue and the body, not a dependence.
In both schedulers (haifa-sched.c's `sched_analyze_insn`) the barriers
are loop notes, EH region notes, setjmp notes and volatile asms; mips.c
adds a `blockage` after the prologue only when profiling. The parameter
copies are emitted before the body, so no `do { } while (0)` or asm in
the body can come between them and the saves; a source with the copies
after a barrier would need `t` and `v` reaching the body in `$a0`/`$a1`
(group 1w's renamed parameters, where global alloc gave both names one
register and the copy stayed before the barrier).

## Group D11b (notes, nothing kept)

`CollEdgeDistances` (11 aligned). Read in the `-dl` dump: combine folds
both word loads into `GTE_SET_LIGHT`'s asm as `(mem)` operands, so reload
loads them right before it, each into its own address register (`lw $a2,
0($a2)`, `lw $a3, 0($a3)`); the two halfwords can't be folded (an
extension isn't a general operand) and stay pseudos. In the original only
`*(int *)a` is a reload (into `$a2`, then the nop); `*(int *)b` is a
pseudo of its own (`$v1`), loaded between `a->vz` and `b->vz`. With that
one read through `*(volatile int *)b` (combine won't fold a volatile
memory reference), the four loads come out in the original's order and,
with the source order `bz`, `bw`, `az` inside the `do`, in its registers
too: local alloc ranks them by life (`az`, the last, takes `$v0`), and
sched2 then puts `a->vz`'s `lhu` first, as the reload of `*a` overwrites
`$a2`. That is 14 aligned only because the tail (`d`'s stores before the
`xor`) is still sched1's other order; `volatile` isn't the original's
either. What keeps a non-volatile load out of combine here (a use of the
value elsewhere, `b` set between, another block) is still open; as
statements in a block, in every order, the load is folded as before.
`const` on each parameter (the TrackPlaceBike fix) changes nothing.

## Group D16: `CollFace::InsideLocal` 35 to 29 aligned

From the background colour set first (`GTE_SET_BK` before the first
table read, 40 aligned: the asm is a barrier and the original's table
address comes after it): the table read through a `const` alias
(`extern const int gSinCos04[] asm("gSinCosTable");`, 40 to 31 with the
next change) and the light matrix's first three words computed in a block
of their own before the third table read (`int l1 = ...; u32 l0 = s >>
16; int l2 = s1 << 16; s2 = gSinCos04[p2 & 0xFFF]; GTE_SET_LIGHT(l0, l1,
l2, ...)`, the greedy sweep's order of the first two, 29). Either alone is
no better (35, 40); the alias declared one element long (small, one
`la`) 41. Left: the first table load comes one or two places after the
original's, the table's `lui` before the first `andi` where the
original's follows it, and other registers throughout.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `CollEdgeDistances` (12 GTE moves) and `CollFace::InsideLocal` (15: 11
  `ctc2`, 4 `mfc2`) are marked for their GTE moves only. Both are leaves
  without a frame. `CollPos::Move` (not marked) has nothing either.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D23

`CollPos::Move` 7 to 4 aligned: `DELAY_SLOT_BARRIER()` as the body's
first statement keeps the first call's arguments (`memset`'s `a0`-`a2`)
after the ten saves. The parameters' copies (`$s6`, `$s5`) are emitted
before the body and still move up among the saves. Copied into locals
after the barrier, each through `OPAQUE`, the prologue is the original's
instruction for instruction, but the extra pseudos rotate the saved
registers (`v` in `$s2`, 45); pinned to `$s6`/`$s5` (with or without
`OPAQUE`) 95-106. `-fno-schedule-insns2` breaks the rest (54).

## Group D23b

`CollPos::Move` matches (4 aligned to 0). From group D23's barrier at the
body's top:

- The parameters copied into locals after the barrier: `CollPos *t =
  t0; OPAQUE(t);` (without the `OPAQUE`, CSE folds the copy back into the
  parameter, whose copy moves up among the saves) and `register Vector3
  *v asm("$21") = v0;` with no `OPAQUE`. As a pseudo behind `OPAQUE`, `v`
  took `$s2` and the others rotated (`k`, `&t->m_pos`, `best` one
  register up, 41 aligned); pinned, every saved register is the
  original's. With an `OPAQUE` after the pin, the copies' order was `v`,
  `t`, `memset`'s `a0` (the original's: `t`, `a0`, `v`); without it, the
  original's.
- `t->m_face` read once into a local for the two stores: through the
  copy, CSE no longer forwards the first read to the second (an extra
  `lw`).
- `VecCopyL04` as macros: passed to the inline, the pinned `v` is copied
  into a pseudo (`addu $v0, $s5, $zero`) and the loop's `m = 0` moves to
  the loop's entry. The copy out of `v` takes its source through a
  pointer local, as the inline's parameter did, so `&t->m_pos`'s `vy`
  and `vz` are read off the loop's hoisted `$s3` (`VECCOPYP04`); the
  copies into `v` take it directly (`VECCOPY04`).
- Pinning `t` too (`$22`) loses the hoisted `&t->m_pos` (70-95);
  pinning `best` or `k` instead of `v`, 37-57.

## Group D24

`CollEdgeDistances` matches (11 aligned before), with five register pins,
found in that order:

- `*(int *)b` out of the asm. Group D11b found combine folds it into
  `GTE_SET_LIGHT` as a memory operand. Read into a local through
  `OPAQUE` (or pinned to `$v1`, which does the same), it stays a load of
  its own: 14 aligned with the loads in the source order `bz`, `bw`,
  `az`.
- `DELAY_SLOT_BARRIER()` after the result's `xor` kept `d`'s stores after
  it (13), and the table's word pinned to `$a0` (`register int sc
  asm("$4")`) set the top block's registers (7). With da and db pinned
  to `$v1`/`$a0` (`GTE_GET_MAC13`'s outputs) the whole tail is the
  original's, so the barrier and `OPAQUE` were no longer needed.
- The loads' order last: `az` pinned to `$v0` and `bw` to `$v1`, in the
  source order `az`, `bw`, `bz` (the original's), match. With only `az`
  pinned it is 4 off; in the other orders 1 or 2.

## Group D25: `CollFace::InsideLocal` 29 to 11 aligned

Register pins, as `CollEdgeDistances`' (group D24), found one at a time:
`x`, `y`, `z` (`GTE_GET_MAC`'s outputs) in the original's `$v1`, `$a0`,
`$a1` (29 to 24); the light matrix's first word (`s >> 16`) in `$t3`
(19); and `s` in `$t0` together with the fourth plane's `s >> 16` in
`$t3` too (a pinned local `h` passed to the asm; 11; either alone is
worse). Tried on top and worse: the first `p` (or both) in `$t2` (the
pin moves the loads), the fourth plane's word and angle as variables of
their own (pinned or not, 37-41), the background colour's first and
third values pinned to `$v0`/`$t0` (they then take registers the table
reads need, 38-41), the third table word in `$v0` (18), and the first
table index computed before the read (in a block, or as `(k << 2) +
(char *)T`, 23-34). Left: the background colour's first and third
values in each other's registers, the table's `la` before the first
index's `andi`, the third table word in `$v1` (the original's `$v0`,
loaded after the `and` that frees it) and the fourth plane's bit test in
`$a2` (the original's `$v0`).

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`CollFace::InsideLocal`: still 11 aligned (17 by position) without the `do` around `d[2] = z`. Each of its six pins is still needed (14 to 27 aligned without one).

## Group D25b: `CollFace::InsideLocal` 11 to 5 aligned

- **The third table word in `$v0`, 11 to 7.** The original loads it
  after the second word's `and`/`or`, once `$v0` is free; ours loaded it
  among the other loads, into `$v1`. Its address computed first
  (`const int *q2 = &gSinCos04[p2 & 0xFFF];`), then a
  `DELAY_SLOT_BARRIER()`, then the load into `s2` pinned to `$v0`, then
  `l2 = s1 << 16`. The pin alone was worse (18, group D25), and the
  barrier alone puts the load in place but in `$v1` (14).
- **The fourth plane's bit test in `$v0`, 7 to 5.** The test is computed
  into `r` (`r = p & 0x8000; if (!r)`), which is set again later. `w`
  (10) or the pinned `s2` (also 5) work less well or need the pin.

Left: the background colour's first and third values in each other's
registers, and the table's `la` before the first index's `andi`. Tried
for the colour: each of the three values pinned (15-24: a pin closes its
register to the block's other locals, and the loads rotate). The pins
together with `p` and `p1` pinned to `$t2` and `$v1` gave 14-29. The
values computed into locals in each of the six orders gave 5-15, the
asm's operands reversed 13, and `s` reused for the third value 15.
`*const` on each parameter: no change.

## Group D25c: `CollFace::InsideLocal` (still 5 aligned)

Read in sched1's dump and `tools/localalloc_trace.py`. The background
colour's three `sra`s are quantities 89 (`p >> 16`, life [10,20)), 90 and
91 (`p2 >> 16`, [18,20)). 91 is short, so it ranks above 89 and takes
`$v0`. 89 comes last and gets `$t0`. For the original's registers, 91
must be allocated once `$v0` (89), `$v1`, `$a2` and `$a3` are taken. That
needs a life longer than 89's: `p2 >> 16` born first in sched1's order.
- **The table's `la` after the first `andi`: an unsplit `la` gives the
  order.** The table declared small through an asm label (`extern const
  int gSinCos04s asm("gSinCosTable");`, every read as
  `(&gSinCos04s)[k]`) makes the address one `la`. The order is then the
  original's (0 opcode runs out of place); `*((p & 0xFFF) + gSinCos04)`
  for the first read does the same. Both rotate every register (35
  aligned): the first index's quantity (`andi`/`sll`/`addu`, life [22,30))
  is now born right after the asm and takes `$v0` first. Its life
  overlaps the widened range local alloc tries for 89 (birth - 3 to death
  + 3), so 89 can't have `$v0`. In sched2 the `andi` and the `la` have
  the same priority (both after the volatile asm), so their order is
  sched1's `luid`. So an original with the `andi` first in sched2 had it
  first in sched1 too, and 89 must have reached `$v0` another way.
- Tried, none under 5: the three values as locals in all six orders,
  combined with the parameters' load order (all six), the first read's
  form (`k` in a block, `(k)[T]`, pointer arithmetic) and the unsplit
  `la`; on top of the unsplit `la`, the values pinned to the original's
  `$v0`/`$a3`/`$t0` (all eight subsets, 17-38); the values computed into
  the already pinned `s2` (`$v0`) and `s` (`$t0`) (15-36).

## Group D30 (tries, nothing kept)

`CollFace::InsideLocal` (5 aligned, unchanged). In sched1's trace the
`andi`/`la` order is decided at `T-33`/`T-34`: the first index's `sll`
(insn 51) and the table's `lo_sum` (45) are ready together, then the
`andi` (47) and the `lo_sum`, all raised; the larger luid goes first
(backwards). The table's `high`/`lo_sum` (44, 45) have the lower luids
because `gSinCos04[p & 0xFFF]` expands the address before the index, so
they end up above the `andi`. The original's order (`andi`, `lui`,
`addiu`, `sll`) needs the `andi`'s luid below the `la`'s and the
`sll`'s above it: the index computed in a statement of its own before
the read (group D25's form, 23-34 for its registers). Declaration order
alone changes nothing: `p`, `p1`, `p2` declared in all six orders (set
in the same order), and the background colour's three values as locals
declared in all six orders, are all 5 with the same code. Only the order
of the sets (the luids) reaches the schedule, not the pseudo numbers.

## Group D40: `CollFace::InsideLocal` matches

5 aligned to 0, with group D35c's sched1 rules (a pinned set isn't
raised; the insn after a loop note is a barrier):

- **The background colour's third value in `$t0`.** Pinned to `$t0`
  (`s`'s register) in place, it took the register but its `sra`, no
  longer raised, went above the other two and pulled `p2`'s load up
  (15 aligned). Computed after the first two (into locals) and a
  `do { } while (0)`, it follows them: 5, with the first two swapped.
- **The first value in `$v0`.** Pinned to `$v0` as well: 1 aligned (the
  other two orders, or the second pinned instead, also 1; the first
  unpinned, 15).
- **The table's `la` after the first index's `andi`.** The index in a
  block-local pinned to `$v0` (`register int k asm("$2") = p & 0xFFF;
  s = gSinCos04[k];`): the pin keeps the `andi` in its source place, and
  as a hard register it isn't refused `$v0` by the colour's widened
  range (unpinned, in a block of its own, the order is right but every
  register rotates: 35 aligned, group D25c).

`x`, `y` and `z` are no longer pinned (still 0 without). Each other pin,
the barrier before the third table word and `r` are still needed (2 to
34 without one).
