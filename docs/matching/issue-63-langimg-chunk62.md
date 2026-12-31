# The game's chunk_62: a tree of nodes, animation channels and a solver (#63)

Code around chunk_64's animations (`Anim62`, its channels of 0x80 bytes)
and a tree of nodes (`Node62`, a child at 0 and a sibling at 8):
- a node's position through its owner's matrix (or its own matrix's
  translation), then its child's and its sibling's (`AnimChannel::TreePositions`,
  recursive);
- a node's position moved towards a point through its velocity at 0x48,
  which takes half of what's left each call (`AnimChannel::EaseOffset`);
- an animation given a model: each channel its part, and a value at 0x10
  (the part's, when it's in the scratchpad's range 0x1F80xxxx, or the next
  of the animation's slots of 0x20 bytes), then chunk_64's
  `Anim::LinkParents` and a pair from `gAnimDrawByKind` by the model's value at
  0x0A (`Anim::SetModel`);
- the channels' angles (and, with flag 0x40, positions) set from chunk_64's
  tables (`Anim::SetPose`, `Anim::SetAnglesListed`, and `Anim::SetPoseListed` and
  `Anim::EasePoseListed`);
- through the GTE: the sum of a vector's squares (`SquaredLength3`, `sqr`),
  a vector's length (`Length3`, through `VecLength`), an
  integer square root (`SqrtRound`, from the GTE's leading-zero
  count).

One file, `src/langimg/chunk_62.cpp`, 0x8008D168-0x8008F368.

13 functions: 8 match, 2 are parked, 3 are still asm (at first; the passes below match more, and group 5r parks `Anim::DrawKind0`).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals; `-fmove-all-movables` since group 5's wave 7 (`AnimChannel::IkTurnTwoBones`).

## Notes

- **GTE functions with macros.** splat marks `SquaredLength3` and
  `SqrtRound` hand-written (they hold `mtc2`, `mfc2` and a `sqr`), but
  `SquaredLength3` is C: three `GTE_MTC2`s, `GTE_SQR0()` (the `sqr` and its
  two `nop`s), and the three `GTE_MFC2`s with the first sum between the
  second and the third (`a += b;`), as the original's `addu`. `GTE_SQR0`
  and `GTE_LZC` (the leading-zero count's `mtc2`, two `nop`s, `mfc2`) are
  new in `include/gte.h`.
- **Add into the locals, then store.** `AnimChannel::TreePositions` adds the node's
  offset to a vector into a local: `x += b->vx; ...; t.vx = x; ...`
  matched, with the three loads first (`int x = v->vx; ...`); `t.vx = x +
  b->vx` kept other registers.
- **A vector set through an inline function.** `Length3` stores its
  arguments to a local vector, the first two at the stack's offsets and the
  last through the vector's address: `SetVec62(&v, x, y, z)`.
- **An unsigned word for a high half's test.** `Anim::SetModel` tests a
  part's word for `0x1F80` in its high half with `srl`: the field is a
  `u32`.
- **The vector copies of chunk_31 and chunk_41** (all three loads first,
  the first store at the field's offset, the others through its address)
  gave `AnimChannel::TreePositions`'s other branch (`VecCopyL62`).
- **Parked.**
  - `Anim::SetPose` (the channels' angles and positions from a table): the
    original loads the two counts with `lbu` and takes their minimum on
    the values shifted left by 24 (a byte minimum); GCC loads them with
    `lb`. It also extracts the three packed coordinates before storing
    them (54 off; 41 after the follow-up below).
  - `Anim::SetAnglesListed` (the angles of the channels listed, positions
    cleared): the entry's pointer in `$a0` where the original has `$v0`,
    which also changes the order the three coordinates are extracted in
    (14 off). The default entry cleared first and the count read last (a
    permuter's find) took it from 69. Matched in the follow-up below.
  - `SqrtRound` (the square root): the original keeps its argument in
    `$a0` (returned as is below 2); GCC moves it to `$t0` first (one
    instruction more, 45 off).
- **Still asm.** `AnimChannel::IkTurnTwoBones` (457 instructions) and `Anim::DrawKind0`
  (792) are GTE code with `$t9`, marked hand-written; `AnimChannel::IkSolveTwoBones`
  (361) spills to the stack and uses `$fp`; `Anim::EasePoseListed` (123) is more
  of the table loops, not tried (`Anim::SetPoseListed` matched in the follow-up
  below).

## The functions

| Function | State | Notes |
|---|---|---|
| `AnimChannel::TreePositions` | matches | a node's position, then its child's and its sibling's |
| `SquaredLength3` | matches | a vector's squares summed (GTE `sqr`) |
| `Length3` | matches | a vector's length |
| `AnimChannel::IkSolveTwoBones` | matches | the two-bone solver (Group 4 pass) |
| `AnimChannel::IkTurnTwoBones` | matched | the bone and the next turned to their solved directions (a quaternion's matrix through the GTE) |
| `SqrtRound` | matches | a square root (Group 5, wave 4j) |
| `AnimChannel::EaseOffset` | matches | a node eased towards a point |
| `Anim::SetPose` | matches | the channels from a table (Group 5, wave 4j, continued) |
| `Anim::SetPoseListed` | matches | the channels listed, angles and positions |
| `Anim::SetAnglesListed` | matches | the channels listed, positions cleared |
| `Anim::EasePoseListed` | matches | the channels listed, eased where flagged |
| `Anim::SetModel` | matches | an animation given a model |
| `Anim::DrawKind0` | matches | the animation drawn unlit (group D97) |

## Group C follow-up

- `Anim::SetPoseListed` (new) and `Anim::SetAnglesListed` (parked before): the channels
  listed in `ids` get their angles from the table's 4-byte entries (and,
  with flag 0x40, their positions from its 8-byte entries; `Anim::SetAnglesListed`
  clears them). Two things matched them: the packed coordinates read into
  locals in the order y, z, x before the three stores (`y = q.m_y; z =
  q.m_z; x = q.m_x;`), which gave the original's extraction order, and
  the entry's selection as an `if` / `else if` / `else` chain (`direct`,
  then the id test, then the default), which put the entry's pointer in
  `$v0` as the original's. In `Anim::SetPoseListed` the next id is read after
  the table's pointers (`next = *ids++;` last), the default entries are
  cleared first, and the 8-byte entry's three values go through locals.
- `Anim::SetPose` (still parked) came from 54 to 41 off: the counts'
  minimum is taken on the values shifted left by 24 (`int a = o->m_00 <<
  24; ... (a < b ? a : b) >> 24`), and the coordinates are read y, z, x.

## The `$fp` pass

`Anim::EasePoseListed` matches: `Anim::SetPoseListed`'s channels listed, those with
flag 0x40 and the table's flag 4 eased (`AnimChannel::EaseOffset`) before their
position is set. What it took: the channel pointer read first, the two
defaults zeroed before the counters (their bitfield masks are built
early), the test written `next == i` for the original's operand order,
and the flag byte read into an `int` before the 0x40 test (the original's
signed load, early).

## Group 4: the two-bone solver

`AnimChannel::IkSolveTwoBones` matches. Called by chunk_40 on a channel (`Bone62`, its
next at 8, position at 0x54, offset at 0x60, length at 0x70) with `k = 8`:
the end of the chain (the next's next) is held where it is and the middle
joint placed so the two bones keep their lengths. All in `1 << (12 - k)`
units: the distance to the end through `SquaredLength3` and
`SqrtRound`, the direction normalised to 12 bits. When the bones can't
reach (`sum < d`, or `sum - 50 < d` while flag 0x100 says they were
already stretched) both are laid out straight towards it; otherwise the
distance along the line (`(l0² - l1² + d²) / 2d`) and the height
(`sqrt(l0² - a²)`, signed) place the joint, the bend's side from two cross
products with the joint's old position. What it took:

- every step as its own statement (`dx <<= s; dx -= bx;`, `rx *= h; rx
  >>= 12; rx += px;`): each written as one expression moved the
  registers, by 6 to 320 instructions per site;
- `l0 * l0` in one local used twice (the original keeps it in `$a2`);
- the spilled locals declared in the order of their stack slots, the
  height last;
- `sum - 50` computed before the test, for the first branch's delay slot.

`AnimChannel::IkTurnTwoBones` (457 instructions, the bones' matrices from the solved
positions through the GTE) is still asm: it reloads its eleven spilled
values through `$t8` and `$t9`, and its loop counter lives on the stack.


## Group 5, wave 7

`AnimChannel::IkTurnTwoBones` written and parked at 116 off of 456, the same length and
shape as the original's. For each of the two bones it normalises the
current and the wanted direction (`SquaredLength3`, `SqrtRound`, a
local macro `NORM62`), takes the arc cosine of their dot product from the
table at `gAcosTable` and the cross product's length (`Length3`),
builds the half-angle quaternion, squares it with the GTE's `sqr` (sf=1,
no `nop`s before it), loads the rotation matrix from it and rotates the
bone's matrix by it column by column (`mvmva` with `nop`s only before the
first). What it took:

- The chunk built with `-fmove-all-movables` (every other function of it
  compiles the same): the original hoists the bound `0x3FFFF` (kept in a
  stack slot), the tables' addresses and `-0x40000` out of the loop, and,
  with no register left for them, reloads them at their uses through
  `$t8` and `$t9`. Without it GCC loads them in the loop and has `$t7` to
  spare, so it reloads every spilled value through `$t7` and `$t8` (252
  to 130).
- The spilled locals in their slots' order: the next bone, the position,
  the base (shifted), the counter. The next bone's child read first (`g =
  c->m_08;`, 292 to 252).
- The normalisations' divisor one function-level variable (`d_`), 128 to
  116.
- Each vector's steps as statements, the loaded vector shifted in place
  and the temporary reused (`vx = o->m_1C.vx; ... vx <<= s; ... ax = bx
  - vx;`), as `AnimChannel::IkSolveTwoBones`'s.
- The sine and cosine read by byte offset (`h = (t * 2) & 0x3FFC;
  *(short *)((u8 *)rcossin_tbl + h + 2)`): the original adds the offset to
  `D_800BF3A2` and `rcossin_tbl` separately. As `[h][1]` GCC shares one
  base, as `[h * 2 + 1]` it shifts again.
- The dot product summed into its variable, then `dot >>= 12`; the
  cosine read into the same variable.
- Each column's two words in one `asm` (`GTE_SET_V1`, `GTE_SET_V2`, like
  gte.h's `GTE_SET_V0`), the third as `(int)`: as a `short` GCC loads it
  with `lhu`, and as two `asm`s the third load waits for the first move.

- The first column's third word read into `m00`, dead by then (a
  permuter's find, 329 to 292 before the flag; still 93 better with it).

Left: the matrix part's temporaries (the original keeps `m[0][2]` in
`$s0`, the cross product's z, dead by then); the sine table's address,
which the original sets in `$s4` before the divisions by the length and
GCC after them; and the order of each normalisation's arguments (the
original moves the first into `$a0` before computing the third).

## Group 5, wave 7, continued

`AnimChannel::IkTurnTwoBones` from 116 to 73 off:

- `NORM62` a plain block, not a `do { } while (0)` (its loop note moved
  the arguments' moves; a permuter's find): 116 to 101.
- Three of the matrix entries in two steps (`m02 = xz + wy; m02 *= 2;`,
  the same for `m01` and `m12`; a greedy `tools/sweep.py split`): 101 to
  85.
- The sine table's address in a local set before the cosine's read
  (`tab = (u8 *)rcossin_tbl;`, then `*(short *)(tab + h)` after the
  divisions; a permuter's find): the original's `$s4`, 85 to 73.

Left: the matrix part's temporaries. Reusing dead variables for two of the
entries (`m12` as `xx`, `m00` as `dot`) takes it to 64; not kept, as
nothing but the count points at it.

## Group 5, wave 4j

`SqrtRound` matched: `v <<= 2` before the `if (rem >= t)` in the loop,
not after it (the original has it in that branch's delay slot). After the
`if`, GCC copied the argument to `$t0` and every register was off (45 of
45).

`Anim::SetPose` (40 off), tried and not kept: the original's copy of the
entry's position reads `v.vy` and `v.vz` back from the registers just
stored and only `v.vx` from the stack, then stores y, z, x through the
channel's `m_28` address in a register. An inline copy through pointers
(`d->vy = s->vy; d->vz = s->vz; d->vx = s->vx;`, loads first) gives the
three stores and the address register, but reads `v.vx` after the stores
(43).

## Group 5, wave 4j, continued

`Anim::SetPose` matched (40 off): the two channel addresses through
identity inlines (`Ang62(&o->m_08[i].m_14)`, `Pos62(&o->m_08[i].m_28)`; a
permuter's find for the first), so each stays in a register for its stores
with offsets 0, 2, 4 (32 off with the first alone); and the position read
whole through a pointer to it (`sv = &v; vx = sv->vx; vy = sv->vy; vz =
sv->vz;`) before the stores in the order y, z, x. Only then does `v.vx`
come from the stack and `v.vy`, `v.vz` from the registers just stored, as
the original's. Without the pointer, or with either inline left out, it
stayed 15 to 28 off.

## Group 5q: compiled, not hand-written

- `Anim::DrawKind0` (792 instructions) is GCC output: its prologue saves
  `$ra`, `$fp`, `$s7` down to `$s0` in GCC's order and spills `$a0` to
  its home slot, the epilogue is GCC's, and its two `sub`s (which splat
  marks hand-written) are `MULSHIFT`'s (`ori $x, $zero, 0x20; sub`). The
  GTE moves are `asm`s. Still asm for its size.

## Group 5r: `Anim::DrawKind0` written and parked

The unlit form of chunk_63's `Anim::DrawKind1Lit` (its shadow `Anim::DrawKind1`),
written from scratch with the same helpers (`Mul62`, `Tr62`, `SPLIT62` as a
statement expression; chunk_63's write-up and the techniques' "The big
drawing functions" have them):

- the Z scale factors saved, the matrix (the camera's at 0x40 by default)
  as the light matrix and the background colour; the model's origin
  projected through the first channel's matrix (in the model's order at
  0x24) for its depth and new Z scale factors from its size; an ordering
  table of 512 entries cleared in the packet buffer and linked into the
  main one;
- for each channel (from the first, `(s8)a->m_00` of them): its matrix
  times the light matrix as the rotation, its translation in two halves;
  its part's faces (`Face62`, 0x1C bytes: the point offsets in the low and
  high halves of two words, 0xFFFF for a triangle's fourth) projected with
  `rtpt` from the model's points (0x14) and the points the flags
  0x40000-0x200000 name kept in the model's projected points (0x0C), then
  POLY_FT3/FT4 packets culled by the flags (0x7E038000) and `nclip`, at
  the average depth plus a bias, dropped (but counted) when the depth's
  flags (0x12) or bit 9 are set, clamped to the main table's length less
  six; then the part's other points (0x18: threes in the low byte, ones in
  the high) projected into the projected points;
- the model's own faces (0x40 of them, at 0x4C) drawn from the projected
  points in the same way; the count at 0x36.

Parked at 795 instructions (791), the frame 8 bytes smaller, 367 differ
aligned: the original spills the channel pointer (0x50) and reads it back
for its part's fields, and schedules the loads at the top otherwise. `Anim62`,
`Model62` and `Part62` grew the fields it reads (the other functions match
as before).

## Group 5s: `Anim::DrawKind0`'s registers, read

Still 367 aligned; what the dumps show. The original's frame has the
channel pointer in an 8-aligned slot (0x50, a gap at 0x4C and 0x54): reload
took its register (`$t9`) and `$s7` as spill registers, kicking out the
channel pointer and the constant 0x200000 (rebuilt per use), while
0xC0000000 keeps `$fp`. Its saved registers are `$s2` the depth clamp then
the hoisted `len - 5`, `$s3` the projected points, `$s4` the channel count,
`$s5` the points, `$s6` the ordering table's length, and the face count
sits in `$t8` all along. Here the count has 12 weighted references to the
channel pointer's 10 over a shorter range and comes after it, the channel
count (8) is on the stack, and reload spills the two constants' `$s5` and
`$s6` instead (the frame 8 bytes short). Two `do { } while (0)`s around the
face loop's `cnt++` put the count in `$t8` and the channel pointer in `$t9`
(356); one around the loop's `nch--` gave 335 but the count still doesn't
reach `$s4`; neither kept, the natural shape not found.

## Group 5t: chunk_63's shapes tried here

- The original copies the scale (`addu $t2, $a1, $zero` before `sra $v0,
  $t2, 8`) as chunk_63's two do; `sc = 0x1000 << sh;` at the top and
  `scale = sc;` there gives the copy (367 to 370 aligned).
- The original computes the first channel's address for `GTE_SET_RT_V`
  at the top (`lb $a3, 0($t9)`, `sll`, `addu $a3, $a3, $s7` among the
  model's loads). With that too (`c0 = &chans[*order];` after `chans`,
  `GTE_SET_RT_V((MATRIX *)c0->m_10)`) the function is 791 instructions,
  the original's count, but 375 aligned: reload still spills through `$s5`
  and `$s6` where the original uses `$s7` and `$t9` (the frame stays 8
  bytes short). Neither kept; both are worth combining with whatever fixes
  the spill registers.

## Group 5t: `AnimChannel::IkTurnTwoBones`'s rotation

73 to 71 off (71 to 64 aligned). The three columns rotated through the
matrix (`mvmva` with each column as a vector) load, for each, the high
half (`lh 0x6`), z (`lh 0xC`) and then the low half (`lhu 0x0`), into
`$v1`, `$a0`, `$v0`, and the `mfc2`s of the previous column come back in
the same three registers. Three variables reused for every column (`a`
the high half, `e` z, `b` the low half, `GTE_SET_V1(b | (a << 16), e)`),
and the results into them again (`GTE_MFC2(b, 9); GTE_MFC2(a, 10);
GTE_MFC2(e, 11)`) give that order and the four-opcode shape; before, `m00
= m->m[2][0]` and the inline expressions loaded z first. Left there: the
high and low halves take `$v0`/`$v1` the other way round (the declaration
order, `b = b | (a << 16)` in the low half's variable, and the results'
variables swapped back for the last column are all worse).

## Group 5v

`AnimChannel::IkTurnTwoBones` from 64 aligned to 52 (71 to 55 off). The quaternion's
matrix entries: the diagonal first (`m22`, `m11`, `m00`, 54), then the
off-diagonal ones with `m01`, `m10`, `m20`, `m21` as one expression each
(`m01 = (xy - wz) * 2;`) and `m02`, `m12` split (`m02 = xz + wy; m02 *=
2;`), 52 (a sweep of the 720 orders of the six and the forms of each).
That put the rotation's matrix pointer in `$t0`, the original's. Left:
the original computes `m00` first, then `m01`, `m10`, `m11`, with `xy`
in `$a3` and `xx`/`yy`/`zz` in `$t3`/`$t4`/`$a0`; ours does the
diagonal first. The source order the original's schedule suggests (the
draft's) is 64.

- Greedy `tools/sweep.py` passes: `AnimChannel::IkTurnTwoBones` 52 to 51 (`m00` after
  `m01`); `Anim::DrawKind0` 367 to 268 (the GTE's control words set in
  another order, `scale` and the divisions split, several packet stores in
  `do { } while (0)` or after their neighbours; every swap is between
  independent GTE registers or memory).

## Group 5w

`AnimChannel::IkTurnTwoBones` matches. Three changes, each read off the dump:

- The matrix entries in plain row order, one expression each (`m00`,
  `m01`, `m02`, `m10`, ... `m22`, no splits): 51 to 23 aligned. The
  earlier orders (diagonal first, splits) were sweep optima of a worse
  base; written in row order the scheduler gives the original's.
- The rotation's columns: `a <<= 16;` as its own statement and
  `GTE_SET_Vn(b | a, e)`, so the `or` is `(ior low high)` and its result
  takes the low half's register (`b | (a << 16)` is canonicalized to
  `(ior (ashift a 16) b)`, tied to the shift); the first two columns'
  `mfc2` results then read into `a`, `b` (the third's into `b`, `a`).
- The translation's matrix pointer a block-local `MATRIX *t`, not the
  loop's `m` again (`$a1` as the original's).

## Group 4ac

- `Anim::DrawKind0`'s seven sweep `do { } while (0)`s dropped one at a
  time: each is worse aligned (268 to 268-337; the first, around
  `GTE_CFC2(zsf3, 29)`, keeps 268 but 51 fewer by position, still 795
  built), so they stay. The four extra instructions are spread: the
  channel table's `lb`/`sll`/`addu` reloaded through `$s5`/`$s7` spill
  slots (0x30/0x34) where the original reads `order` once, and the
  `0x50` spill the original makes.

## Group 4ae

- `Anim::DrawKind0` 268 to 256 aligned (790 built for 791), still parked:
  the model's own faces' packet loads as block locals (`{ int e0 =
  f->m_0C; int e1 = f->m_10; u16 e2 = f->m_14; e0 += col; ... }`, #716),
  the quad's second `mfc2` in its own `ms2`, and `z0 = otz + bias;` with
  the clamp on `z0`. The same blocks in the channels' face loop are worse
  (268 to 284). What's left is global alloc's: `a` (live through the
  whole function, priority 286) and the channel count go to the stack
  where the original keeps them in `$s7` and `$s4`, so `$s7` is free and
  reload takes saved registers (`$s5`, `$s7`) for its spills where the
  original's are `$t9`/`$s7`; the points pointer is in `$s4` for `$s5`.

## Group 4aj: Anim::DrawKind1's top block

`Anim::DrawKind0` 256 to 251 aligned, still parked: the lens product in a
variable of its own with the second quotient back in it, the first in
`d`, `s = &sub` after the `ctc2`s, and the division's constant `c` reused
for `gPacketNext`'s load (set twice, so sched1 keeps the load above the
packet table's stores), all as chunk_63's `Anim::DrawKind1` (its group 4aj).
Each alone gives 253-254.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`Anim::DrawKind0`: 251 to 249 aligned, with `a` declared `Anim *const`. Moving `GTE_LWC2(19, 4, vc)` into the triangle's arm gave 247, but the quad's `AVSZ4` reads that register, so it isn't kept.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Anim::DrawKind0`: 85 GTE moves and two `MULSHIFT` `sub`s (0x8008E824,
  0x8008E948), as group 5q found. The frame is GCC's: `$ra` in the top
  slot, then `$fp` and `$s7` down to `$s0`, stored in that order except
  for the registers the scheduler moves up to before their first write.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D22b: `Anim::DrawKind0` (no change, 249 aligned)

Reload's spill registers are `$s5` and `$s7` here, `$s7` and `$t9` in the
original. The original's `$s5` holds the model's `m_14`, and `$t9` holds
no pseudo. Tried:
- the Z scale factors read in the original's order (`cfc2 $29` first,
  with or without the `do`): 252
- the zeroes stored to 27 before 28: 250
- the channel count read after the channels: 249

## Group D59: `Anim::DrawKind0` (249 aligned, no change kept)

`regmap.py` (ours to the original's): `cnt` is in `$fp` for the
original's `$t8`, `len` in `$t9` for `$s6`, and reload's spill registers
are `$s6`/`$s7` for `$t9`/`$s7`. Pins of the original's registers:
`pts` in `$s5` alone 246, `nch` `$s4` 283, `proj` `$s3` 285, `len`
`$s6` 333, `cnt` `$t8` 281, and every pair or more with `pts` 273-325;
a pinned variable keeps its register over its whole scope, so reload
loses it and the spills move. The 3 that `pts` gives isn't worth the
pin; not kept.

## Group D71: `Anim::DrawKind0` (notes, nothing kept, 249 aligned)

Read as chunk_64's `Pose::Blend4` was (group D71 there): reload's choice
of spill registers is what differs. Reload takes the cheapest hard
registers, a free one first: ours leaves `$s5` free (nothing allocated
there), so reload takes it, and `len`, which crosses no call, sits in
`$t9`. The original has the points in `$s5`, so reload takes `$t9`
instead and the pseudo there is moved again (`len` to `$s6`). The root
is then the channel count `nch`, the original's `$s4` (ours is spilled:
8 references over 441 insns, priority 544, under `pts`' 1039, which
takes `$s4`). Loading `nch` (or `pts`, or both) just before the loop
instead of at the top: 270-276, `nch` still spilled. Lead: what raises
`nch` above `pts` (or keeps `pts` off `$s4`); with that, `$s5` would no
longer be free and reload's registers would follow.

## Group D71b: `Anim::DrawKind0` (notes, nothing kept, 249 aligned)

D71's root, `nch` under `pts`, has a plain-C fix: the original's `$s4`
also holds the model's face count for the last loop (`lhu $s4, 0x40($v0)`
and its decrement): the same variable. `nch = mo->m_faceCount; for (;
nch != 0; nch--, f++)` gives `nch` 16 references (priority 1141, over
`pts`' 1039) at no cost: `nch` `$s4`, `pts` `$s5` as the original's. It
reads 284 aligned, as the next root is then exposed: reload's spills.
Ours spills `$s6` and `$s7`, which hold two hoisted constants (0x200000
and 0xC0000000, 8 references each), and `len` stays in `$t9`; the
original spills `$s7` and `$t9` and has `len` in `$s6`, so before reload
its `len` was in `$s6` and the constants in `$s7`/`$t9`: global alloc took
the constants (839, 822) before `len` (921 here), which then found `$t9`
taken. `KEEP_LIVE(nch)` in the loops instead raises `nch` to 13
references (still under `pts`), 272-291. Moving `len`'s load: to the top
it crosses calls and spills (260); next to `s = &sub` 286 (791
instructions, the original's count); after `cnt = 0` 291. Lead: `len`
under the constants, keeping the face count's `nch`.

## Group D71c: `Anim::DrawKind0` (249 to 160 aligned, still parked)

The cascade, one root at a time (`regprio.py`, `regmap.py`):
- D71b's face-count `nch` kept (`nch = mo->m_faceCount`): `nch` `$s4`,
  `pts` `$s5` (284 alone).
- Next root: the channel pointer `c` (10 references, priority 1095)
  ranked above `cnt` (12, 769), so `c` took `$t8` and `cnt` went to the
  stack, with the frame 8 bytes short. In the original `cnt` is `$t8` and
  `c` is spilled to 0x50 (it took `$t9`, then reload spilled `$t9`).
  A `do { } while (0)` around each `cnt++` (one inside each face loop)
  raises `cnt` to 16 references (1368), over `c`: `c` spilled at 0x50,
  `cnt` `$t8`, the frame 0x80 as the original's, and with `len` back at
  its load after `col` it takes `$s6` (D71b's root, gone with this one).
  The GTE control-word reads and writes at the top went back to plain
  order (`cfc2 $29` then `$30`, 27 then 28, `t[0]` before `t[1]`; the
  earlier `do` around `cfc2 $29` dropped): 170.
- Then structure: the original's second point loop (`while (n1)`) never
  steps `v` (it reloads the same point each time; no `addiu` on it), so
  the `v++` is gone. Each of the four clamps works on a copy of `z` (`int
  zc = z; if (zc >= len - 5) zc = len - 6;`): the original's copy in the
  `bnez`'s delay slot. 160, 793 instructions for 791.

Left: the top block's schedule (the original computes `&chans[*order]`
early into `$a3` and reads the depth bias late with `a` reloaded;
`AnimChannel *c0 = &chans[*order]` anywhere before `GTE_SET_RT_V` gives
418 differing but 185 aligned, 788 built), the scale copy the original
makes (`addu $t2, $a1, $zero`), the face loops' address givs (ours
`$t4`-`$t6` one off), and the n-block's `n3--` (the original decrements
right after `v += 3`; moving it there reads 172). Tried and not kept: the
channel loop as a `goto` loop (no loop notes, so every weight changes:
315-391); `len` loaded at other places (263-304).

## Group D71d: `Anim::DrawKind0` (160 to 136 aligned, still parked)

The cascade went on from D71c's leftovers, one root at a time:
- **The first channel's address early.** `c0 = &chans[*order]` right after
  `chans` is loaded, with `GTE_SET_RT_V` reading `c0->m_mat`. The original
  keeps the address in `$a3` and loads `m_mat` late. This gives the
  original's 791 instructions, its spill slots (every `sw`/`lw` on the
  stack at the original's offsets), and 328 differing by position (731
  before). Aligned it reads 171, because the face loop's registers move
  with it. The two `GTE_MTC2(0, ...)` are written in the original's order
  (`$0` then `$1`, 2 fewer).
- **nf under the face loop's givs.** The face loop's count `nf` (13
  weighted references, priority 2438) ranked under its two address givs
  (`p + 0x1C` 5634, `f + 0x14` 2937), so they took `$t4`/`$t5` and nf
  `$t6`; the original has nf in `$t4`, `p + 0x1C` in `$t5`, `f + 0x14` in
  `$t6`. Four `KEEP_LIVE(nf)` at the top of the loop body (3 references
  each) take nf to 25 (6098), over both. Then `ff` (24 references, live 75,
  12800) still ranked over the `p + 0x24` giv (36, 144, 12500), the two
  swapped in `$a2`/`$a3`; `ff = f->m_flags` above `GTE_RTPT()` makes ff live
  longer and puts it under the giv (165).
- **The second flag read.** In both arms the original reads the flag
  register again into `$v1` while `flag` is `$a1`: it is a variable of its
  own (`fz`), 163.
- **The scale copy.** The original shifts into the register that held
  0x1000 (`$a1`) and copies it into `scale` (`$t2`) just before `w`.
  `sh = 0x1000 << sh;` with `scale = sh;` just before `w` gives the copy, and
  with it the top block's `model` `$v1`, `c0` `$a3` and `bias` `$t0` (148).
  Copying from `w`, `d`, `size`, `r`, `k`, `ln` or `z0` reads 154-172.
- **The model faces' depth.** In the last loop the original sums into
  `$v0`, b's register (`addu $v0, $a1, $v0`, then `subu $v0, $v0, $a0`):
  `b = z + b - sub.m_10;` with `b` tested and clamped (138). `b += z; b -=
  sub.m_10;` reads 150.
- The two face loops' `for` steps written `f++, nf--` (`nch` too): 136.

Left: the top block's MULSHIFT constants (0x1199 and 12 in `$t9`/`$s7`
where the original has `$s7`/`$t9`), `d` and the lens one register off; the
channel face loop's `f` (`$v1` for `$t0`), `ms` and `z` (ours `$a0` in both
arms, the original's `$v0`/`$t0` and `$a1`/`$a0`: one variable per arm reads
worse, 178-231); and the model face loop's hoisted constants and its address
order (the original computes the four indices before the three additions;
written so it reads 143). Without the four `KEEP_LIVE`s it reads 144.

After #1152: moving the copy `q = p` above the `p[1]` store, where the
original schedules it (in the `lw $t9`'s delay, before `sw $t9, -0x20`),
reads 137 (792 built) with the store's `do` kept and 199-201 without it.
In the quad arm alone it doesn't change anything (136).

## Group D80: `Anim::DrawKind0` (136 to 107 aligned, still parked)

The top block, one root at a time:
- **The MULSHIFT constants' registers.** Reload hands its two spill
  registers (`$s7`, `$t9`) out in rotation, in sched1's order. The
  original reloads `a` a second time (`lw $t9, 0x80($sp)`) for the depth
  bias after the channels' `lw $s7, 0x8($s7)`, so 0x1199 lands in `$s7`
  and 12 in `$t9`. Ours read the bias while `a` was still in `$s7`: `bias =
  -a->m_depthBias;` then `bias -= 16;` sets `bias` twice, so sched1 doesn't
  raise its `neg` and leaves it, with its load, at the top of the block.
  Negated into a variable of its own set once (`nb = -a->m_depthBias;`,
  then `bias = nb - 16;`), the `neg` is raised and sinks to the block's
  end, its load with it: 130. Moving the bias statement in the source
  changes nothing (sched1 reorders it); a `do { } while (0)` around it
  gets the rotation but costs the schedule (137-142).
- **The shift.** Read into `k` (set again later, a global pseudo) and
  shifted into `sh`, as chunk_63's `Anim::DrawKind1`: 126. A local read into
  a variable of its own takes `$v0` but is raised and sinks (127).
- **The first channel's matrix.** The original loads `c0->m_mat` into
  `$a0` before the two `ctc2`s, so its first `lw` has no nop: `mm =
  (MATRIX *)c0->m_mat;` above `GTE_CTC2(d, 29)` gives 791 built again
  (125). Where the statement sits in the block doesn't matter.
- **d and mm, size and scale.** Local alloc ranks `d`'s quantity (tied to
  `w * 3`, 6 references) over `mm` (2), so `d` takes `$a0` and `mm` `$a1`;
  the original has them the other way round. `d` pinned to `$a1` gives
  `mm` `$a0` (113). Global alloc ranks `scale` (3 references) over `size`
  (2), so they're swapped in `$t1`/`$t2`; `size` pinned to `$t1`: 107.
  `mm` pinned instead of `d` reads 118, `scale` pinned 146.

Left: the shift `k` in `$a2` for the original's `$v0` (its `sllv` after
the channel's address), `s = &sub;`'s `addiu` one slot late (with
`KEEP_LIVE(s)`, 106-107), the packet-table constants' order before
`ClearOTagR`, and the face loops as D71d left them. Moving `ff =
f->m_flags` back below `GTE_RTPT()`, where the original loads it, swaps
it with the `p + 0x24` giv again (189).

## Group D80b: `Anim::DrawKind0` (107 to 104 aligned, still parked)

- **The shift.** The original loads the shift into `$v0` and shifts the
  0x1000 in `$a1` right after the load, before the first channel's
  address. D80's `k` (a global pseudo) got `$a2` and shifted late. The
  shift is now a block local (`ks`, `$v0`), and `sh` is set to 0x1000
  and then shifted by it (`sh = 0x1000; sh <<= ks;`), which puts the
  result in the constant's register. `sh` is pinned to `$a1` (its life
  ends before `d`'s, pinned there too): 105. `sh = model->m_shift; sh =
  0x1000 << sh;` gives the original's order with the registers swapped
  (112). The shift into `ks` and `0x1000 << ks` puts the constant in a
  register of its own (108).
- **The mask test.** `fl` declared `int` (it was `u16`) gives the
  original's operand order, `and $v0, $a0, $v1`: 104.
- Tried, no change or worse:
  - `s = &sub;` moved to each of five places in the top block, where the
    original's `addiu $s1, $sp, 0x10` is: 124-125, as `scale` and `mm`
    move. With `scale` or `mm` pinned too, 121-130.
  - The packet table's stores, or `ClearOTagR(s->m_00, 0x200)`: no
    change (sched1 puts the 0x200 first either way).
  - `c0` written `*order + chans` or `&(*order)[chans]`: no change (the
    original's `addu $a3, $a3, $s7`).
  - The triangle arm's `q = p` moved before the `mfc2`, or with its `do`
    dropped: 105-167.

## Group D80c: `Anim::DrawKind0` (104 to 102 aligned, still parked)

- **`s = &sub;`'s `addiu`.** The original sets it right after `d`'s
  quotient (`mflo $a1`), then the bias's `addiu $t0, $t0, -0x10`, then
  `ln`'s shift and division. Written there, sched1 still moves it, and
  wherever it lands local alloc moves `ln` and `mm` (D80b's 121-125).
  `s = &sub; bias = nb - 16;` right after `d = ...`, then a
  `DELAY_SLOT_BARRIER()` before `ln = ln / (w * 4)`, keeps both in the
  original's place; local alloc then gives `ln` `$a0` and `mm` `$a2`, and
  `ln` pinned to `$v1` gives the original's `$v1`/`$a0` (103). With `mm`
  pinned to `$a0` instead, 792 built (126); with the barrier between
  `s` and the bias, the bias and the shift swap (104).
- **The first channel's address.** As an integer sum with the scaled
  index first, `c0 = (AnimChannel *)((*order << 7) + (u32)chans);`: the
  original's `addu $a3, $a3, $s7` (102; alone, 103). `&chans[*order]`,
  `*order + chans`, a byte-pointer sum either way round, or the index in
  a local all add `chans` first.
- **The packet table's 0x200.** The original loads `ClearOTagR`'s 0x200
  into `$a1` after the `gPacketNext` load, the 0x100 and 0x80 first.
  Not moved by: the two stores after `s->m_00 = c`, after `gPacketNext`'s
  update or before `near` (no change), stored `m_0C` first (106), the
  count in a block local (no change), `ClearOTagR` before the
  `gPacketNext` update (792 built).
- Left: the 0x200, the channel face loop's temporaries (`ms`, `z`, `f`)
  and the model face loop's hoisted constants and address order, as D80b.

## Group D80c: the frames of the parked functions (read only)

With `cc1plus -g` (each local's `.def`/`.val`, the frame added) and every
`$sp` offset counted on both sides of `tools/try_func.py -v` (loads,
stores and `addiu $x, $sp, off`), the frames of chunk_63's
`Anim::DrawKind1`, chunk_27's `CModuleMenu::Start`, chunk_28's
`RaceSlots::Load`, chunk_57's `TrickMsg::Place` (no frame) and `CModuleMr3::ProgressGaugeDraw`,
and of `Anim::DrawKind0` and chunk_43's `MotoAi::Ground`, are the original's:
the same frame size and every offset accessed the same number of times.
None of them is off by a slot, so the frame isn't a lever for any of
them.

## Group D88: `Anim::DrawKind0` (notes, nothing kept, 102 aligned)

Re-measured on main after #1177 (the MULSHIFT header unchanged): 102.

- **Why the 0x200 goes first.** In `-fsched-verbose=5` the 0x200's set
  (`$a1`, insn 382) has priority 1, and each time it ties with a load,
  the load wins ("greater potential hazard"). So it is placed above the
  0x100, the 0x80 and `gPacketNext`'s load. In the build without pins it
  is printed `(7f000001)`, the top priority sched.c's `birthing_insn_p`
  gives a set of a register that is set once in the whole function
  (`REG_N_SETS == 1`), and it comes out in the original's place. The `d`
  and `sh` pins (D80, D80b) are more sets of `$a1`, so the boost is lost.
  Which pins were dropped, and the 0x200:
  - all four (`ln`, `d`, `size`, `sh`): the original's place, 142
    aligned;
  - `d` and `sh`: the original's place, 138 (792 built: the top block's
    registers move back, the 0x1000 in `$a3`);
  - `d` alone (133) or `sh` alone (108): still first;
  - `ln` or `size` or both: still first (108-125).
  So the 0x200 needs `d` and `sh` in `$a1` without a pin there. Tried
  without the two pins: `mm` pinned to `$a0` (136, 793 built; with `ln`
  free too, 136, 792); `KEEP_LIVE(mm)` once or twice, before or after
  `GTE_SET_RT_V` (no change, 138).
- **The triangle arm.** Its schedule from the `nclip` is off as a block.
  The original copies `q = p` right after the `nclip` and stores `p[1]`
  from `$t9` with no reload there. It keeps `ms` in `$v0`, `z` in `$a1` and
  the second flag in `$v1`, and loads `f->m_uv1Page` and `m_uv23` before
  the `mfc2` of `z`. Not tried further.


## Group D89: `Anim::DrawKind0` (102 to 100 aligned, still parked)

The top block now matches the original to its last instruction, the
packet table's 0x200 included, with `ln`, `d` and `sh` no longer pinned
(D88: their pins on `$a1` cost the 0x200 its scheduler boost). With the
three pins dropped the build read 139; `tools/localalloc_trace.py` then
showed where each value went wrong:

- **`ln`** took `$a0`: local alloc tries its life stretched by an insn
  each way first, and the stretch reached `GTE_SET_RT_V`'s clobber of
  `$v1` right after `GTE_CTC2(ln, 30)`. A `DELAY_SLOT_BARRIER()` between
  the two keeps the clobber out of it, and `ln` takes `$v1` (120). That
  also lets `d` tie to `w * 3` again, as in the original (both `$a1`):
  with `ln` pinned, the division's first operand was a hard register,
  which gave `d` a quantity of its own before the tie could be made.
- **`d`** (tied with `w * 3` and `w << 1`, 7 references over 18 insns)
  outranked `mm` (2 over 6) and took `$a0`, `mm` `$a1`, and `l` and `sh`
  were swapped in `$a1`/`$a2` with them. Two `KEEP_LIVE(mm)` right after
  `mm`'s load rank `mm` first: `mm` `$a0`, `d` `$a1`, `l` `$a2`, `sh`
  `$a1` (100). One `KEEP_LIVE` is not enough (120); after or just before
  `GTE_SET_RT_V`, one or two, no change (120); one after the load and one
  after `GTE_CTC2(d, 29)` 120.
- Still needed: `size`'s pin (106 without), D80c's barrier after the
  bias (123 without), the new barrier (139 without).

Left: the channel face loop's temporaries (`ms`, `z`, `f`; the first
difference is now at 0x598, the face pointer in `$v1` for the original's
`$t0`) and the model face loop, as D88 left them.

The sweep of D89 over the parked functions not owned elsewhere
(`Anim::DrawKind0`, chunk_63's `Anim::DrawKind1`, chunk_27's
`CModuleMenu::Start`, chunk_28's `RaceSlots::Load`, chunk_57's
`TrickMsg::Place`, chunk_61b's `SceneLayer::Draw`, chunk_07's
`Particles::Draw`) for calls whose non-void result is dropped, each called
through a `void` asm-label alias: none of them helped.

| Function | Dropped non-void results | Through a `void` alias |
|---|---|---|
| `Anim::DrawKind0`, `Anim::DrawKind1` | none (`ClearOTagR` already `void`; `void` -> `int` no change) | - |
| `CModuleMenu::Start` (2) | `CardSetup` (int), `CobjetCtor27` in `Fonts27`/`EnvMap27`, `memset`/`memcpy` in `SYM27`, `sprintf` in `LangPrint27` | 8, 2, 23 (`memset`) and 337 (`memcpy`), 2 aligned |
| `RaceSlots::Load` (4) | `Vrm::Load` (int), `CobjetCtor28` twice, `ClearImage` (int) | 4, 4, 7 aligned (`memset` in `CLS28` is `void *` on purpose, D25b) |
| `TrickMsg::Place`, `SceneLayer::Draw`, `Particles::Draw` | none (their callees and the virtual are `void`) | - |

## Group D91: `Anim::DrawKind0` (100 to 76 aligned, still parked)

- **The rtpt.** The original has one `nop` before the channel faces' `rtpt`
  (`srl $t2, $s1, 16; nop; rtpt`), where `GTE_RTPT()` gives two; with
  `GTE_RTPT_1()` (one `nop`, as chunk_07b's) and the loads after it in the
  original's order (`w0 = f[1].m_00; ff = f->m_flags; w1 = f[1].m_04;`) the
  loop's head is the original's to the first flag test. With the flags
  loaded after the `rtpt`, `ff`'s life is two insns shorter and its priority
  (24 references over 75, 12800) passes the packet's 0x24 giv (12500): the
  two swap in `$a2`/`$a3` (D88's "giv order", 164). `KEEP_LIVE(ff)` at the
  face's end (before `cnt++`) keeps it under the giv (99; after the flag
  read or at the quad arm's top, 169).
- **The face pointer** (`lw $t0, 0x20($v0)`, ours `$v1`): one `AnimFace *f`
  at function scope for the channel faces and the model faces, as D71c's
  `nch` for the model's face count. As one pseudo it lives long, is
  allocated late and takes `$t0` in both loops (82). `KEEP_LIVE(f)`, the
  count read first or the part in a local: no change.
- **The triangle arm.** `q = p;` between `p[1]`'s store (its `do { } while
  (0)` dropped) and the `mfc2` puts the copy in the `lw`'s delay as the
  original's (80; with the `do` kept 82, 791 built). The three face words
  read into locals before the stores (as the model loop's `e0`-`e2`), then
  `GTE_MFC2(z, 7)`, the bias, `z += b` and the second flag read: the arm's
  opcodes are the original's (77).
- **The second flag** (`fz`, `$v0` for the original's `$v1`): `b` and `fz`
  declared in each arm, not for the whole face, are block-local; local
  alloc tries `fz`'s life stretched by an insn, over `z += b`, so it
  can't share `b`'s `$v0` and takes `$v1` (76). Left there: `ms` in `$a0`
  for `$v0` and `z` in `$a0` for `$a1`. `ms` per arm too: the quad arm's
  `ms` ranks lower and `flag` takes its `$a0`, which moves the 0x24 giv to
  `$a1` (137, with the quad arm's `q` per arm as well 137); `z` per arm
  (76), `z` read into the dead `flag` in the triangle arm (80).
- **The quad arm's `swc2 $14, 0x18`** comes after `p[3]` and `p[5]` in the
  original; moved there in the source (with the two words in locals or
  not), every register from the 0x24 giv on moves (148-149).
- Left: the triangle arm's registers above, the quad arm's schedule after
  its `rtps`, the point block after the channel faces (`n` in `$v1` for
  `$t4`) and the model face loop's hoisted constants. The build is 790
  instructions (the original's 791).

## Group D93: `Anim::DrawKind0` (76 to 47 aligned, still parked)

The channel faces' arms. The original's registers show that `ms` and `q`
are separate variables in the two arms. In the triangle arm `ms` is
`$v0` and `q` `$v1`; in the quad arm `ms` is `$t0` and `q` `$a0`.

- **`ms` and `q` per arm** on their own: 137 (D91's result). The quad
  arm's `q` then takes `$v1`, and `flag` loses `$a1` to it. In the
  original, the quad arm's `q` lives over the second word's load into
  `$v1`, because the arm's last `swc2 $14, 0x18` comes after `p[3]`
  and `p[5]`.
- **The quad arm's words loaded before their stores** (`int e0 =
  f->m_uv0Clut; int e1 = f->m_uv1Page; e0 += col;`, as the triangle arm
  does), with the `swc2` moved after them: 76, and that arm is the
  original's up to its last block. With the `swc2` moved but the plain
  stores kept: 78. Moving the `swc2` with a shared `ms`/`q` was D91's
  148.
- **What is left there**: `ff` and `i2` swapped in `$t0`/`$a3`, and the
  quad arm's `ms` in `$a3`. The quad `ms` (9 references over 28 insns,
  9643) ranks above `ff` (27 over 120, 9000). A second
  `KEEP_LIVE(ff)` at the face's end raises `ff` to 9917, and then `ff`,
  `i2` and `ms` all get the original's registers (63).
- Only `q` per arm: 67. Only `ms` per arm: 148.
- **The depth through a block-local `zt`** (`GTE_MFC2(zt, 7); ... z =
  zt + b;`), with `z` declared per arm as well: 47. That puts the channel
  face loop in the original's registers to its end.
  - In the triangle arm, the original's `z` is in `$a1`, the dead
    `flag`'s register. Free, `z` (a global pseudo, 64615) took `$a0`.
  - As a block-local, `zt` is local alloc's. Its life is stretched over
    the `sh` of `e2` before it, which holds `$a0`, so it takes `$a1`.
    `z = zt + b` then gives `z` a preference for `zt`'s register, and
    global alloc honours it.
  - In the quad arm the same shape gives `uv`, `b` and `fz` the
    original's `$v1`/`$v0`/`$v1`. Only the triangle arm's `zt`, `z`
    shared: 62, because the quad arm's `z` then took `$a1` too. Both
    arms' `zt` but `z` shared: 51.
  - Before that (63), tried without effect: reading `z` into `flag` in
    the triangle arm (72; `flag` then outranks the quad arm's `q` and
    takes `$a0`), and in the quad arm `b` built in three statements, the
    `mfc2` moved into `uv`'s block, and `uv >>= 16` on its own (63 each).
- With `zt`, one `KEEP_LIVE(ff)`: 61. The quad arm's plain stores (no
  `e0`/`e1`): 49.
- **The point block**: `n` reused as `n1` (`n >>= 8`, the original's
  `$t4` for both) gives 170, because `nf` and `p` swap in `$t3`/`$t4`.
  `n1` set after the first point loads: no change.

## Group D97: `Anim::DrawKind0` (47 aligned to matching)

The point block and the model face loop, one root at a time:

- **The second point loop steps `v`.** In the original, the `while (n1)`
  loop has `addiu $v1, $v1, 0x8` before it reloads the point. D71c had
  dropped the `v++` when the build was off elsewhere. With it back, the
  build has the original's 791 instructions (46 aligned).
- **The point counts in `nf`.** The original's `$t4` holds the channel
  faces' count, then `n` and `n >> 8` (`sra $t4, $t4, 8`). This is one
  variable, as D71b found for `nch`. Written `nf = c->m_part->m_18; if
  (nf) { int n3 = nf & 0xFF; ... nf >>= 8; ... while (nf) { ... nf--;
  } }`, `nf` has more references than before. It then ranks over the face
  loop's address givs with no help, and D71d's four `KEEP_LIVE(nf)` have
  to go: with them `nf` ranks over `p` and the two swap in `$t3`/`$t4`
  (84 aligned). Without them, and with `nf >>= 8` set before the point
  loads, as the original's `sra` is: 42. D93's `n >>= 8` without `nf`
  gives `n` `$a1` (94). `n1` set after the first loop gives `n` `$t4`
  but moves the `sra` (51).
- **The first loop's words.** The `v + 8` giv (16154) ranked over `x1`
  and `z0_` (15000 each), so it took `$a1` and `x1` took `$a3`. The
  original has `z1` `$a0`, `x1` `$a1`, `z0_` `$a2` and the giv `$a3`. A
  workaround: `KEEP_LIVE(x1)` twice, `KEEP_LIVE(z0_)` once and
  `KEEP_LIVE(z1)` once in the loop body rank the four in that order. This
  also puts `n3--` right after the three pointer steps, as the
  original's: 35. Dropping any one of them: 18-21.
- **The model face loop as the channel loop.** The four indices are
  computed first (`u32 i0 = w0 & 0xFFFF; ...`), the loads go through
  `proj + i0`, and `ms`, `z`, `b` and `q` are declared in each arm. That
  gives the original's address order (`addu` before each pair of
  `lwc2`s): 33, with every instruction in place.
- **The hoisted constants.** In the model loop the original keeps
  0xC0000000, `colw | 0x2C000000`, `colw | 0x24000000`, 0x09000000 and
  0x07000000 in `$t5`, `$t6`, `$t7`, `$s0` and `$s1`. Global alloc took
  them by priority. The three plain constants have REG_EQUIV notes, so
  their live lengths count double (about 230 insns, the two `colw` sums
  about 115). The `do { } while (0)`s around `p[0] = 0x07000000`,
  `p[0] = 0x09000000` and `p[1] = colw | 0x2C000000` weighted their
  references as a loop's (4 instead of 2 or 3), which put
  `colw | 0x2C000000` first and 0x07000000 over `colw | 0x24000000`.
  With the three stores plain, the priorities fall in the original's
  order (435, 268, 256, 90, 86): 24.
- **The depth test's temporary in `zc`.** `if (!(b & 0x200)) { int zc
  = b; ...` made `b & 0x200` a block-local temporary. Local alloc gave it
  `$v0`. `b` (global, live into the clamp) then couldn't have `$v0`, so it
  took `$a1`, and the shifts used `$v0` as a temporary. The original
  tests in `$v1` and copies `b` into `$v1` in the branch's delay slot.
  `zc` declared per arm, then `zc = b & 0x200; if (!zc) { zc = b; ...`
  makes the test's register the global `zc` (`$v1`), and `b` gets `$v0`:
  10. The copy `zc = b` before the `if` (with `b` tested) lets `b` and `zc`
  share `$v1` and drops the copy (16, 789 built).

- **The depth sums: `z` kept live past them.** In the triangle arm the
  original reads `z` into `$a1` and sums into `$v0` (`addu $v0, $a1,
  $v0`), with the `sub.m_10` load in `$a0`. Ours had `z` in `$v1`: `z`
  dies in the sum, so local alloc tied the sum's temporary to `z`'s
  quantity. That quantity took `$v1`, because the shift temporary held
  `$v0`. A workaround: `KEEP_LIVE(z)` after the sum, in both arms. The
  sum then has a quantity of its own in `$v0`. `z`, stretched over `e1`'s
  `$v1` and `e2`'s `$a0`, takes `$a1`. The test's temporary goes to `$v1`,
  so the `sub.m_10` load takes `$a0`. With the plain `if (!(b & 0x200)) {
  zc = b;` back (`zc` per arm), this gives 4: only the quad arm's `uv` is
  left. With D97's `zc = b & 0x200` kept, the load took `$v1` (10).
- **The quad arm's `uv` in `zc`.** The original loads the uv words into
  `$v1` and shifts them in place. As a block-local, `uv` (tied with its
  shift) took `$v0`. Read into the arm's `zc` instead (`zc =
  f->m_uv23; ((u16 *)p)[18] = zc; zc = (u32)zc >> 16; ((u16 *)p)[14] =
  zc;`), it belongs to a global pseudo. Global alloc gives that pseudo
  `$v1` (the clamp's register), and the function matches. Also tried:
  `KEEP_LIVE(uv)` (3, the shift into a register of its own and the stores
  swapped); `uv >>= 16` in place (4); `ms` for `uv` (4).

Workarounds kept: `KEEP_LIVE(x1)` twice, `KEEP_LIVE(z0_)` and
`KEEP_LIVE(z1)` in the first point loop, `KEEP_LIVE(z)` after the model
faces' two sums, and those from earlier groups (`size`'s pin, the two
`DELAY_SLOT_BARRIER()`s, two `KEEP_LIVE(mm)`, two `KEEP_LIVE(ff)`, the
`do`s around `cnt++`).
