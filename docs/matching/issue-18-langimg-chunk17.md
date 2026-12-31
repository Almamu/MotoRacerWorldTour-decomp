# The game's chunk_17: a rider's view and the maps (#18)

A rider's view (`View17`, now cockpit.h's `Cockpit`):
- reset: a value from a table by kind, three identity matrices;
- what it looks at (one of three targets at 0x78), chosen from its
  bike's state (chunk_41's object) and changed once the last change is
  done;
- a vector halved, clamped and smoothed with another value;
- eight words copied out.

Maps (`Map17`, now trackvis.h's `TrackVisSection`), each a range of positions with run-length rows:
- a list moved to the map whose range holds a position;
- a map's cell at a position: its row unpacked into the scratchpad
  (the row's number at 0x1F800000, the cells from 0x1F800004) when it
  isn't there already;
- a row unpacked: runs of 0 or 0xFF, or all 0.

Also a vector's three shorts passed to `MatRotation` (twice), and four
calls in a row.

One file, `src/langimg/chunk_17.cpp`, 0x80033720-0x80035518.

18 functions: 14 match, 3 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one small
global (`gCockpitBlink`).

## Notes

- **The scratchpad's address in a local.** `TrackVisSection::Cell` keeps
  0x1F800004 (the cells) in a saved register and reads the row's number
  as `cells[-4]`: `u8 *cells = (u8 *)0x1F800004; if (cells[-4] != y)
  ...; return cells[x];`. The call and the store use the constants.
- **Each count from the field.** `TrackVisGrid::UnpackRow` splits a row's length
  into 16-byte blocks and bytes; `w = r->m_00 >> 4; n = r->m_00 & 0xF;`
  matched, one variable masked in place didn't.
- **A variable reused.** The same function's run count shares the row
  offset's register: `k = *p++;` after `p = r->m_08 + k;`.
- **`(c << 24) >> 31`.** A run's fill byte is the top bit spread: `(s8)c
  >> 7` became `srl` and `negu` (GCC knew `c` was a byte); the original's
  `sll`/`sra` is the shift written out.
- **A value read into a local first.** `Cockpit::Angles` ends with `*c =
  a[0] = (*c * 2 + a[0]) / 3;`; the registers matched with `*c` read
  into a local before the sum (`t = *c; t = (t * 2 + a[0]) / 3;`). The
  permuter found it.
- **A constant and a test in locals.** `Cockpit::ResetPose` stores 0x1000 twice
  from one register and picks a target from a flag's negation:
  `one = 0x1000;` used for both stores, and `z = !b->m_149;` before the
  choice. With only the first, 3 instructions differed; with only the
  second, 11 (the permuter found both).
- **Identity matrices by an inline function.** `Cockpit::Reset` sets
  three matrices' diagonals to 0x1000 and the rest to 0, in an order of
  its own (each row's diagonal, translation, then the two others); an
  inline function with the twelve stores in that order matched for all
  three.

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::UpdateObject` | matches | the bike's state for the frame |
| `MatRotationSV_17`, `MatRotationSV_17b` | match | a vector's shorts passed on |
| `Cockpit::Reset` | matches | the view reset |
| `Cockpit::Update` | matches | the view each frame (Group 2d, wave 4: the digit's index decremented at the loop's start, the blink as `&&`) |
| `Cockpit::Angles` | matches | a vector halved, clamped and smoothed |
| `Cockpit::PlaceCamera` | matches | a camera from the view (inline helpers, see below) |
| `Cockpit::Draw` | matches | the rider drawn through its kind's pointer to member (group D76) |
| `Cockpit::ResetPose` | matches | what the view looks at |
| `Cockpit::PoseTo` | matches | what it looks at changed |
| `TrackVisSection::Cell` | matches | a map's cell |
| `TrackVis::SetPlayer` | matches | the current list chosen |
| `TrackVis::Follow` | matches | a list moved to a position |
| `TrackVis::Cell` | matches | the current map's cell, or 1 |
| `TrackVisGrid::UnpackRow` | matches | a row unpacked |
| `CrashBody::Step` | matches | four calls |
| `CrashBody::Start` | matches | a shape (chunk_18's `Shape18`) set up on its bike (wave 4) |
| `CrashBody::Matrix` | matches | eight words copied out |

## Stack-address pass

- `Cockpit::PlaceCamera` matches. The original recomputes the addresses of some
  stack matrices at each call and keeps others in saved registers: the
  recomputed ones are an inline function's (code inlined from an
  `inline` function computes each argument straight into its register).
  Written with two inline helpers, `func_8003425C_turn` (its own
  `SVECTOR` and matrix, the caller's matrix `m2` in a block passed in)
  and `func_8003425C_offset` (its own two vectors), the angle passed as
  an `int` (the original's `lw`), and the translation passed through an
  inline accessor `MatTrans17(&out)`, which keeps `out.t` in `$s3` as
  the original does (the permuter's find). docs/matching_techniques.md,
  "Stack addresses kept or recomputed: inline functions".

`Cockpit::Draw` calls through a pointer to member: the kind's entry of
`gAnimDrawByKind` (a `void (Anim17::*)(MATRIX *)` table whose entry 1 is set
to `&Anim17::Draw`, `Anim::DrawKind1Lit` named with `__asm__`) copied to the
animation at the view's 0x40 and called on it; GCC 2.91.66 gives the
original's test of the index, vtable entry and `this` adjustment. Left:
the saved registers (the animation's pointer copied for the call), the
`u16` at 0x8 read with `lhu` where GCC narrows it to `lbu`, and the
position's copy and the matrix's scaling read through pointers (225 off).

## Group 2, wave 3

`CobjetMotoHumain::UpdateObject` (383 instructions, untouched before) is written and
parked, 101 off with 5 opcode runs out of place. It's the bike's
(chunk_09's `Bike`) state for the frame, called last by chunk_09's
`CobjetMotoHumain::FrameEnd`: position and speeds copied from the frame's motion and
scaled down by `VecShr`, the engine speed scaled by the race's
factor at 0x470 (three `MULSHIFT`s), two flags from the motion, the gear
shown, the engine speed between the motor's lowest and its top (or the
same plus a little noise), the bike's pitch, roll and heading in angle
units (`<< 12 / 25736`, 2 pi in 4096ths), each wrapped to plus or minus
pi in at most 100 and 200 steps, then its model's matrix from them. The
bike is `Cycle17` here: `include/langimg/bike.h` can't be included in this
chunk (its declarations of `gRace` and of the GTE helpers conflict
with the ones the matched functions rely on).

What got it from 314 off:

- **The wrap loops' constant in a register.** The original subtracts 2 pi
  with `subu` from a register loaded in the loop's preheader (`lui`/`ori
  0x6487E` after the entry test); a literal (`-= 0x6487E`, `0x6487EU` too)
  became `addu` of `-0x6487E`. With `int t = pi * 2;` set inside an `if`
  that repeats the loop's test, CSE folds `t` to the constant there but
  forgets it at the loop's label, so the body keeps `x - t`: `if (x > pi)
  { int t = pi * 2; while (x > pi && i < 100) { x -= t; i++; } }`. The
  `-pi` and `pi * 2` of the second loops are `negu` and `sll` in the
  original for the same reason: CSE no longer knows `pi` past the first
  loop's labels.
- **A counter of its own for each pair of loops** (`i`, then `n`): with
  one, the count and the angle swapped `$t1` and `$t2`.
- **Vector copies through inline helpers**, the position as a local
  pointer (`pos = &b->m_64;` after the first call, kept in `$s2` to the
  end), and the heading's copy as an `if`/`else` of two copies: GCC
  cross-jumps their tails, as the original's `j` into the shared loads.
- **The rotation's angles through a pointer** (`rp = &r;` set by an inline
  taking `int`s): `$a2` holds `&r` and `$a1` its copy, the first store
  through `$sp`, as the original.
- **The three products from an inline** taking the factor
  (`Scale17(b, b->m_470)`), its shift in a local (`int sh = 12;`): the
  shift is loaded once as in the original.

Left: the short angle's first loop (GCC knows the counter is 0 at the
loop's entry and drops its first test, and folds `pi * 2` into the
subtraction; the original keeps both; a `while` like the other three
isn't rotated at all, a `do`/`while`, `for (;;)` or `goto` form, an inline
helper on a `short *`, a second `pi` all left it so), the factor's copy
into `$t5` after the first product, the engine speed's loads (GCC
rewrites `cur + 0x1000 - lo` as `cur - (lo - 0x1000)`, with locals or
without), and the last position copy's `x` read through the bike
(`0x64($s0)`) rather than `pos`.

## Group 2, wave 4

`CrashBody::Start` (476 instructions, untouched before) matches. It sets up
the bike's contact shape (chunk_18's `Shape18`, `Shape17` here): placed
at the bike's matrix, its points placed with it and given the ground, the
bike's animation pointed at the shape's identity matrix, an aim vector
from the shape's length and kind, and the matrices and angles the later
functions start from. What it took:

- **The chunk takes `-fmove-all-movables`.** With everything else right
  the last 87 differences were `$t` registers rotated by one: the
  original's constant 1 for the points' flag is in `$t3`, a reload
  register. The loop's 1 was hoisted into a pseudo that got no saved
  register (all nine are taken) and is reloaded at its use, which only
  the flag's hoisting gives. Nothing else in the chunk changes with it
  (its three parked functions stay as far off).
- **The frame's layout from block scopes.** GCC 2.91.66's C++ front end
  frees a block's locals only at the end of an `if` or of a block at the
  function's top level; a plain block nested in another keeps its slots
  until its parent ends. The original's frame (the aim's `MATRIX` at
  0x10 and the shifted vector's source at 0x30 alive to the end, the
  later matrices from 0x40) came from the vectors' block nested in the
  block of `sign`, `x` and `y`, which runs to the end.
- **Stack addresses recomputed through inline helpers**
  (docs/matching_techniques.md, "Stack addresses kept or recomputed"):
  `Apply17` (a matrix applied, plus its translation) and `Rel17` (one
  matrix's angles relative to another) take the locals' addresses, which
  the original computes anew at each call; the two matrices of the kind
  4 and 5 branch, which it keeps in `$s0` and `$s1`, through pointer
  locals.
- Vector copies through `VecCopyL17` and helpers of the same shape (the
  pose's shorts, a matrix's translation), the identity matrix and the
  translation's zeroing through inlines taking the matrix (`sw 0x14($a1)`),
  the ground's two words copied one by one, `sign = 0x1000` after the
  shift's call (a statement swap from `tools/sweep.py`).

## Group 2b, wave 4: a flag lead

A sweep of the parked functions with `--cflags=-fno-gcse` and
`-fno-rerun-cse-after-loop`: `CobjetMotoHumain::UpdateObject` goes from 101 to 50 off with
`-fno-gcse` (registers in a few places: the angle's factor, a copied
vector's pointers, the clamp loop's order); the others here are further
off with either. If it is brought to a match, the chunk can be cut after
it (its neighbours are parked or match without the flag).

## Group 2d, wave 4

`Cockpit::Update` matches, from 183 off. Its digits' loop decrements the
digit's index at the top of the body (`for (; i < 3; i++) { k--; ... }`
from `k = strlen(str)`), not in the `for`'s step from `strlen(str) - 1`:
the original's `addu $s0, $v0, $zero; addiu $s0, $s0, -1` before the
loop and the dead `addiu $s0, $s0, 1` after it are loop.c's giv start
and final value for the decrement moved into the delay slot (66 off with
that). The blink is `k = m->m_2E8 && !(c < 3);`: `slti` then `sltiu`,
where `if (m->m_2E8) k = (c < 3) == 0;` gave `xori` (`u8 t = c < 3; k =
t == 0;` matched too). The light's pick is an `if`/`else` of two calls,
not one call with `?:` in its argument (that one set the argument
first and overrode it).

## Group 2i, wave 4

`CobjetMotoHumain::UpdateObject` from 101 to 46 off: `sp = 0x3243` in a `do { } while (0)`
(54 of it) and `cur` read after `lo`, found by a greedy
`tools/sweep.py` pass. Still parked: the short angle's loop and the
factor's copy.


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `Cockpit::Draw`: 225/140 -> 226/138: `d.vx`/`d.vy` in the other order,
  `out.m[0][0] <<= 2` and `gAnimDrawByKind[1] = &Anim17::Draw` in `do { }
  while (0)`s. The sweep's best swap put `gEnvMapIndex.m_14 = &r1` after
  `EnvMap::SetMatrix(&gEnvMapIndex)` (5 fewer aligned), but the original stores
  it before the call: dropped. Moving that store among the three before
  the call changes nothing.
- `CobjetMotoHumain::UpdateObject`: no variant better (46/37).

### Second batch

- `CobjetMotoHumain::UpdateObject`: 46/37 -> 35/26. The engine speed's interpolation in
  the original's load order, the motor, `m_2BC` and `m_12E` read into
  locals in that order before the motor's `m_26`, and the divisor written
  `cur + (0x1000 - lo)` (as `cur + 0x1000 - lo` GCC folds it to `cur -
  (lo - 0x1000)`, and a `hi` local brought back the old registers). Left:
  the short angle's loop (the original tests `n < 100` at its top on the
  first pass too; GCC drops that test, knowing `n` is 0: a `while`, a
  `for (;;)`, a `goto` loop and `n = 0` in a `do { } while (0)` didn't
  keep it), the constant `0x3243` scheduled before the angle's
  division's `mfhi` in the original, and the factor's copy.

## Group 2k

`CobjetMotoHumain::UpdateObject`: 35/22 -> 34/21 aligned, the matrix's translation read
from `&b->m_64` (the original loads `0x64($s0)`, not through `pos`).
The short angle's loop, looked at again with `-dj -ds -dL` dumps:

- Its parked `do { if (n >= 100) break; ... } while (b->m_72 > sp);`
  starts with an exit test, so jump.c's `duplicate_loop_exit_test` copies
  the `n` test in front of the loop (`NOTE_INSN_LOOP_VTOP`) and the copy
  folds away (`n` is 0). The original's layout (the `n` test at the top,
  entered by falling through, the `m_72` test at the bottom jumping back
  to it) is what `while (b->m_72 > sp) { if (n >= 100) break; ... }` and
  `while (b->m_72 > sp && n < 100)` (inside the `if` or not) give: the
  shape is then right, 24 aligned.
- But those forms carry `m_72` in a register around the loop where the
  original reloads it (`lhu`) at the top of the body: the duplicated exit
  test loads `m_72` into a pseudo in both copies, the store in the body
  is forwarded into the bottom copy, and CSE's `cse_around_loop` then
  replaces the body's load with that pseudo (seen in `.cse`, not `.loop`;
  `-fno-gcse` keeps it). Casts on the read or the write (`(short)`,
  `unsigned short *`), `t` as `short`, `sp * 2` in place, the store
  through a pointer and `-fno-move-all-movables` don't change it. The
  int angle's loop above (`m_394`) carries its value in the original too,
  so the two loops were written differently.
- An `asm` with operands at the top of the do loop (`__asm__("" :
  "+r"(n))`) stops the duplication (jump.c refuses asm in an exit test)
  but GCC then rotates the loop the other way (29 aligned); `asm
  volatile("")` without operands, block-scoped locals in the test and an
  `asm` before the loop don't change anything.

## Group 2l, wave 4

`tools/try_func.py --fields` on both parked functions: `CobjetMotoHumain::UpdateObject`
the same; `Cockpit::Draw`'s differences are the matrix's scaling read
through a pointer to `out` (offsets 2 to 0x10 from `$s0`), not wrong
members.

- `CobjetMotoHumain::UpdateObject`: 34/21 -> 20/20. The short angle's first loop written
  like the second (`while (*a > sp && n < 100)`) through `short *a =
  &b->m_72;`, and `sp = 0x3243;` without its `do { } while (0)`: the
  original reloads the angle with `lhu` at the loop's top, where through
  the field GCC carried the stored value in a register across the back
  edge (the second loop, through the field, carries it as the original
  does). Left: the pointer itself (the original addresses `0x72($s0)` and
  keeps 2 pi in `$v1`; through the pointer GCC folds 2 pi into an
  `addiu`), and `Scale17`'s factor (the original copies `k` for the
  second and third products and loads the shift once; the shift as a
  parameter, a copy of `k` in the inline or the first product reading
  the field don't change it).

### Second batch

- `CobjetMotoHumain::UpdateObject`: 20/20 -> 4/4. `Scale17(b, b->m_470)` written out as
  three `MULSHIFT(b->m_1xx, b->m_470, 12)` lines: the original copies
  the factor for the second and third products and keeps the shift in one
  register, as GCC does with the inline gone. Left: the 2 pi loop's
  pointer (4 instructions). Through the field, every loop form keeps the
  angle in a register again (6 to 18 aligned).

## Group 2m, wave 4

- `CobjetMotoHumain::UpdateObject` matches. The first loop subtracts `sp * 2` in its body
  (`b->m_72 -= sp * 2;`, through the field, no pointer and no `t`): the
  loop's top is a join, so the body's block doesn't know `sp` is
  0x3243; loop.c hoists the product, and the CSE pass after the loop
  folds it to 0x6486 in the preheader, where `sp` is known, leaving the
  `subu` with a register. With the subtraction in its own register the
  angle is also reloaded at the loop's top, as the original does. With
  `t = sp * 2` set before the loop, CSE folds 2 pi into an `addiu`.

## Group 2o, wave 4

`Cockpit::Draw` (117 aligned, 226 by position):
- The matrix's scaling: each element read into a `short` local, then
  stored shifted (`short x = po->m[i][j]; po->m[i][j] = x << 2;`, a
  macro). The HImode local is loaded with `lhu` and sign-extended at the
  shift where combine can't fold the extension into the load, and with
  `lh` where it can: the original's mix (`lh` for 0x0 and 0x8 to 0x10,
  `lhu` + `sll 16`/`sra 14` for 0x2 to 0x6) instruction for instruction.
  195 by position, still 117 aligned. All nine read first, then stored,
  gives the same loads but not the original's interleaving.
- What the original keeps in saved registers: `&r1` in `$s0` across
  `MatRotationV`, then `&out` in `$s0` across `MatMul` (the
  scaling reads through it), `out.t` in `$s1` (e is dead by then), and a
  copy of the animation pointer in `$s0` for the pointer-to-member call
  (its index and `m_04` read through the copy, its pfn, delta and `this`
  through `a`); `r1.t` is written directly, and `d` reads `r1.t` and
  `m6.t` through pointers made after the call. Written that way (block
  pointers, the copy as an inline's parameter) the shape comes close,
  but `v` and `a` swap (`$s3`/`$s2`): `a` has 10 references over 169
  instructions against `v`'s 16 over 382. 153 to 193 aligned, not kept.

### Second batch

`Cockpit::Draw`: the copy of the animation pointer. In an inline taking
both the outer `a` and `(Anim17 *)&v->m_40` (as the copy) and reading
the kind and the pointer to member's index through the copy, GCSE's copy
propagation removes the copy again (193 aligned, the frame 8 bytes
larger). With the copy's references gone `a` would have fewer than `v`
(9 over 169, `floor_log2(n) * n / live` 0.16 against `v`'s 0.17) and
the two would take the original's `$s3`/`$s2`, so the copy is what sets
the registers here. A `swap` sweep's best (112) moves `gEnvMapIndex.m_14 =
&r1` after the `EnvMap::SetMatrix` call that reads it: dropped.

## Group 3aj

- `Cockpit::Draw` (117 aligned): the colour written as chunk_40's
  `Colour40` (a `switch` on 7 and 6, the grey set first) gives 116 aligned,
  two instructions short. Kept. No opcode twin (best 0.36).

## Group 1al

`Cockpit::Draw` from 117 to 42 aligned (84 by position), still parked.
A search of parked pairs across all of langimg put it next to chunk_40's
`CModuleMr3::BikeDraw` (4 aligned): a 37-opcode run in common (the eye's matrix
copied, `MatMul`, `d` as r1.t - m6.t, `VecRotateGte`), every
instruction of it right in 618BC's build and wrong in ours. Taken from
618BC:

- `d` as 618BC's `VecSub40` writes it: both translations through
  pointers, all six read, then the three subtractions.
- Then, by the same original: the bike's translation read once into
  three locals, stored to `p` and to `r1.t` (the original stores each
  value twice from one register, no pointer to the source's `t`), and
  `&out` taken once as `po` before the copy and used for the product,
  the rotation and the scaling (the original's `$s0`).
- The animation pointer for the kind's table and the pointer-to-member
  call written as a second `(Anim17 *)&v->m_40`, not `a`: `a` then has
  fewer references, falls below `v` in global alloc's order and takes
  the original's `$s3` (`v` `$s2`), and the second pointer is the copy
  the original makes in `$s0` in the colour test's delay slot.
- The colour as a `switch` with case 7 before case 6 (default to the
  grey): the original's block order (test 6, test 7, 7's colour, 6's).

Left: `r->m_08 & 7` read as `lbu` (the original's `lhu`), the scaling's
nine elements in another schedule (all read first, or two ahead: worse),
and `an->m_04`/`&gEnvMapIndex` in each other's registers around the
sprite's call (the four statements in any order give the same).

## Group D3

`Cockpit::Draw` 43 to 42 aligned: `r->m_08 & 7` stored into the `s8`
`m_clutAdd` is narrowed to an `lbu`; read into a `u16` local first it is
the original's `lhu` (casts in the expression still narrow). Left: the
scaling's schedule (the original loads two or three elements ahead of
their stores; ours all first, then the stores; the macro with an `int`
temporary, `<<= 2`, `*= 4`, through a `short *`, reversed or through
`out.`: the same or worse) and two registers around the sprite's call.

## Group D3c

`Cockpit::Draw` (42 aligned, unchanged). We tried CModuleMr3::BikeDraw's lead (#917)
on the same 0x9E / `D_800CC2A8` block. The clut was declared as an array
and read as `D_800CC2A8[0]` (the original's `lui $v0`, `lw $a2,
%lo($v0)`), and its read was put with the `m_draw` copy in two nested
`do { } while (0)`s, the sprite's `m_14` stored before `gEnvMapTexture`.
This gives the original's order there: the `m_draw` words, the clut
read, 0x9E, `m_14`, the clut store. But the registers differ: the clut
is in `$a1` (original `$a2`), the 0x9E in `$a2` (`$v1`), and the
sprite's address is computed late into `$v0` (the original's `$a3` comes
early, before the `m_kind` load). The function is 48 aligned that way,
43 with the array alone. A pointer to the sprite set at the block's top
or just before `m_14`: 48.

## Group D9

`Cockpit::Draw` (42 to 36 aligned, 81 off, 317 built). #920's sweep had
the `do` around the table's store dropped (39). `tools/sweep.py greedy`
from there put a `do` around the colour's store, the statement before
it (38). It also scaled `m[1][2]` after `m[2][0]` (36). With a plain
block instead of that `do`, or nothing, it's 37. What's left is still
the scaling's schedule, the pointer-to-member call's `$a1`/`$a2`, and
where 0x9E is stored.

## Group D9b

`Cockpit::Draw` (36 to 27 aligned, 48 off, 316 built: the original's
length). The pointer-to-member call's argument is now passed through a
pointer local in a block of its own (`{ MATRIX *pq = &out;
(an->*an->m_draw)(pq); }`). With `&out` written in the call, `$a1` was
set before the index's `blez` and filled its delay slot, which pushed the
index into `$a2` and the function into `$a3`. Now it is set in the
`jalr`'s delay slot as in the original, and the whole call matches.
`po` declared for the whole function and used for the call (also for
`VecMulFix`) was worse (83). `(a->*a->m_draw)` and `(an->*v->m_model.m_draw)`
were no better.

Left:

- The scaling's schedule (the original loads two or three elements ahead
  of the stores, and the first one after `VecMulFix`'s `$a1`).
- The kind's table: the original keeps the model pointer in `$v1`, sets
  the sprite's address after it, and stores 0x9E after `D_800CC2A8`'s
  load. Ours stores 0x9E before the table's loads. Moving the statement
  (before or after any of its neighbours), the sprite through the small
  `D_800CBCA0_0` alias (which keeps its `la` whole) and the kind in a
  local don't change that order. Stored before the table's copy, the
  registers come out as the original's but the order is further off (31).
- `tools/sweep.py greedy` finds nothing.

## Group D20b

`Cockpit::Draw` (27 aligned, unchanged). The scaling's schedule comes from
sched1's dependences. `m[0][0]` is read and stored through the frame
(`(plus $fp 16)`, CSE's fold of `po + 0`) and the other eight through
`po` (`reg 109`, set from `$fp + 16` with no `REG_EQUAL` note). alias.c
can't tell `po + 2` from `$fp + 16`, so every load after the first
depends on `m[0][0]`'s store (`-dS`). The original loads `m[0][1]` and
`m[0][2]` before that store. So either its `po` was known to be `&out`
there, or `m[0][0]` went through the same base. Through `out.` for all
nine: 114 aligned, with no `po` left in `$s0`. The natural order through
`po`, or `m[0][0]` alone through `out`: 29.

## Group D24

`Cockpit::Draw` (27 aligned, unchanged).

- `OPAQUE(po)` makes `m[0][0]` go through `po` as well, so the nine
  share one base: 74 to 79 aligned, wherever it is placed. Other ways to
  derive `po`, none better: `MATRIX *const`, `(char *)&out + 0`,
  `&(&out)[0]` and `MatMul`'s argument as `&out` give 27; `po` set after
  `MatMul` or just before `VecRotateGte`, 35.
- The scaling written as the original's interleave of loads and stores,
  in locals (`m00`, `m01`, `m02` read, `m00` and `m01` stored, `m11` and
  `m10` read, ...): 31. The stores through `po` are scheduled freely
  anyway (one base, different offsets), so only `m[0][0]`'s frame store
  keeps its place. With `m[0][0]` read first, the first three loads take
  `$v0`/`$v1`/`$a2` where the original has `$a2`/`$v0`/`$v1`, in every
  order of the three reads (31 to 34). The natural `SHL2_17` order in
  locals: 29.

## Group D24c (tries, nothing kept)

`Cockpit::Draw` (27 aligned, unchanged).

- `po` given a known value for alias.c (`reg_known_value` needs a
  `REG_EQUAL` or `REG_EQUIV` note on its set): through an identity inline
  (`po = Id17(&out)`), or the scaling as an inline taking `po` or `&out`:
  the same code (27, 29 in the natural order). sched1's `-dS` dump shows
  each load after `m[0][0]`'s frame store depending on it, as before.
- The scaling written as the original's interleave (the first three read,
  `m[0][0]` and `m[0][1]` stored, `m[1][1]` and `m[1][0]` read, ...): 31,
  the first loads in order and `$a1 = 0x4000` first as the original's, but
  in `$v0`/`$v1`/`$a2` for `$a2`/`$v0`/`$v1`. Pinning those three locals
  (as `short` register variables): 65-73, 314-318 built; the second and
  third only, 25 aligned but 314 built (a sign extension lost).

## Group D38 (tries, nothing kept)

`Cockpit::Draw` (27 aligned, unchanged). The first row's three elements read
into `short` locals before `m[0][0]`'s frame store (`short m00 =
po->m[0][0], m01 = ..., m02 = ...;` then the three stores, the other six
through `SHL2_17`): sched1 then has `m[0][1]`'s and `m[0][2]`'s loads
above that store, as the original (only the later loads depend on it),
and the scaling's opcodes are the original's; 31 aligned, the registers
left. `tools/localalloc_trace.py` on it: `m[0][0]`'s quantity (load,
shift, store; 4 references over 8) and `m[0][1]`'s (6 over 12) tie at the
top priority and go first in quantity order (`$v0`, `$v1`), `m[0][2]`'s
(6 over 18) gets `$a2`. The original has `m[0][0]` in `$a2` and
`m[0][1]`'s `sra` in a register of its own (`lhu $v0; sll $v0; sra
$a3, $v0, 14`), so its sign-extended value isn't tied to the load there
and that quantity is shorter. Every order of the three reads, three
orders of the six other elements (32-34) and `m00` pinned to `$a2` (72,
318 built), `$v0` or `$v1` (31, 34): none better.

## Group D46 (tries, nothing kept)

`Cockpit::Draw` (27 aligned, unchanged). The original's scaling uses four
registers where ours uses three: by column, `$a2` for `m[0][0]`,
`m[1][0]`, `m[2][0]`, `$a3` for `m[0][1]`, `m[1][1]`, `m[2][1]` (the
first behind `lhu $v0; sll $v0; sra $a3, $v0, 14`, so the sign-extended
value has a register of its own), `$v1` for the third column, `$v0` for
the `lhu`/`sll` temporaries. That looks like three temporaries set once
per row, each set three times (a pseudo with three deaths isn't local
alloc's; global alloc then gives it a register free over all three
rows). Tried on D38's form (the first row read before `m[0][0]`'s frame
store, 31 aligned):
- `m[0][0]` or `m[0][1]` worked on in place (`m00 <<= 2; po->m[0][0] =
  m00;`, group D41c's chain), the shifted value in a local of its own,
  `m01` an `int` with a `(short)` cast: 31-32.
- `m01`'s stored value pinned to `$a3` (`register int s asm("$7") = m01
  << 2;`): the whole chain goes to `$a3` (local alloc ties the dying
  inputs to the hard register): 32; with `m[0][2]` stored first, 35.
- `KEEP_LIVE` of `m00` or `m01` (with match.h, which chunk_17 doesn't
  include yet): 321 built (a sign extension kept for the asm), 47-48.
- Three shared `short` temporaries, one per column, read per row then
  stored (`x0 = po->m[i][0]; ...; po->m[i][0] = x0 << 2;`), stored one
  by one, or holding the shifted values (`x0 = po->m[i][0] << 2;
  po->m[i][0] = x0;`), in D9's element order or by rows: 29-32 (combine
  folds the temporaries into the loads and stores, so none reaches
  global alloc); as `int`, 116.


## Group D52

`Cockpit::Draw` 27 to 22 aligned (316 built), still parked. The scaling's
nine elements are now written as 18 statements, each element read into
a `short` local and then stored shifted, in the order a search found
(`x11`, `x01` read, `m[0][1]` stored, `x02`, `x10`, `x00` read, ...).
The search was 1200 random orders of the reads and stores (each read
before its store; 24 at best), then a hill climb over moving one
statement anywhere (every valid move, about 600 builds a round): 24 to
22, and no single move helps after that. The original's own order
(the natural one, loads two or three ahead) is not among the best: what
it has and ours doesn't is one register per column (`$a2`, `$a3`,
`$v1`), and no order gives that. Also tried, no better: the kind's table
stores (`0x9E` and `D_800CC2A8`'s copy) swapped, through
`D_800CBCA0_spr`'s fields, through a local, and `D_800CC2A8` declared
as an array (22-24).

## Group D60 (tries, nothing kept)

`Cockpit::Draw` (22 aligned, unchanged). The original's scaling, read
from the listing: one register per column (`$a2` for `m[i][0]`, `$a3`
for `m[i][1]`, `$v1` for `m[i][2]`, `$v0` for the `lhu`/`sll`
temporaries of `m[0][1]` and `m[1][0]`). Tried: the nine elements as
`po->m[i][j] <<= 2` by rows or by columns (313 built, 32-33), `= x * 4`
(29), a row pointer per row (38), three column temporaries set once a
row (31), the reads and stores in the original's own order (31), and
the shifted values or the reads pinned to the column registers (`register
int s asm("$6") = x00 << 2;` and the like, in the original's order or
D52's): 62-137, the pins move the whole function.

## Group D64 (tries, nothing kept)

`Cockpit::Draw` (22 aligned, unchanged). The tail before `EnvMap::SetMatrix`:
the original loads `an->m_model` into `$v1` and stores `0x9E` after the
`m_draw` copy and the `D_800CC2A8` load; ours loads it into `$a2` and
stores `0x9E` between the `m_kind` load and the copy. Tried, 22 every
time: the four statements (the `m_draw` copy, the `0x9E` store,
`gEnvMapTexture`'s and `m_14`'s) in all 24 orders, `D_800CC2A8` read into a
local at each place (24 more), the kind in a local, `v->m_model` for
`an`, and `0x9E` in a local. Through a pointer to the sprite, 29. No
order of the statements changes the code, so the tail likely follows
the scaling's registers (group D60).

## Group D69 (notes, nothing kept)

`Cockpit::Draw` (22 aligned, unchanged). Local alloc traced on the scaling
block, the 18 statements after `VecRotateGte`.

- `VecMulFix`'s argument moves (`$a0`, `$a1`) are set at the top of the
  block, as in the original, so the temporaries choose from `$v0`,
  `$v1`, `$a2`, `$a3` and the `$t`s.
- sched1 brings the sign-extending loads (`lh` of `m[1][1]`, `m[2][1]`,
  `m[1][2]`, `m[2][0]`) together ahead of their shifts. Their lives
  then overlap: `m[0][0]`'s chain [130,152) takes `$a3`, and `m[1][1]`'s
  [142,170) takes `$t0` because everything else is held. The original's
  lives are short, one column register each (`$a2`, `$a3`, `$v1`).
- The `lhu`/`sll 16`/`sra 14` mix (`m[0][1]`, `m[0][2]`, `m[1][0]`) is the
  same in D52's order as in the original. These are the elements whose
  load stays a separate `movhi`.
- Left: an order sched1 doesn't bunch (D60's natural orders are 29-31),
  or a reason it keeps the original's.

## Group D72 (tries, nothing kept)

`Cockpit::Draw` (22 aligned, unchanged). The scaling's nine elements in
natural orders, measured again: each read and stored in row order 29,
one element read ahead 28, two ahead 31, a row read then stored 31,
`<<= 2` in place 32 (313 built).

- **What a row at a time shows.** With a row read and then stored, the
  shape is the original's (`lh`, `lhu`, `lhu`, the shifts, the stores,
  then the next row's loads). The registers are rotated, though: ours
  are `$v0`/`$v1`/`$a2` for the original's `$a2`/`$a3`/`$v1` on row 0.
  In the original, the `sra 14` of `m[0][1]` and `m[1][0]` writes a
  register other than its `sll 16`'s (`sll $v0, $v0, 16; sra $a3, $v0,
  14`). Ours ties the two (`combine_regs`: the input dies there). Untied,
  the `lhu` pseudos are short and take `$v0`/`$v1` first, so `m[0][0]`
  gets `$a2`.
- **`KEEP_LIVE` doesn't work here.** A `KEEP_LIVE` of the previous
  element after each read is 53 (323 built). The empty volatile asm is
  a barrier for both schedulers, and the `short`'s `"r"` operand needs
  its own sign-extension.
- Left: something that breaks the `sll`/`sra` tie without a volatile asm
  in the block.

## Group D76: `Cockpit::Draw` matches (22 aligned to 0)

The chunk is now complete (18 of 18). In the order taken:

- **The scaling: one `int` per column, reused for every row and shifted
  in place.** `int c0, c1, c2;` read from a row, `c0 <<= 2; c1 <<= 2;
  c2 <<= 2;`, stored, three times. The original's one register per
  column (`$a2`, `$a3`, `$v1`) and its `lh`/`lhu`-`sll 16`-`sra 14` mix
  come out as they are: 22 to 8 aligned, only the sprite's tail left.
  The same with `short` columns is 32, the columns read and stored as
  `x << 2` 116 (int) or 31 (short), each row read into three `int`s then
  stored shifted 31, `= (int)m * 4` 29.
- **The `0x9E` store through the plain symbol as a struct's field**
  (`((Spr17 *)&gEnvMapIndex)->m_00 = 0x9E;`) and the clut read as an array
  (`extern int D_800CC2A8[];`, `gEnvMapTexture = D_800CC2A8[0];`): the store
  stays after the pointer-to-member copy's stores (a scalar, through the
  old `int` alias, moved above them; matching_techniques.md, "A scalar
  global's read moves past struct stores"), with its own `lui $at` (the
  sprite's own alias shares the high half with the sprite's address,
  `sw $v1, 0($a3)`), and the clut loads through `lui $v0` / `lw $a2`.
  Each alone: 10 (the store) and 7-11 (the array); together 6, only the
  sprite's address and the clut swapped (`$a2`/`$a3`). All 24 orders of
  the four tail statements were measured on each form.
- **The sprite's address pinned** (`register Spr17 *sp asm("$7")`, set
  after the copy): `$a3`, as the original (1 aligned; plain local or
  `&D_800CBCA0_spr` at each use, 6; the clut pinned to `$a2` instead,
  50).
- **The table's store in a `do { } while (0)`** (`gAnimDrawByKind[1] =
  &Anim::DrawKind1Lit;`): the sprite's `lui` was scheduled before that
  store; with the barrier it comes after the model's load, as the
  original's. It matches (also with the model or its kind read into a
  local before the pin).

Not needed any more: the chunk's `D_800CBCA0_0` alias (dropped). A
greedy `tools/sweep.py` on the 8-aligned form found nothing.
