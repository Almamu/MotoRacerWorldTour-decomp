# The game's chunk_06: racers, visibility, particles (#7)

The racer's arrays and planes, a visibility test through the GTE, the
static racer's reference count, and a pool of 100 particles. One file,
`src/langimg/chunk_06.cpp`, 0x8001D760-0x8001F7E4.

17 functions: all 17 match (the last, `Particles::Emit`, in group D102).

## The settings

GCC 2.91.66, `-G8`, addresses unsplit (the game's default), divisions
without checks, and two small externs (`RandomFractions::s_next`, `gFrustumRefs`):
`langimg.chunk_06_*`.

Unsplit, unlike chunk_03 to chunk_05: `FrustumStaticFini` and
`FrustumStaticInit` take the static racer's address with one `la` (a `nop`
in the branch's delay slot, where split addresses put the `lui`), and
match only with `-mno-split-addresses`; every other function matched so
far matches either way. Their reference count, `gFrustumRefs`, and
`RandomFractions::s_next` are the file's small globals (`$gp`).

## The particles' kinds

`gParticleDefs` holds the kinds (`ParticleDef`, 64 bytes): how many a step
(`m_rate`, 4.12 of the strength), the step, gravity and drag, a speed, two
spreads (of the direction and of the position), two ramps of three values
with the life fraction where they turn (`m_mid`), and a life range. A
random fraction is `gRandomFractions[(u8)RandomFractions::s_next++]` (chunk_07 fills the
table). Each particle gets its two ramps' steps, 16.16 over each part of
its life; each step is stored twice (first the difference, then the step),
as the original does.

`Particles::Emit` matches (group D102), after a long run of groups below;
the absolute strength is the branch-free `(s ^ s >> 31) - (s >> 31)`.

## The functions

| Function | State | Notes |
|---|---|---|
| `Frustum::Setup` | matches | the racer's setup (11 arguments), with split addresses (wave 2) |
| `Frustum::Free`, `Frustum::ClearCells` | match | the racer's arrays freed and cleared |
| `Frustum::Transform` | matches | the racer placed by a matrix (wave 2) |
| `Frustum::Contains` | matches | inside the racer's three planes |
| `Frustum::CullBegin` | matches | the planes' normals as the GTE's light matrix |
| `Frustum::CullEnd`, `Frustum::SphereVisible`, `Frustum::SpheresVisible` | match | visibility of spheres in the light matrix's frame |
| `Frustum::ScanGround` | matches | the racer's outline as six triangles, scaled, passed on; a wait of 18 first |
| `Frustum::ScanTriangles` | matches | the racer's ground triangles walked, each half handed to `Frustum::ScanSpan`: with an empty `asm` using `z2` (group 1n) |
| `Frustum::ScanSpan` | matches (group D24c) | a triangle half's rows walked through a run-length table |
| `FrustumStaticFini`, `FrustumStaticInit` | match | the static racer's last and first user |
| `Particles::Reset` | matches | the particles reset |
| `Particles::Emit` | matches (group D102) | particles of a kind along a segment |
| `Particles::Step` | matches | the particles' frame |

- **An undeclared clobber.** `Frustum::CullBegin` loads the light matrix
  through `$v0` and `$v1` in one `asm` block; it matches only with `$v1`
  declared clobbered and `$v0` not (`GTE_SET_LIGHT_M`): the original's
  macro left `$v0` out, and GCC's register choice around it follows.
- **Read, then subtract in place.** `Frustum::SphereVisible` reads the point's
  three coordinates into locals, subtracts the camera's and shifts them
  in place, and the GTE's results come back into the same locals.
- **A temporary started at 0.** `if (ok) v = test; ok = v;` with `v = 0`
  first, where a ternary took other registers (`Frustum::SphereVisible`).

## Near-misses pass

- `Particles::Step` (the particles' frame) matches, from 23 off. The new
  position is summed into the position's locals first (`x += vx; ...`,
  then the three stores), the speed's change computed into its own local
  (`vy -= g >> 12;` then stored), and `VecMulFix32` declared returning
  its vector, as chunk_68 defines it: declared `void`, the alpha's
  computation after the call took `$v0` where the original has `$v1`.

## Wave 2, group 1: split addresses, `Frustum::Setup`, `Frustum::Transform`

- **The chunk takes split addresses.** `Frustum::Transform` reads the sine
  table with `lui`/`addiu` pairs, its `%hi` hoisted out of a loop and
  spilled, which only split addresses give. The two functions that
  wanted `-mno-split-addresses` (`FrustumStaticFini`, `FrustumStaticInit`) take
  the static racer's address as one `la` with it declared small,
  `extern int gFrustum;` used as `(Racer *)&gFrustum` (chunk_33's
  case in docs/matching_techniques.md, "Small globals"), and every
  matched function still matches. `Frustum::Setup`, parked for its sine
  table's two bases, matches with no change to its C.
- `Frustum::Transform` (parked, 48 off): the racer placed by a matrix. Its
  slot's angle gives the two side axes (0x58, 0x64); the matrix is
  loaded whole into the GTE's rotation and translation
  (`GTE_SET_RT_V`, through `$v0` and `$v1`); each of the three planes
  gets its normal rotated from the racer's axis and its distance
  (`RacePlane::m_d`, a 31-bit field under a flag) from a rotated point;
  then the outline's ten points (`m_C0` and `m_pts`, from the range at
  0x148 to 0x15C) are rotated and moved. What mattered: the plane
  pointer as a local stepped in the `for`'s increment after `i`, a
  pointer to the point declared inside the loop (`Vector3 *pp = &p;`,
  hoisted into `$s6` as the original's), and the outline's fields
  stored one by one with chained assignments where two share a value
  (`c.vy = d.vy = b.vy = a.vy = 0`), which gives the original's store
  order. Left: the length and width in other registers after the loop,
  and the hoisted `%hi`'s spill slot 4 bytes lower.

## Wave 2, group 2: `Frustum::ScanTriangles`

- `Frustum::ScanTriangles` (parked, 24 off): the racer's outline triangles
  (`Frustum::ScanGround`'s six) walked. Each triangle's vertices are turned so
  the first is the farthest (z), the two halves are cut at the racer's
  last row (`(m_24 - 1) << 12`), and each is handed to `Frustum::ScanSpan`
  with its edges' slopes (x per z, `<< 6` twice) and a `Span06` (its
  height, first row and which half, and the racer's values the walk
  needs: the middle plane's normal and distance, 0x138, 0xC0, 0x154 to
  0x164). What the walk adds to the racer's counts at 0x28 to 0x30 is
  added, in quarters, to the three counters passed in; their sum is the
  result. `Frustum::ScanGround` takes the counters as `int *` now.
- **The permuter on `MULSHIFT` code.** The function was 214 off by hand;
  the permuter, given `MULSHIFT` as a declaration it only parses
  (`PERM_PRETEND`) and `mulshift.h` included by the compile script,
  found three things: `zmax` declared before the vertices (the order
  global-alloc sees them), the far half's `z0 - zmax` in its own local
  before the cut's `z -= zmax`, and one statement in a `do { } while
  (0)` (most likely a macro's; it moves the slopes' registers). 214 to
  24 off. `tools/permuter_setup.py` includes `mulshift.h` now.
- `Frustum::Transform` went from 48 to 35 off with `VecRotateGte` declared
  returning its output (`addu $v0, $a1`, chunk_67's definition): its
  loop now matches.

## Wave 2, group 3: `Frustum::Transform`

Matches (from 35 off). Two more things, after `VecRotateGte`'s return
type:
- **The outline's fields in the original's order**, found by the
  permuter: `a`'s and `b`'s z (`r->m_15C / 2`) right after their x,
  before `c`'s x. The order of the outline's statements decides which of
  the length and width get `$a1` and `$a2` after the loop.
- **An unused `volatile int`.** The hoisted sine-table `%hi` is spilled
  to `0xC4($sp)`, 4 bytes past the last local; GCC put it at `0xC0`. An
  unused `volatile int` declared after the locals takes `0xC0` and moves
  the spill slot, the frame's size unchanged (an aggregate would take
  8). The original's dead local, most likely.

## Wave 5, group 1c: `Frustum::ScanSpan` written (parked)

A triangle half's rows walked, for `Frustum::ScanTriangles`: each row's columns
(xa to xb, widened by half a slope each way, clipped to the racer's width)
looked up in the row's run-length table, and every cell in the span not
yet flagged is flagged and listed. 355 of 359 instructions, 12 opcode runs
out of place; what got it there:

- **Struct fields in memory, not registers.** The walk's state is a local
  struct at 0x20 (count, run, cell index; GCC 2.91 has no dead-store
  elimination, so even the `sw $zero, 0x28($sp)` at the end and the
  `sw $sp, 0x28($sp)` at the start, a pointer to a 0x20-byte local, stay).
  The cell loop copies the fields into locals first.
- **The walk with gotos in the original's block order.** The gap case is
  placed after the first run's test and reached from the loop's; the hit
  inside a run is after the cursor's stores, in the middle of the cell's
  selection, and jumps back to them. Structured loops duplicated the gap
  case or put the hit first.
- **`n = 0` reached from three places**: no row, before the span's start,
  and gap longer than the span: written once after the `if (*rp)` block,
  the other two paths `goto ok` past it.
- **Locals read before the first `MULSHIFT`.** Both products' operands
  are loaded before the first asm (volatile asm is a barrier to the
  scheduler), so they are locals; the second's `(w >> 16) << 12` from a
  whole word, as the original's `lw` (a field `>> 16` became `lh`).
- **The cell loop a `while (n > 0)` inside `if (n > 0)`**: the entry test
  is threaded away and the bottom test is the original's; a `do`/`while`
  was laid out with its test at the top.
- **if/else orders**: `if (skip2 <= 0) { ... } else { fast path }` and
  `if (run < 0) { ... } else { k = left = left - 1; }`, so the shared
  `left - 1` tail is the one GCC cross-jumps to.

Left: the frame. The original keeps `r->m_30`, the second half-slope and
the width at 0x34, 0x38 and 0x3C (4-byte slots, so none of them got a hard
register in global alloc), with `$s2`/`$s3` the reload registers for
`MULSHIFT`'s shift. Here global alloc gives the slope and the width `$s2`
and `$s3`, and reload, needing them, spills them to slots with gaps
(0x38, 0x40, 0x44), so every stack offset after 0x34 is off by 4 or 8.
Then a few copies the original has: the first column copied into the
walk's count and again into its start, the walk's result copied before
its sign test, and its negation done on each side (an inline function's
argument and return value would give those). Making the three spilled
values `volatile` locals or declaring them in other orders didn't help.

## Wave 8, group 1j: `Frustum::ScanSpan` (307 off to 59)

- **The frame.** The cursor struct was 0x14 bytes ending with the cell
  index, an `int` passed by address; GCC 2.91 rounds a struct local to 8
  bytes, so the stack values after it (`r->m_30`, the second half-slope,
  the width) went to 0x38, 0x40 and 0x44. With the index its own `int`
  after the cursor, they take 0x34, 0x38 and 0x3C, the frame 0x68: 307 to
  289 off. Putting the three values themselves in a struct got the slots
  but freed their registers, and the rest shifted.
- **The columns divided in place** (`x0 /= 4096; x1 /= 4096;`, the
  quotient in the dividend's register), and the walk's start a copy of
  `skip` (`start = skip;`, used for the gap's offset).
- **The walk's result copied for its tests** (`k = off;`, both sign tests
  on `k`, the negations of `off` on each side) with the first side's `n =
  0` its own (`if (n < -off) n = 0; goto ok;`): without that, cross-jumping
  shared the two sides' tails.
- **The row inside the index**, `rp = &rows[s->m_z / 4096]`: 284 to 67.
  A `row` variable first gave the original's order but another register
  for it, and everything after shifted (equal by an aligned count).
- **The next run read before the cursor's stores** (`nx = *(u8 *)p;`):
  the stores might alias it, so read last it stays after them. 67 to 59.

Left (59, 4 runs): the original computes the row first (into `$a1`,
before the columns) and copies the first column into the walk's count
before the walk (`addu $a3, $a2`), so `p` gets `$a2`; the width's
reload register and a few temporaries differ from there. An inline
function for the walk gives both copies but puts the hit case before the
caller's test (the return label's at its end). The permuter (an hour,
-j4) found nothing that held.

## Wave 8, group 1j: `Frustum::ScanTriangles` (24 off to 20)

- **The far half's cut in its own local** (`int d = zmax - z;` for the
  two steps and `h -= d;`, `z` set to `zmax` after): the original keeps
  the cut in `$a2` and `z` in `$t0`. 24 to 20.
- The permuter's do-while works as well around the whole `if (h <
  -0x1000)` as around its statement (same 20), but not around the cut
  before it, and dropping it is 47.

Left: in the second half, the original computes the cut (`subu $t0`)
before the height's test, and fills the test's delay slot from its body;
here the cut goes into the delay slot, and that body's MULSHIFT takes
other registers (the shift in `$t4` for `$t5`). The cut in its own local
there (22), the body through an inline (47), and the cut in a do-while
(47) didn't do it; the permuter (30 minutes) found nothing.

## Wave 9, group 1m: `Frustum::ScanTriangles` (still 20)

- **The near half's `zmax - z0` in a local before its test** (`do { int
  d0 = zmax - z0; if (h < -0x1000) xa = x0 + MULSHIFT(sa, d0, 12); }
  while (0);`) puts the cut before the test and the subtraction in its
  delay slot, as the original: no runs out of place. But `z0` and `z2`
  then swap `$s2`/`$s3` throughout (30 aligned): `z0`'s live range drops
  from 163 to 161 against `z2`'s 162 (39 references each). Writing the
  tests and cuts with `z0`/`z2` instead of `z` (CSE folds them back), the
  rotation's copies in other orders, the colour reads before `z2`'s and
  the later uses of `z0` moved were all 29 or more; `d0` in `ret` the
  same. Kept in the write-up only, as a lead: something that adds two
  insns of `z0`'s life, or a reference to `z2`, would make it 0 runs and
  probably the original's registers.

## Group 1n: `Frustum::ScanTriangles` matches (with an `asm`)

Wave 9's lead, the near half's cut in a local before its test (`do { int
d0 = zmax - z0; if (h < -0x1000) xa = x0 + MULSHIFT(sa, d0, 12); } while
(0);`), with one more reference to `z2` right after the rotation loop,
`__asm__("" : : "r"(z2));` (an input-only empty asm: no code, no new
value), matches. `z0` and `z2` both have 39 references, `z0` living 161
insns and `z2` 162, so `z0`'s priority was the higher by a hair and it
took `$s2`; the extra reference puts `z2` ahead (`$s2`) and `z0` in the
original's `$s3`. The same asm at the top of the loop body, before the
`c0` reads or at the end of the body moves the scheduling (one insn more,
or 41 aligned); `OPAQUE(z2)` (input and output) is 33. Plain C that adds
the reference wasn't found: `z2 <= z1`, `!(z1 < z2)`, the test through
`z` or `h` (a copy), the rotation's tests as `z1 > z0 || z2 > z0`, its
copies in other orders. Removing one reference to `z0` would do the same.

## Group 1n: `Particles::Emit` (still 137 aligned)

The first sum (`VecAddTo(&q, vel, &o); VecCopy06(&v, &q);`) moved
into an inline helper with `q` as its own local, so that the call would
compute `q`'s address again (techniques, "Stack addresses kept or
recomputed: inline functions"): 137 to 151 aligned.

## Group 1r: `Frustum::ScanSpan` (still 59 off, 45 aligned)

The row first, as the original computes it (into `$a1`, before the
columns' divisions), as `int row = z / 4096;` (from the particle's `z`
read once at the row's top, or from `s->m_z`), then `rp = &rows[row]` or
the int sum with the index first (`(Row06 **)(row * 4 + (int)r->m_1C)`,
the original's `addu $a1, $v0, $v1`): 3 runs out of place, 48 aligned,
but two instructions short. The quotient takes the dividend's register
(`sra $v0, $v0, 12`), so reorg can't copy the shift into the `bgez`'s
delay slot as the original's `sra $a1, $v0, 12` there; the walk's
`skip = x0` copy (`addu $a3, $a2`) is still folded too. The index sums
in place (`s->m_z / 4096 * 4 + (int)r->m_1C`, or by bytes) are 44 and 45.

## Group 1s: `Particles::Emit` (still 137 aligned)

The first difference written in place (`dir.vx = to->vx - from->vx;`),
into three locals stored after, or through a pointer to `dir`: 136 to
137, the stores still between the loads. The kind's `ParticleDef *` taken
at the top (the original computes `&gParticleDefs[kind]` before the
difference and keeps it in `$s3`) and used for the step and the rate:
the same code, CSE already shares the address.

## Group 1w: `Frustum::ScanSpan` (still 59 off, 45 aligned)

The walk's copy written as `start = x0; skip = start;`, as `skip = x0;
start = x0;` or as `start = skip = x0;`: the same code (`skip` and `x0`
still share `$a2`). `skip = x0` in a `do { } while (0)`: 178 aligned.

## Group 1x: greedy sweeps (aligned ranking)

`tools/sweep.py greedy NAME --keep DIR` on every parked function, each
kept rewrite read against the original (all swaps here are of adjacent
stores or loads with no call between them).

- `Frustum::ScanSpan`: 45 to 21 aligned (59 to 284 by position): `run = *p++`
  in a `do`, `left` declared before `seen`, `w = r->m_20 << 12` above the
  cells pointer's load.
- `Particles::Emit`: 137 to 100 aligned: `VecMulFix32` called through a
  `void` alias (`VecMulFix32V`; as a `void` prototype for the whole file
  it changes the matched `Particles::Step`), `s = (strength ^ sg); s -= sg;`,
  `a = d->m_a[1] - d->m_a[0]` in a `do`, and four swaps of adjacent
  statements (`k = ps->m_4B04` above `Spread06`, `dt` above `p`, `u32 t`
  declared first, `m_28` stored before `m_def`, `m_step[1]` before
  `m_shift[1]`).
- `Track::Seek` (84 to 83 with three `do`s) not taken; `Track::LinePos`,
  `TrackPlaceBike`: nothing better.

## Group 1y: hand edits on the swept source

- `Frustum::ScanSpan` (21 aligned, 284 by position): the sweep's `do` around
  `run = *p++` makes it one instruction longer; without it it is 49 by
  position, 36 aligned (kept: aligned is the ranking). Computing the row
  (`s->m_z / 4096`) before the columns, as the original does into `$a1`,
  gives that order but the row in `$v0` and two instructions short
  (24-47 aligned).

## Group 1ae: `Frustum::ScanSpan` (still 21 aligned)

The columns' division and count in #722's forms (one variable set twice):
`n = x1 / 4096; ... n -= x0;` 30 aligned (either order of the two
divisions; 53 with `n = x1; n /= 4096;`), `x1 /= 4096` first 25, `x1 -=
x0; n = x1;` 21 (the same code), `x1 = x1 / 4096 - x0` 183.
`Particles::Emit`'s divisions all have the quotient in the dividend's
register, as ours; #722 doesn't apply.

## Group 1af: `Frustum::ScanSpan` on the permuter (unchanged, 21 aligned)

30 minutes at `-j1` (base 1385, best 875). Its candidates, by try_func:

- `filled = 0` declared in the `x1 >= 0` block, before `rp` (not in the
  row's block): 284 to 44 off by position and the original's length
  (359), but 31 aligned for 21. Not kept; a lead for the shape, as it
  is the first form at the right length.
- `s->m_z / 4096` into a variable for the row's index (with or without
  the `>= 0` test through it): 28-32 aligned.
- The row's pointer tested through the array again (no change), and one
  that reuses `x0` for the index (invalid).

## Group 1ai: `Frustum::ScanSpan` on the permuter (unchanged, 21 aligned)

30 minutes at `-j1` from group 1af's lead (`filled = 0` in the `x1 >= 0`
block, 359 built, 44 off, 31 aligned; base 970, best 775). Its finds, by
try_func: the row's pointer tested through the array (44 off, 31
aligned, as the base), the row's index in a variable set in the `>= 0`
test (the same), `x0` reused for `s->m_z` (invalid: `x0` is read after),
`idx` through a pointer and `seen`'s declaration moved (junk). By hand
from the lead: `filled` after `rp` (no change), `off` moved out with it
(49 off), the row's pointer or index before the columns' divisions (the
original divides `s->m_z` first; 358 or 357 built, 32-44 aligned). Not
kept.

## Group 1aj: the chunk's flag again (unchanged)

`-fmove-all-movables` checked against today's C: without it
`Frustum::ScanSpan` is 64 aligned (21) and `Particles::Emit` 130 (100), and three
matched functions change (`Frustum::Transform`, `Frustum::ScanTriangles`,
`Particles::Step`). `-fno-gcse`, `-fno-strength-reduce` and
`-msplit-addresses` are no better for either. The flag stays.

## Group 1am: `func_8001EAF4` on a long permuter run (unchanged, 21 aligned)

60 minutes at `-j4`, 62k iterations, from the parked C (base 1385, best
565). The finds: the row's index (`s->m_z / 4096`) in a variable set
before the columns' divisions (860, 1020; by try_func 24 aligned, 358
built, as group 1ai's), and at 565 the same index put in `xa`, which is
invalid (`xa` is read again at the loop's next span), with the cell
table's pointer loaded in a statement of its own (alone: 21 aligned,
360 built; with the index variable 24).

## Group D3

- `Particles::Emit`: `--fields` showed the original storing `m_a.m_step[0]`,
  `m_b.m_step[0]` and `m_b.m_step[1]` twice (the difference, then the
  difference divided), ours once. Each pair written `step = a; shift =
  16; step = (a << 16) / m;` keeps both (with the shift stored first,
  flow deletes the first store as dead; a `do` around either store or the
  read-back `step = (step << 16) / m` doesn't help): the fields match, 104
  to 111 aligned. A greedy sweep from there: 96 aligned, 245 by position
  (from 325): `k = ps->m_next` and the second ramp's difference in `do`s,
  `m_def` stored before `m_28`. The hoisting and spills are what's left.
- `Frustum::ScanSpan` (21 aligned, unchanged): the row computed before the
  columns' divisions (`int row = s->m_z / 4096;` then `rp = rows +
  row`) gives the original's order but `row` in `$v0` (24 aligned); a
  shared `t` for the two half-slope clamps, `ha != 0 && xa - ha < xa`
  forms, `z` read once into a local: the same code. 30 minutes of
  permuter: only junk (`n = x1; n -= x0`, `xb` reused for the row).

## Group D3c

`Frustum::ScanSpan` (21 aligned, unchanged). In the original the row
index (`s->m_z / 4096`, from the `m_z` loaded for the loop's first test,
kept in `$v1`) comes before the two `x / 4096`. Ours divides `x0` and
`x1` first. With `rp = ...[s->m_z / 4096];` between `x0 /= 4096;` and
`x1 /= 4096;` the function is the original's length (359; ours was 360)
and 39 off by position instead of 284. But it is 35 aligned: the load of
`m_z`, `x0` and `t` take `$a2`, `$a1` and `$v1`, where the original has
`$v1`, `$a2` and `$a1`. Not kept. A greedy sweep from there (one round,
a `do` around `x1 /= 4096`, 32 aligned and 287 by position), `m_z` read
into a local for the test and the index, the index divided first in a
local, and the other orders of the three statements: 24 to 35 aligned.
`tools/regprio.py` fails on this chunk (an IndexError in
`names_from_g`), so the priorities weren't read.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Frustum::ScanSpan`: marked for four `sub`s, each a `MULSHIFT`'s
  (0x8001EE48, 0x8001EE74, 0x8001EFF4, 0x8001F020: `mult`, `ori $x, $zero,
  0x20`, `sub`, `mfhi`, `sllv`, `mflo`, `srlv`, `or`). A leaf with a 0x68
  frame: `$fp` at 0x60, `$s7` down to `$s0` at 0x5C-0x40, `$s5`, `$s7` and
  `$s4` stored first because they're written next; `a1` and `a3` go to the
  caller's slots (0x6C, 0x74) as GCC stores arguments it reloads. Its
  epilogue mixes the last stores with the restores (`sw $s2, 0x30($s5)`
  after `lw $s0`), as sched2 does with GCC's RTL epilogue (chunk_16's
  `CobjetMotoHumain::Turn` stores through `$s4` before restoring it the same way).
  `Particles::Emit` (not marked) has nothing.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D20

`Frustum::ScanSpan` (21 aligned, unchanged). The original divides the row
first (`m_z`'s copy into `$v0`, the shift into `$a1` in the `bgez`'s
slot), then `x0` and `x1`, then reads `r->m_1C`. The row in a local set
first (`int row = s->m_z / 4096;`) gives 24 aligned, 358 instructions;
set in a `do { } while (0)` it is 359 (27 off by position, 24 aligned),
the order right and the registers of `m_z`'s load and the two `t`s
swapped (`$a1`/`$v1`). Pins (the row in `$a1`, each `t` in `$a1`, `m_z`
read into a local in `$v1`), every subset: 21 to 46 aligned; a pinned
`m_z` is loaded twice.

## Group D24c: `Frustum::ScanSpan` matches (21 aligned to 0)

From group D20's lead (the row before the columns' divisions), step by
step (aligned counts with `tools/try_func.py --aligned`):

- The row computed into `n` (set later to the count) rather than a
  variable of its own: the quotients' temporaries then get `$v0` (a row
  variable of its own outranked them, with or without its `do`): 24 to
  18. `rp` as the integer sum with the index first, `(Row06 **)(n * 4 +
  r->m_1C)`: the original's `addu` order, 17.
- The row in `rp` itself instead of `n` (`rp = (Row06 **)(s->m_z /
  4096);`, the sum through `(int)rp`) and the second `t` pinned to the
  original's `$a1`: 11. `rp` then has the original's `$a1`; in `n` it
  had `n`'s `$t2`.
- `skip = x0` as `skip`'s initializer, first in the block: the copy is
  then scheduled first, as the original's (10, no opcode out of place);
  `seen` declared before `left` (their zeroes' order): 8.
- The first `t` pinned to `$a1` too: `s->m_z`'s load takes `$v1`, as the
  original's (as a pseudo, `t` outranked it for `$v1`). But `x0 = t` is
  then a copy from `$a1`, `skip = x0` inherits the preference (`-dg`:
  `;; 134 preferences: 5`), and `run`, allocated before `skip`, avoids
  the register `skip` prefers: `run`, `p` and `skip` rotated (35).
  `run` pinned to `$a1` puts them back (2); its one death into a
  temporary (`off = run - skip - 1`, local alloc suggesting the dying
  hard register to the output) needed the difference pinned to the
  original's `$v1` (`register int d asm("$3") = run - skip; off = d -
  1;`): a match.

Each change is needed (removing any one: 1 to 276 aligned). Not it:
pinning `s->m_z` to `$v1` (with or without `OPAQUE`: the first test then
tests the copy, 22-45), the row pinned (17-53), the columns' divisions
in `do`s (33), `skip` or `p` pinned instead of `run` (11-29), `rp` pinned
(33-71), a shared `t` (no change).


## Group D26: `Particles::Emit` (96 aligned, unchanged)

The first difference: the original loads the six words (`to` and
`from`) before any subtraction and stores, and computes `kind * 64` and
the table's address first; ours loads, subtracts and stores `x` before
`y`'s loads. Written as three plain statements (`dir.vx = to->vx -
from->vx; ...`): 95, the same interleaving; `step` read before the
difference 96; the difference through a pointer to `dir` 96; `step`'s
read in a `do { } while (0)` 104. The spills (`&pos`, the kind's offset)
are still what's left.

## Group D36: `Particles::Emit` (96 aligned, unchanged)

- Why the first difference's loads are interleaved with its stores: the
  `.lreg` dump shows the six loads in source order before local alloc,
  and `update_equiv_regs` moving each (a register set once from memory
  and used once) down to its use. `KEEP_LIVE` on the six loaded values
  (a second use) keeps all six loads first, as the original: 98 aligned,
  the registers then the other way round (`$v0`/`$v1`/`$a3` for the
  original's `$t0`/`$t1`/`$v0`), and the kind's table address still after
  them. One `KEEP_LIVE` alone: 96 to 99.
- The `-dL` dump (the chunk has `-fmove-all-movables`): the sums' `&q`
  (`sp + 0x70`) is one pseudo for both `VecAddTo`s (CSE shares it), so
  loop moves it out (`$s7`, life 75); `&pos` is folded into the call's
  argument and isn't. The original has them the other way round. A `do {
  } while (0)` around either `VecAddTo` (137, 171), one `q` for both
  sums at the body's top (96), `&pos` through a pointer set at the outer
  loop's top (99): no better.

## Group D43: `Particles::Emit` (96 aligned, unchanged)

The original clamps the strength through a copy (`slti`, `bnez` with
`addu $v1, $v0, $zero` in its slot, then the 0x1000): `int a = abs; s =
a < 0x1000 ? a : 0x1000;` (or with `s = a; if (a >= 0x1000) s =
0x1000;`) 100, `__builtin_abs` with the same 99, `s = strength < 0 ?
-strength : strength` 103. Still the spills of Group D36.

## Group D50: `Particles::Emit` (96 to 75 aligned)

Still parked (335 built for 336). The `.lreg` dump named the saved
registers: ours gave `$s7` to `sp + 0x70` (the sums' `&q`) and `$fp` to the
constant 16, and spilled `t`; the original has 16 in `$s7`, `t` in `$fp`,
and builds `&q` at both calls.

- The speed's sum through an inline with its own `q` (`VecAddCopy06(&v,
  vel, &o)`): written in the loop's body, the two calls' `&q` (both
  `sp + 0x70`) are one pseudo (the `.lreg` dump: one set, CSE sharing it),
  which loop hoists into a saved register. Through the inline the first
  call builds its `&q` in `$a0` (why the inline's address isn't shared
  wasn't looked into). Alone 113 (the shift of registers); with the next
  one, 91: 16 takes `$s7` and `t` `$fp`.
- The second sum's `&pos` through a pointer set at the outer loop's top
  (`Vector3 *pp = &pos;`): hoisted and spilled, as the original's
  `lw $a2, 0x90($sp)` (ours sets it at the function's top, CSE sharing
  it with the copy's address).
- The ramps in two variables, `a` for `m_a` and `b` for `m_b` (the
  original's `$a0` and `$a1`), with no `do`s: 90; each difference split
  (`b = d->m_b[1]; b -= d->m_b[0];`) and the second divisor in two
  statements (`m = mid != 0x1000 ? mid : 1; m = 0x1000 - m;`: in one, fold
  gives `mid != 0x1000 ? 0x1000 - mid : 0xFFF`, three instructions short):
  83; `a` pinned to `$a0` (free it takes `$a1` with `b`): 75.

Left: the kind's offset and table address first and the difference's six
loads before its subtractions (the original's prologue), the spill slots'
order (the original's 0x80 is the kind's offset, ours the step), `&pos` at
the function's top, and the particle's address (`+ 0x2584` added after the
second sum in the original). Tried, none better: the kind's `ParticleDef *`
at the top or the step read first (75), the clamp through a copy (78),
the pos copy or the abs moved (87-89), `&pos` through a pointer at the
function's top (98), a pointer for either `&q` (96-104), the second sum
through an inline wrapper (113), and a greedy sweep (nothing).

## Group D53: `Particles::Emit` (75 to 68 aligned)

Still parked (335 built for 336).

- The spill slots: reload numbers them in pseudo order, and the original's
  first (0x80) is the kind's offset (`kind << 6`), before the step (0x84),
  `len` (0x88), `n` (0x8C) and `&pos` (0x90). Declared at the function's
  top, `step`, `len` and `n` get their pseudos before the offset (ours had
  the step at 0x80 and the offset at 0x8C). The kind's entry taken first
  (`ParticleDef *pd = &gParticleDefs[kind];`, its offset and address
  computed first, as the original's prologue) and `step`, `len` and `n`
  declared where they are set (C++): every slot in the original's place,
  75 to 68. `pd` keeps `$s3`, `from` `$s1` and `strength` `$s2`, as the
  original. `pd` as `gParticleDefs; pd += kind;` gives the same count with
  the saved registers shuffled.
- Left: the original's table address is a pseudo with no register (its
  `lui`/`addiu` rematerialized into the spill register `$t5` at the top
  and at the loop's entry); ours lives in `$s4` from the top to the loop's
  entry, where cse2 copies it into the loop's hoisted one. `-fno-gcse` is
  worse (77). The first difference's six loads are still interleaved with
  its stores (`KEEP_LIVE` on the loads or the differences: 69-72), and the
  particle's address is still `ps + (k * 96 + 0x2584)` where the original
  adds the 0x2584 last, after the second sum. Taken late (before
  `p->m_def`), through an inline returning `&ps->m_items[k]`, or as
  `ps->m_items + k`: 68 to 169.
- Then D55's lead (#1099): `gParticleDefs` through a small asm-label
  alias (`extern int gParticleDefsSmall __asm__("gParticleDefs");`, used
  as `&((ParticleDef *)&gParticleDefsSmall)[kind]` for `pd` and the loop's
  `d`): its address is one `la` (`lui`/`addiu` into one register), as the
  original's: 68 to 62 aligned, 336 built (the original's length). Only
  `pd` aliased: 72; only `d`: 68. `gRandomFractions` the same way in
  `Rand06` on top: no change (62), so it isn't kept.

## Group D57: `Particles::Emit` (62 to 48 aligned)

Still parked, 336 instructions.

- The first difference (`VecSub06(&dir, to, from)`) with each component
  in `a`'s variable, set twice (`int x = a->vx; ... x -= b->vx;`): its six
  loads come first, then the three subtractions, then the stores, as the
  original's prologue (the first 0xAC bytes now match). Set once (six
  loads into locals, then `x = ax - bx`), each load and subtraction was a
  birth that sched1 raised to just above its use, between the stores
  (alias.c lets the argument pointers' loads pass the stack stores). Each
  load pinned to the original's register instead: 57; the loads in a
  `do { } while (0)`: 67; `OPAQUE` on each: 65.
- Tried on top, none better: the particle's address as an integer sum
  (`(int)ps + k * 96 + 0x2584`, either order: 73), its `+ 0x2584` as a
  second set before `p->m_def` (79: the add, unraised, goes above the
  `VecAddTo` call, where the original's is after it), the first part
  behind `OPAQUE` (111-124), the pos copy through a pointer or
  `VecCopyA42`'s form (no change: CSE folds them all), `OPAQUE` on the
  copy's pointer (53) or the loop's `pp` (no change), and the clamp
  through a copy (49-51).

Left: the clamp's copy into `$v1` in the branch's delay slot and the pos
copy's registers (the original builds `&pos` in `$v1` for the copy and
again at the inner loop's entry for the spill slot 0x90, ours keeps one,
set at the top), then the particle's `+ 0x2584` after the second sum.

## Group D62: `Particles::Emit` (48 aligned, unchanged)

- **chunk_06 doesn't include `match.h`.** An `OPAQUE` or
  `DELAY_SLOT_BARRIER` written in it compiles as a call to an undeclared
  function (g++ 2.91 only warns; a `jal` and its argument moves come
  out), so group D57's `OPAQUE` tries here measured calls. Rerun with
  the include: `OPAQUE` on the loop's `pp` or `KEEP_LIVE_G(pp)` 48 (no
  change), on the pos copy's pointer 53, the clamp through an `OPAQUE`d
  copy 49-51.
- **The `+ 0x2584` after the second sum.** `p = (Particle *)((u8 *)ps +
  k * 96);` early and `p = (Particle *)((u8 *)p + 0x2584);` after the
  second `VecAddTo`: the small offsets of the original's stores, but the
  add rises above the call (`p` crosses calls, so sched1 doesn't tie it
  to the call): 79. A `DELAY_SLOT_BARRIER()` between the call and the add
  keeps it below, right after the call (the original's is after the
  `q.vx` and `m_02` loads): 78, and the loop's entry changes (the table
  and `ps` reloads). A fresh pointer (`it = pb + 0x2584`) stays below the
  call by itself, but CSE folds each field's address into `pb + 0x2584 +
  off`, so `pb` lives on and `it` takes `$t2` (73). With the `do`
  around `k`'s read dropped, `k`'s `lh` moves to the original's place
  after the first spread's loads, but the build is 335 instructions
  (53). None kept.

## Group D64: `Particles::Emit` (48 to 41 aligned)

Still parked, 336 instructions.

- **The inner loop's `&pos` set first in its body** (`Vector3 *pp =
  &pos;` before `d`, where it was set at the outer loop's top). Loop
  hoists it to the inner loop's entry, and reload spills it there, after
  the `beqz` (the original's `addiu $t5, $sp, 0x10` in its slot, then
  `sw $t5, 0x90($sp)`). At the outer loop's top CSE had shared it with
  the pos copy's `&pos`, set at the function's top. The copy now builds
  its own `&pos` in `$v1`, as the original's: 48 to 41. After `d`'s
  read, 46; `&pos` written in the call, 72; at the outer loop's top
  with `KEEP_LIVE_G(pp)` (with `match.h`), 57.
- Retried with `match.h` included (group D62 found the earlier `OPAQUE`
  tries had compiled as calls): the clamp through a copy (`int c = s;`,
  with `OPAQUE(c)`, `KEEP_LIVE(s)` before or after the test, an `else`,
  a ternary): 42-46, the copy coalesced with `s` or one instruction
  more; the pos copy as a struct assignment (`pos = *from;`): 72; through
  a pointer with `OPAQUE` after its first store: 54.
- Left: the clamp's copy (the original's abs is in `$v0` and the clamped
  value in `$v1`, set in the branch's delay slot; ours computes it into
  one register, and the pos copy's loads come after the abs where the
  original interleaves them), then the particle's `+ 0x2584` after the
  second sum.

## Group D69: `Particles::Emit` (41 aligned, unchanged)

Notes only, on the clamp.

- **What the original's clamp is.** `slti $v1, $v0, 0x1000; bnez $v1;
  move $v1, $v0` (slot); `li $v1, 0x1000`. The slt result and the
  clamped value share `$v1`, so the copy can't come before the `bnez`
  in the RTL (it would conflict with the slt). It is the branch target's
  insn, which reorg put in the slot: `if (a < 0x1000) goto L1; c =
  0x1000; goto L2; L1: c = a; L2:`. That is `if (a >= 0x1000) c =
  0x1000; else c = a;` with `a` and `c` separate variables.
- **jump.c rewrites that if/else.** Written plainly, the copy is made
  first (`c = a; if (a >= 0x1000) c = 0x1000;`, the copy before the
  test: 46, 337 built). With an `OPAQUE` in the else arm, the constant
  moves first instead (42). A ternary is folded to a `MIN_EXPR`, which
  tests `<= 0x1000` (`slti 0x1001`, 45). `OPAQUE(s)` after `s = 0x1000`
  in the then arm keeps the if/else. You then get the original's
  `bnez` to the copy (`bnez; ...; li; j; nop; L1: move`: 42, 339
  built).
- **Why reorg doesn't take the copy into the slot.** It first fills the
  slot from above, with the pos copy's last store, `sw ..., 8(&pos)`.
  In the original that store reads `$v1` (`&pos`), which the `slti`
  then overwrites, so it can't move. Ours has `&pos` elsewhere. Pins
  give the abs, its sign and the result the original's registers:
  `a` in `$v0`, `sg` in `$a0`, `s` in `$v1` (`register ... asm`). The
  slt then takes `$v1` (42, 339). `&pos` then takes `$a0`: its tried
  range [21,31) overlaps the slt's `$v1` at [30,32). In sched1's order
  the last store and the `slti` are adjacent (`tools/localalloc_trace.py`).
  sched1 also puts the abs chain (`sra`, `xor`, `subu`) before the pos
  copy, where the original's registers make sched2 interleave them:
  the abs's `xor` into `$v0` has to follow `vy`'s store from `$v0`.
  Moving the copy around the abs, or writing it through a pointer
  pinned to `$v1`, is 42-48.
- Left as D64 left it: the clamp's copy and the pos copy's
  interleaving (with the leads above), then the `+ 0x2584`.

## Group D72: `Particles::Emit` (41 aligned, unchanged)

Tries on the clamp and the pos copy. `match.h` was included in a
scratch copy for these. Nothing kept.

- **`&pos` as a global pseudo** (#1129's lever): one `Vector3 *pp`
  for the copy (`pp = &pos; VecCopyP06(pp, from);`) and the inner
  loop's `pp = &pos;`. This gives 74 (339 built); with D69's if/else
  clamp, 71-77. Loop and reload now handle one pseudo where the
  original has two.
- **The copy written out, with a `DELAY_SLOT_BARRIER()` after `vy`'s
  store** (`x`, `y`, `z` loaded into locals; `pos.vx = x; pc->vy = y;`
  barrier; then the abs and `pc->vz = z;`, then D69's clamp, with `sg`
  and `a` pinned to `$a0`/`$v0`): 48 aligned, 339 built. sched1 can no
  longer put the abs chain first, and the final order is the original's
  from the first load to the `bnez`: `lw vx`, `sra`, `sw vx`, ...,
  `xor`, `subu`, `slti`. The registers are not. `vx` is in `$v0` for
  `$v1` and `vy` in `$v1` for `$v0`, `&pos` in `$a1` for `$v1`, and `vz`
  in `$a2` for `$a1`. `strength` and the kind's entry swap `$s2`/`$s3`.
  The slt (priority 1) still takes `$v1` before `&pos`, whose tried range
  overlaps it. Without the pins, 52. `&pos` pinned to `$v1`: 49, and the
  slt goes to `$a0`. Pinning `x` to `$v1` as well gives wrong code
  (`x` and `pc` share `$3`), not kept.
- Left as before: the clamp's copy in the delay slot needs `&pos` in
  `$v1` and the slt after it, then the `+ 0x2584`.

## Group D81: `Particles::Emit` (27 to 10 aligned)

Still parked, 336 instructions, 15 off by position.

- **The first spread's third value pinned to `$a3`** (a copy of
  `Spread06`, `Spread06A`, for the first spread only: the second's
  registers already match). Free, it took `$t0` and the
  RandomFractions::s_next counter `$a3`; pinned, the counter takes `$t0`,
  and ps's reload and k's `lh` follow the third value as in the
  original (27 to 16).
- **The slot's address in two steps, the second through a variable
  set twice.** `pa = (u8 *)(k * 96 + (int)ps);` after k's read (the
  int sum with the index first gives the original's `addu` operand
  order), then after the second `VecAddTo`: `pa += 0x2584; p =
  (Particle *)pa;`. With `p = (Particle *)(pa + 0x2584)` and pa set
  once (group D79's two pseudos), CSE folds the 0x2584 back into the
  stores' offsets (`sw $s2, 0x2584($s1)`: pa's value is still in the
  table). Setting pa again kills that value, so CSE can't, and p, a
  copy set after the call, isn't raised above it (16 to 10). A dead
  reassignment instead (`pa = 0;`, `pa = (u8 *)ps;`) also stops the
  fold but loses pa's base for alias analysis: the q loads no longer
  pass the stores to p (36, 339 built). An `OPAQUE(p)` the same (60).
- Tried, none better: `k * 96` in a block variable, or behind
  `OPAQUE` (32); pinned to `$v0` (35: the pin's range moves the
  spread's registers); `dt` after k's read (38: the divisor's
  constant is hoisted after the table's), between k's read and pa
  (22, same); k read before the spread (16); `p->m_28` stored before
  `m_def` (16); the `swap` and `dowhile` sweeps (none better).
- Left: `k * 96` is computed in `$s1` (pa's register) where the
  original computes it in `$v0` and adds ps into `$s1`; with no
  anti-dependence on `$v0`, sched2 raises gTimerFrameMs's load above
  it (the original loads it after the `addu`). After the second sum
  the original loads `q.vx` and `m_02` before the `addiu $s1, $s1,
  0x2584`; ours adds first.

## Group D81b: `Particles::Emit` (10 aligned, unchanged)

Why `k * 96` is in `$s1`, read from the `.lreg` dump and
`tools/localalloc_trace.py`: `pa` (reg 122) is local to the loop's
first block (it dies at the `+ 0x2584`, which CSE turns into `p = pa +
0x2584`), so when its `addu` is reached, the `* 96` chain (`sll`,
`addu`, `sll`: 202-204) dies into a register with no quantity yet and
local alloc ties all four into one quantity (`combine_regs`), which
crosses the calls and gets `$s1`. In the original the chain has its own
register (`$v0`), so either `pa` wasn't local alloc's (it lives in more
than one block or dies twice) or the chain didn't die at the `addu`.

- **`pa` made global** (`KEEP_LIVE(pa)` after the stores, or `p` itself
  set twice: `p = (Particle *)(k * 96 + (int)ps); ... p = (Particle
  *)((u8 *)p + 0x2584);`): the chain takes `$v0` and the `addu` is the
  original's, but 35 aligned. The `+ 0x2584` is then an in-place add on
  a pseudo that crosses calls, and sched1 raises it above the
  `VecAddTo` call (sched only keeps an insn below a call when a pseudo
  it uses crosses none: `REG_N_CALLS_CROSSED == 0`); and the chain,
  now feeding it, is scheduled straight after k's load, inside the
  spread's lifetimes, so its `$t0`/`$v1` counter and scale swap (local
  alloc's priorities: the scale's life 70 to 78). A
  `DELAY_SLOT_BARRIER()` after the call, before it or after the
  chain: 34-41.
- **The chain kept alive past the `addu`** (`int m = k * 96; pa = (u8
  *)(m + (int)ps); KEEP_LIVE(m);`, or `KEEP_LIVE(k)`): the chain gets
  `$v0` too, but the volatile asm fixes sched1's order around it: 42.
- `pa = (u8 *)ps + k * 96`, `(int)ps + k * 96`, `pa = (u8 *)ps; pa +=
  k * 96;`: the same code (10).

So the original's `p` is most likely set from the sum by a pseudo that
crosses no call (as ours: CSE's `p = pa + 0x2584`) while the sum itself
was global or its chain lived on; neither shape is found yet.

## Group D84: `Particles::Emit` (10 aligned, unchanged)

Tries on the `k * 96` chain that local alloc ties to `pa` (group D81b).
None kept.

- **#1163's dead `OPAQUE` does nothing here.** `OPAQUE(m)` after `pa =
  (u8 *)(m + (int)ps)`, with nothing reading `m` after it, gives the
  same code (10). So do `m` set twice (`int m = k; m *= 96;`) and
  `OPAQUE(k)` after the sum. Flow deletes the asm before local alloc,
  and `combine_regs` still sees the chain die into the block-local
  `pa`. An `OPAQUE(m)` that stays (before the sum) is 32. `pa = (u8
  *)ps; OPAQUE(pa); pa += k * 96;` is 73, and `pa` pinned to `$s1` 49.
- **`pa` made global with a second life of its own** confirms D81b's
  reading. One way reuses the parameter (`from = (Vector3 *)(k * 96 +
  (int)ps); ... from = (Vector3 *)((u8 *)from + 0x2584); p = (Particle
  *)from;`): 136. The other uses a function-scope `u8 *pa = (u8
  *)from;` for the pos copy: 137. In both the chain is computed in
  `$v0`, the `addu` goes into a register of its own, and `p = pa +
  0x2584` stays below the `VecAddTo` call. But `from`'s longer life
  drops it below `strength` and `pd` in global alloc's order, and the
  prologue's registers all move. Dead reassignments after the stores
  (`pa = (u8 *)p;`, or `u8 *pb = pa + 0x2584; pa = pb;`) are 36, as in
  D81: alias analysis loses `pa`'s base.
- **Where the original reads `k`.** Its `lh $s3, 0x4B04($t5)` comes
  between the first spread's first and second `RandomFractions::s_next`
  stores, where ours comes after all three. Written out in the body with
  `k = ps->m_next;` right after the first value, the load is the
  original's (16; 26 with the chain pinned to `$v0`, the rest of the
  spread then matching up to the chain). After the second or third
  value it is the same code as now (10).
- **Why the timer's load is in the way.** In every variant sched1 puts
  `gTimerFrameMs`'s load and `dt`'s chain before `k * 96`'s, by
  priority. Moving `dt` in the source (before or after the spread, after
  `k`, after `pa`) only changes the loop's hoisted constants (37-39).
  The original has the chain in `$v0` and the timer loaded into `$v0`
  after it. So in its sched1 order the chain and its `addu` came before
  the timer's load. With the chain pinned to `$v0` (D81's 35), sched1
  sinks the `addu` to just before the call, `$v0` stays live across
  the timer's load, and the timer takes `$v1`.

Left: a shape that gives `pa` its own register without a second life
(or a chain that lives past the sum), and sched1 placing the chain
before the timer's load.

## Group D87: `Particles::Emit` (10 aligned, unchanged)

The permuter on the parked C, about 45 minutes at `-j4`, base score 585.
Nothing better was found.

- With PERM macros around #1174's spots (`PERM_LINESWAP` over `dt`, the
  first spread, k's read and `pa`'s sum; `PERM_GENERAL` on `dt`'s
  chain, k's read, the sum's operand order and the `+ 0x2584`;
  `PERM_RANDOMIZE` over the inner loop's body), 16 minutes: best 550, k
  read and the sum made before `dt` and the spread (group D81's "k read
  before the spread", 16 aligned).
- Plain randomization over the whole function, 30 minutes: best 565,
  `p->m_28` stored before `m_def` (D81: 16).
- By hand, group D87's chunk_57 idea (one variable shared by two
  blocks): `pa` as an `int` shared with the ramp block's `b` or `m`:
  93-96 aligned, 344 built. `pa` as an `int` alone gives the same code
  (10).

## Group D94: `Particles::Emit` (10 to 8 aligned)

Still parked, 336 instructions (11 off by position).

- **The second sum's tail.** The original loads `q.vx` (`lw $t1,
  0x70($sp)`) and `d->m_02` (`lhu $v0`) before `addiu $s1, $s1,
  0x2584` and the first store; ours added and stored `m_def` first. In
  sched1, `m_02`'s load depends on the store to `p->m_def`: `p`'s base
  is unknown to alias analysis (`pa = k * 96 + ps`: GCC 2.95's
  `find_base_value` gives a `PLUS` of a register and the parameter's
  `ADDRESS` no base), so a field load through `d` can't pass it. `q`'s
  loads (a stack local) don't depend on it.
- **Both read into locals first** (`int qx = q.vx; u16 m02 = d->m_02;`
  before `pa += 0x2584`, `p->m_28 = m02`, and `VecCopyPX06(&p->m_pos,
  qx, &q)`, VecCopyP06 with the first word passed in): the block is the
  original's (10 to 8). `m02` first, then `qx`: 16 (`m02` takes `$a3`);
  `short m02`: 9 (`lh`); `m02` alone (no `qx`): 16; the stores written
  out instead of through the inline: 18-25, 335 built.
- Tried on the new base for `k * 96`'s register, none better: `p =
  (Particle *)(pa + 0x2584)` (44: CSE folds the 0x2584 into the
  offsets), with `KEEP_LIVE(pa)` at the loop's end (64), `KEEP_LIVE(pa)`
  alone (35), `p` set twice (32), the chain behind `KEEP_LIVE(m)` (40).
  The parameter
  copies of #1184 (`ps`, `to`, `from`, `vel`: `Particles *ps = ps0;`
  and the like): the same code (10, on the old base).

Left: the `k * 96` chain tied to `pa`'s `$s1` (group D81b), and the
timer's load above it.

## Group D95: `Particles::Emit` (8 aligned, unchanged)

Notes only. What sched1 and local alloc do with the `k * 96` chain and
the timer.

- **sched1's order** (`-fsched-verbose=5`, the loop's first block). The
  chain (`sll`, `addu`, `sll`, `addu` into `pa`) and `dt`'s chain (the
  timer's `lw` to the `subu`) are all births (`7f000001`): each sinks to
  just above the `VecAddTo` call that ends `VecAddCopy06`. When both are
  ready, the later insn in the source goes lower, so the chain (written
  after `dt`) is placed below the timer's load. In the original the
  chain comes first.
- **`dt` written after `pa`'s sum** puts the timer's load below the chain
  in sched1. It reads 36: loop now hoists the table's `la` before the
  divisor's constant (`$s4`/`$s6` swap), and the chain is still in `$s1`,
  so sched2 raises the timer's load above it again.
- **Why the chain is in `$s1`.** `combine_regs` (local-alloc.c) ties the
  chain's last temporary to `pa` whenever `pa` is a local candidate:
  `reg_qty` -2, meaning one block and one death. It doesn't tie when
  `pa` lives in more than one block or dies more than once
  (`reg_qty` -1), when `pa` already has a quantity (it was set earlier
  in the block), or when `pa` is a hard register. A hard register only
  passes its register on as a suggestion: `register u8 *pa asm("$17")`
  computes the chain in `$s1` as well, and `p` becomes a copy (50).
- **`pa` with a second life it really uses** (`pa = (u8 *)d->m_34;
  p->m_5C = (int)pa;`, or the life's `d->m_life[0]` through `pa`). `pa`
  is then global. The chain is computed in `$v0` and the `addu` goes
  into a register of its own, as in the original. But global alloc
  orders them `d` `$s1`, `k` `$s2`, `pa` `$s3`, where the original has
  `pa` `$s1`, `d` `$s2`, `k` `$s3`. And because `pa` is set twice, `p`
  loses its base: `q`'s words are loaded again for `w`'s copy. 109-123.
  With `dt` after the sum as well: 113, and the timer still loads
  above the chain (in `$v1`).
- **Lives that change nothing.** Combine folds a second life used only
  once (`pa = (u8 *)(0x40000 / p->m_life); p->m_fade = (int)pa;`) back
  into its store, so `pa` stays set once and the chain stays tied. A
  dead `pa = (u8 *)ps;` or `pa = 0;` at function scope, before the
  outer `do` or the inner `for`, is deleted. Both read 37 (`q`'s words
  reloaded), and `pa` at function scope alone is the same code (8).

The original has `pa` in `$s1` ahead of the globals `d` and `k`, with
`dt` (local) in `$s0`, so its `pa` was most likely local alloc's, which
runs first. Then the tie failed because `pa` already had a quantity, or
because the chain's last temporary wasn't a local candidate. A shape
with either, at no instruction cost, isn't found yet.

## Group D99: `Particles::Emit` (8 aligned, unchanged)

Tries, nothing kept. Each one keeps the chain's last temporary out of
`pa`'s quantity (#1194's lever for a sum tied to the operand that dies
in it).

- **`KEEP_LIVE` on the chain's value** (`int t96 = k * 96; pa = (u8
  *)(t96 + (int)ps); KEEP_LIVE(t96);`): the tie is gone. The chain is
  computed in `$v0` and the `addu` goes into `$s1` (`pa`), as in the
  original. But the asm is a barrier, so the spread's tail (`mflo`, the
  `sra`s) and the timer's load stay above the chain. And the spread's
  counter moves from `$t0` to `$v1`, and `k`'s `sra` from `$v1` to
  `$t0`: 40 aligned. `KEEP_LIVE(pa)`, `KEEP_LIVE(k)` or `KEEP_LIVE_G(pa)`
  right after the sum also read 40, and `KEEP_LIVE(ps)` reads 60. With
  `KEEP_LIVE(t96)` after `VecAddCopy06`, `t96` lives across the call
  (339 built, 100).
- **The chain's value pinned** (`register int t96 asm("$2") = k * 96;`):
  the chain is in `$v0` and the `addu` in `$s1`, with no barrier. But
  the timer's load then takes `$v1`, above the chain, and the spread's
  counter and `k`'s `sra` swap `$t0`/`$v1` as above: 33 aligned. Pinned
  to `$v1` or `$a0`: 31-34. With `k * 3` pinned instead, 34. With `dt`
  moved after the sum, before `k`'s read or before the sum, 35 (the
  loop's `la`/divisor constant swap of group D95 again). With `dt` after
  `VecAddCopy06`, 140.
- **The sum's operands swapped** (`(int)ps + k * 96`, or `(u8 *)ps + k *
  96`): the same 8 aligned. The commuted operand is tied too, and the
  `addu` reads `$t5, $s1` the other way round.

So breaking the tie alone is not enough. Whenever the chain has a
quantity of its own, the spread's counter takes `$v1`, where the
original has it in `$t0`. In the original, `k`'s load and the chain sit
inside the spread's tail (between its `sh`s). So the lives that local
alloc sees there are not ours.

The plain forms (#1199's lead), each workaround removed alone from the
parked C: without `KEEP_LIVE(strength)` 14 aligned, without the clamp's
`OPAQUE` 33, the clamp as a `?:` in `n`'s product 16 (333 built), the
abs as `strength < 0 ? -strength : strength` 16, the copy's `x`
unpinned 15, the spread's third value unpinned 21, `qx`/`m02` read at
their stores 10, `a` unpinned 16, and `p = &ps->m_items[k]` in place of
`pa` 129 (337 built). Every one reads worse, so each still earns its
place.

## Group D102: `Particles::Emit` (8 aligned to a match)

Three changes together; each alone leaves it parked. The sched1 dumps
(`-fsched-verbose=5`) and `tools/localalloc_trace.py` showed why.

- **`k` read before the spread.** Read after the first value (#1174's
  lead from the original's `lh`, between the first and second
  `RandomFractions::s_next` stores), the load depends on the first store:
  egcs 1.1.2's `true_dependence` keeps a field load through a pointer
  after a plain global's store (`flag_structure_noalias` is off), so the
  load and `k * 96` get priority 2 and 3. Read before the spread, the
  load only has an anti-dependence on the stores, and `anti_dependence`
  lets a varying struct reference pass a fixed scalar one, so neither
  waits for them. sched2 then puts the `lh` between the stores, as the
  original. Read after the whole spread: 35 aligned.
- **`p` set twice, no `pa`.** `p = (Particle *)(k * 96 + (int)ps);`
  before the call and `p = (Particle *)((u8 *)p + 0x2584);` after the
  second sum. Set once, the sum is a birth: sched1 sinks it to just
  above the call, below the timer's load, so `k * 96`'s `$v0` overlaps
  the timer's life and the timer takes another register. Set twice it
  keeps its own priority; with the other two changes it is placed above
  two stores and the timer's load, and the chain is no longer tied to
  `$s1`. The in-place add stays below the call. `p = (Particle *)((u8
  *)ps + k * 96)` is 1 off and `p = &ps->m_items[k]` 61.
- **`VecAddTo` called as `void` in `VecAddCopy06`** (`VecAddToV`, an
  asm-label alias, group D78b's lever). dt's sign (`sra 31`) dies in the
  call's delay slot; local alloc stretches its life an insn past its end,
  and the call's unused `$v0` result blocked `$v0` there, so the timer
  took `$t0`. As `void`: the original's `$v0`. Without it: 70 aligned.

With these the first spread's two pins (`Spread06A`'s third value in
`$a3`, and a scale pin tried on the way) are not needed: both spreads go
through the plain `Spread06`. The rest stay: without `KEEP_LIVE(strength)`
6 off, without the clamp's `OPAQUE` 25, the copy's `x` unpinned 7, `a`
unpinned 8, `qx`/`m02` at their stores 3.
