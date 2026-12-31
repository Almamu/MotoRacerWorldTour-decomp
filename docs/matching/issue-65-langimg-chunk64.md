# The game's chunk_64: animation tables and tracks (#65)

Animation tables (`Tab64`) with two kinds of entries by id, each with a
default (`Pose::s_defaultPosition`, three shorts; `Pose::s_defaultAngles`, three 10-bit
coordinates packed in a word), set up the first time they're needed.

Tracks (`Track64`, keys of a 0x1C-byte pose and a time) and what plays
them (`Play64`):
- the last key at or before a time;
- a track started, its first pose given;
- a track played to a time: the pose between two keys, blended in from
  where it started over the first 100 (parked);
- a list of objects updated: each one's track played or started, then
  a vector and four shorts of it copied.

Also channels' values refreshed from their sources, and a vector's three
shorts passed to `MatRotation`.

One file, `src/langimg/chunk_64.cpp`, 0x800910EC-0x80093150.

19 functions: 18 match, 1 is hand-written (group D96 matched the last,
`Pose::Blend4`).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `Pose::s_defaultPositionRefs`, `Pose::s_defaultAnglesRefs` and `Pose::s_defaultAngles`.

## Notes

- **Two default returns kept apart.** `Pose::GetPosition` and `Pose::GetAngles`
  return the default from two places. With two `return &Pose::s_defaultPosition;`
  GCC merged them; `return found ? &t->m_10[i] : &Pose::s_defaultPosition;` at the
  end kept the second one. The table's count is read from the field each
  time (no local), which gave the original's copy of it before the loop.
- **A "next" pointer.** `Anim::LinkParents` walks its channels with the
  element and the next one's address: `Chan64 *c = p++;` at the top of
  the loop matched; `c++` at the bottom gave two derived pointers.
- **Loads first, through locals.** `Vector3::ToSVector` copies three halves of
  a vector's words, loading all three before storing:
  `short x = s->m_00; ...` and then the stores.
- **Inline functions with pointer parameters.** `AnimList::Update` copies a
  position through pointers held in registers, and `PoseInitDefaults` zeroes
  two stack vectors through a pointer and packs one into a word. Each
  matched written as small inline functions taking pointers
  (`func_800925A8_cpy(&o->m_10, &o->m_98)`), the copy loading into locals
  first.
- **An index in a variable.** `AnimTrackPlayer::Play` computes the next key's
  offset as `(k + 1) << 5`; `&keys[k + 1]` folded into `a + 0x20`, and an
  `int j = k + 1;` declared before the first key's address kept it. Its
  registers still differ; parked.
- **Parked.** `AnimTrackPlayer::Start` moves its track to `$v1` and its fourth
  argument to `$a1` first; none of the ways of choosing the default did.

## The functions

| Function | State | Notes |
|---|---|---|
| `Anim::PoseMatrices` | matches | the channels posed under a root matrix |
| `Anim::Positions` | matches | each channel's position |
| `Anim::LinkParents` | matches | channels refreshed |
| `Pose::GetPosition`, `Pose::GetAngles` | match | an entry by id, or the default |
| `Pose::CopyFrom` | matches | a table copied into another |
| `Pose::Blend4` | matches | four poses blended into one (group D96; registers and spills: D71-D92) |
| `Pose::Blend` | matches | two poses blended (second wave: the default as two entries) |
| `AnimTrack::FindKey` | matches | the last key at or before a time |
| `AnimTrackPlayer::Start` | matches | a track started (Group 4 pass) |
| `AnimTrackPlayer::Play` | matches | a track played to a time |
| `AnimList::Update` | matches | a list of objects updated |
| `AnimList::Draw` | matches | each object's matrix from the eye's, then its call |
| `PoseInitDefaults` | matches | the defaults set up |
| `MatRotationSV_64` | matches | a vector's shorts passed on |
| `Vector3::ToSVector` | matches | a vector's words to shorts |
| `Backdrop::Matrix` | matches | the backdrop's matrix from the camera (Group 4 pass) |
| `ClipPolygonPlane` | hand-written | a polygon clipped against the near plane (Group 4 pass) |
| `Backdrop::DrawFace` | matches | a face transformed, clipped against four planes, projected and drawn as a fan (Group 4ad) |

## Second pass

- `Anim::Positions`: each channel's position, through its owner's matrix
  (with an offset for flag 0x40) or copied from what it follows. The
  offset is added the chunk_62 way (the three loads, then the adds, then
  the stores), and the loop steps the channel before the count
  (`c++, n--`). `Chan64` gained the fields it reads.

## Group C follow-up

- `Pose::CopyFrom`: a table's entries copied into another's (all at once
  when a count is -1, else one by one by id through `Pose::GetPosition` and
  `Pose::GetAngles`), the rest set to the defaults (`PosePositionsClear`,
  `PoseAnglesClear`). The 8-byte entries are copied with the table's base
  read into a local and indexed (`Ent64 *o = d->m_10; ... o[i].m_00 =
  x;`), the three values loaded first; through `&d->m_10[i]` the address
  came out before the loads.
- `Anim::PoseMatrices` written and parked (81 off): the channels posed in the
  model's order under a root matrix. GCC hoists the scratch matrix's
  address out of the loop into a saved register where the original
  computes it at each use, and the order list and the root are in swapped
  saved registers. `Anim64` gained its model at 4, position at 0x10 and
  angles at 0x1C.

## Inline helpers and small symbols

- `Anim::PoseMatrices` (the channels posed under a root matrix): 82 off to 6.
  The rotation's call goes through an inline function (`Rot64(&t, c)`), so
  the scratch matrix's address is computed for the call and for `out` as
  the original's instead of being hoisted into a saved register (#289's
  finding); the coordinates declared `long z, y, x` gave the original's
  registers for the translation's sums. Left: inside `Rot64`, the part
  pointer is loaded before the first angle and the other two angles are in
  swapped registers; four other forms of the helper and a 15-minute
  permuter run didn't change it.

## Group C: more functions

- `Anim::PoseMatrices` (the channels posed under a root matrix) matches, from 6
  off. Inside its rotation helper `Rot64` the original loads the first
  angle, the part pointer and the other two angles, then adds the part's
  offsets: written as four loads into locals followed by three `+=`, it
  matched; summed in the call's arguments, the part pointer was loaded
  first and the angles came out in swapped registers.

## The `$fp` pass

`AnimList::Draw` matches: each object with a model gets its matrix from the
eye's (an identity's translation, through `MatMul` and
`VecRotateGte`), then its animation and its call through the pointer to
member at 0x2C (`(o->*o->m_2C)(0)`, GCC 2's virtual or not test). Nine
saved registers: the matrix and vector pointers are locals assigned in
the loop just before their use (`po = &out;`), which loop.c hoists in
that order as the original's set-ups, and the vector difference is an
inline doing all six loads first (`VecSub64`).

## Group 4: the backdrop's matrix, the near-plane clipper

- `Backdrop::Matrix` matches: the camera's position (`gCamera` at 0xF8,
  zero without a camera) minus the backdrop's (at 0xC, read x, z, y), each
  through `MULSHIFT` by the backdrop's scales, times its depth over its
  screen size, plus the camera's position again (chunk_68's
  `VecAdd`); the matrix is the identity with that translation. The
  vectors go through the chunk's field-by-field inlines (zeroed, copied
  with all three loads first), and the translation is read back into
  three fresh locals before `IdentMat64` and stored after it: reusing the
  function's `x`, `y`, `z` for it moved every register from the first
  product on (21 off with a copy after the identity, 93 with the reused
  locals, 0 with fresh ones).
- `ClipPolygonPlane` is listed in `config/langimg/handwritten.txt`. It clips
  a polygon's vertices (0x14 bytes each) against the near plane,
  interpolating position (`intpl`) and colour (`dpcs`) at the crossing.
  Its `div` is issued before six GTE moves and its `mflo` read after them,
  which GCC doesn't do across `asm volatile`, and the quotient is rounded
  to a multiple of 64 by the sign of the dividend, not of the quotient:
  not GCC's division by 64. Only temporaries, no frame.
- `Backdrop::DrawFace` (313 instructions, its caller: the vertices
  transformed, clipped by `ClipPolygonPlane` and drawn) is still asm.

## Group 4: the pose blend, `-fmove-all-movables`

- **The chunk takes `-fmove-all-movables` now** (the Makefile's
  `langimg.chunk_64_CFLAGS`). `Pose::Blend` keeps the bitfield masks
  of its stores (`-0x400`, `0xFFF003FF`, `0xC00FFFFF`) and its constants
  in registers across the loop only with it (262 off without, 9 with);
  every matched function of the chunk still matches, and the other parked
  ones are as far off either way.
- `Pose::Blend` (parked, 9 off) blends two poses into a third by `t`:
  the channel count is the smallest of the three (the first two compared
  as bytes shifted left by 24), each channel's entry taken from the
  table directly or by its id (`m_03`, as chunk_62's), a zero entry
  otherwise; its angles' difference wrapped into -0x800..0x800 (`while`
  loops, the original's) and interpolated with `gpl` (MAC from the first
  pose, IR0 = `t`), and with the table's flag 4 its position the same
  way (`Ent64` shorts, cleared without it). `Pose64` has its fields now
  (a `Tab64` with the channels' flags at 0x14), and the function takes
  `Pose64 *` for both inputs (its caller passes keys, cast). What took it
  close: a separate counter for the loops, the flag byte read into an
  `int`, the second section's six loads written as statements (`x =
  sa->m_00; ... dx = sb->m_00; ... dx -= x;`) under a declaration order
  found by trying all 720 (the registers then match). Left: the two zero
  entries' stack slots are swapped; they come out right only with
  another form of those loads (`int w = sa->m_04; int x = ...; int bx =
  ...; int dx = bx - x;`), which rotates three registers instead.
- `AnimTrackPlayer::Start` matches: the call to `Pose::CopyFrom` written in both
  branches (`if (b) f(..., b); else f(..., t->m_10);`). With the argument
  chosen first, as an `if` or a ternary, GCC didn't copy the track to
  `$v1` and the pose to `$a1` ahead of the stores.
- `AnimTrackPlayer::Play` (still parked, 12 off): the keys' offsets computed as
  `k << 5` and `(k + 1) << 5` in locals give the original's order of the
  shifts (no more runs out of place), but the base is still added first
  and the registers are one off.


## Second wave

- `Pose::Blend` matches. Its two defaults' stack slots were swapped
  because the angles' one (`Pack64 z`, 4 bytes) is a pseudo until its
  address is seen to escape (GCC's `ADDRESSOF`), so it gets its slot after
  every other local, the positions' `Ent64` (8 bytes but aligned 2,
  `BLKmode`, given its slot at its declaration) included. No declaration
  order or block changes that. Declared `Pack64 z[2]` (8 bytes, aligned
  4, `BLKmode`) it takes its slot at its declaration, first, as the
  original's.

## Group 5, wave 4

- `AnimTrackPlayer::Play` (a track played to a time) matches, from 12 off. A
  permuter run took it to 1 by dropping the second key's pointer
  (`keys[j].m_1C`, `(Pose64 *)&keys[j]` at each use). Dropping the first
  key's pointer too (`keys[k].m_1C`, `&keys[k]`) fixed the last one: with
  `Key64 *a = &keys[k];` GCC added the base first (`addu $t0, $a1, $v1`),
  and the original adds the offset first, as it does for the second key.

## Group 5q: the face drawer

- **`Backdrop::DrawFace` is GCC output, not hand-written**: GCC's prologue and
  epilogue (`$ra` then `$s7` down to `$s0`), `nop`s in load delay slots,
  the GTE moves and `ADD_PRIM` as `asm`s, the packet stores through
  strength-reduced pointers. Parked at 161 aligned (312 instructions).
  What it does: the face's three or four points (addresses in the
  scratchpad at 0x1F800000) transformed by the light matrix plus the
  background colour (`mvmva 1, 1, 0, 1, 0`) into a 20-byte vertex buffer
  (`Clip64`: the point, the colour, the texture coordinates, the distance
  to a plane), the face's colours and coordinates copied in, then clipped
  against the four planes at 0x1F800010 (each loaded into the colour
  matrix's first row, the distance `mvmva 1, 2, 3, 3, 0`'s MAC1): all
  points out returns, all in skips `ClipPolygonPlane`, which otherwise
  clips into the other buffer. Then `rtps` per point and a fan of
  `POLY_GT3`, `POLY_FT3`, `POLY_G3` or `POLY_F3` packets (by the flags'
  bits 0 and 2) at ordering table entry 0x8BE plus a 2-bit field.
- What took it from 216 to 161 aligned: each packet's three colours,
  three positions and three texture coordinates loaded into locals before
  they're stored (the stores through the packet could alias the vertex
  buffer, so GCC kept them in order); the face's colours loaded in pairs
  the same way; the packet pointer stepped before the link (`r = pk; pk +=
  size; ADD_PRIM(..., r)`, the original's copy in `$a1`); the ordering
  table's base read before the branches; the projection loop's pointer and
  counter the plane loop's (`w`, `i`: the original's `$s2`, `$s3`).
- **`$s7` is a reload register.** The first point's address and the
  plane's first word are both loaded into `$s7`, a saved register that
  holds nothing across a call: a pseudo that got no hard register,
  reloaded at each use (`-dg`: insn 1224, a reload). With them in an
  `int` that's also the first loop's second word (`y`, set only when
  another point follows, so live from the entry), both come out as
  `$s7`.
- Left: the vertex count takes `$a2` (the clip call's third argument)
  where the original keeps it in `$t1` and copies it; the packets' stores
  go through `pk + 0x24` (the last field) where the original's go through
  `pk + 0x1A` (the texture page); the ordering table entry is `abr * 4 +
  0x22F8` where the original adds 0x8BE first (`&ot0[abr + 0x8BE]` in the
  loop, hoisted; `abr += 0x8BE` before the branches is worse, 167).
- `Pose::Blend4` (578 instructions) is compiled too: GCC's prologue, the
  `sub`s splat flags are `MULSHIFT`'s (`ori 0x20; sub; mfhi; sllv; mflo;
  srlv; or`), arguments spilled to the stack under register pressure. It
  blends four poses bilinearly (weights `a1`, `a2` and `0x1000` minus
  each), `Pose::Blend`'s shape with four sources.

## Group 5q: the four-pose blend

- `Pose::Blend4` written and parked (369 of 577 off aligned, 579
  built). It's `Pose::Blend` with four sources, `(d, t, w, p, q, r, s)`:
  the channel count the smaller of `d`'s and `q`'s (as bytes shifted left
  by 24) and `r`'s; for each channel its four entries chosen as there;
  the angles (10-bit signed fields, not shifted, no wrapping) through
  three `gpl`s: q to p by `t`, r to s by `t`, then the second result to
  the first by `w`; the position (flags 1 and 4, two `if`s: as `(g & 1) &&
  (g & 4)` GCC tests `g & 5` once) as `MULSHIFT(MULSHIFT(a, t) +
  MULSHIFT(b, 1 - t), w) + MULSHIFT(MULSHIFT(c, 1 - t) + MULSHIFT(d, t),
  1 - w)`. It's a leaf with every saved register in use; the original
  spills 16 values and reloads them through `$s0` and `$t9`.
- The angle code's shape came from the copies: the original moves the
  first pair's MAC fields with `addu $t3, $v0` into the registers the
  first result comes back in, so the fields go into the same variables
  as the `mfc2`s (`x = qb.m_x; ... GTE_MFC2(x, 9)`), the second pair's
  likewise, and the other source's fields are only in the
  subtractions. The default entry's three bitfield stores come right
  before the loop (after the last pointer loads), not first.
- Left: the allocation. The original has `t` in `$t6`, the index `$t7`,
  `0x1000 - t` `$t8` and `w` in `$fp` (it spills `0x1000 - w`, the
  positions' destination and `r`'s id list); ours gives the index `$t6`
  (priority 3714 to `t`'s 2007: `t` is live through both loops) and `t`
  `$fp`, and spills `w`.

## Group 5v

- `Backdrop::DrawFace` from 161 aligned to 122 (greedy `tools/sweep.py`: the
  first `lwc2`, a packet's length and a colour's read in `do { } while
  (0)`, the count's reset after the vertex pointer, the Gouraud packet's
  length and its third colour each stored after the next read).
- `Pose::Blend4` from 369 aligned to 271 (greedy: seven `do { } while
  (0)`, the blend's entry pointers stepped after their index pointers, a
  colour's `y` read after its `z`, the destination's entries after the
  first source's).

## Group 4ac

- `Backdrop::DrawFace` from 122 aligned to 118: the ordering table entry's
  index in a variable of its own in each loop (`e = abr + 0x8BE;
  ADD_PRIM(&ot0[e], r);`). As `&ot0[abr + 0x8BE]` fold distributes the
  `* 4` and each preheader computes `abr * 4 + 0x22F8`; the original adds
  0x8BE first, then shifts (`addiu`, `sll`, `addu`, hoisted per loop).
- **The packet pointers, read from `-dL`** (lead, not kept): the
  original's packet loops have three pointers on `pk`: `pk` itself
  (stepped, copied into `$a1` for `ADD_PRIM` in the middle of the body),
  `pk + 0xE` for the clut store alone and `pk + 0x1A` for every other
  field, as the vertex side has `v`, `v + 0x10` and its own `v + 0x24`.
  loop.c runs twice (`-frerun-loop-opt`): each pass combines a loop's
  address givs into the *last* one in insn order, and in the second pass
  the first pass's reduced register keeps its own insn. Ours has `r = pk`
  after the stores, so `r` (a `mult 1 add 0` giv, last) is the first
  pass's target and gets a stepped register of its own, and all the
  fields go through one `pk + 0xE`. With `r = pk;` between the loads
  and the texture stores, `ADD_PRIM(..., r)`, the stores written
  `uv0, uv1, uv2, tpage, clut` (the clut the last giv in the first pass,
  the tpage in the second) and the fields through `((GT3_64 *)pk)->`
  (no `q` copy at the top), all four loops get the original's three
  pointers and instruction order exactly. But the registers shift: the
  vertex count then takes `$a2` (the clip call's argument, its
  preference) where the original keeps it in `$t1` and copies it (311
  built, one copy short), and the loop's locals take `$v0`, `$v1`, `$t0`
  where the original has `$v0`, `$v1`, `$a0` and the copy `$a1`: 144-148
  aligned, 132 after a greedy sweep, so it stays out. The original's
  register order in the Gouraud loop, for whoever picks it up: locals
  `$v0`-`$a0`, copy `$a1`, `pk + 0x1A` `$a2`, `v + 0x10` `$a3`, `pk`
  `$t0`, count `$t1`, `pk + 0xE` `$t2`, `v + 0x24` `$t3`, the entry
  `$t4`, clut `$t5`, tpage `$t6`, length `$t7`.
- Dropping the sweep's `do { } while (0)`s one at a time
  (`Backdrop::DrawFace`'s three, `Pose::Blend4`'s six) makes each worse: they
  stay.

## Group 4ad

- `Backdrop::DrawFace` matches, from 118 aligned. Starting from #709's lead
  (`r = pk;` between the loads and the texture stores, the stores `uv0,
  uv1, uv2, tpage, clut`, fields through `((GT3_64 *)pk)->`), the
  registers came from local alloc: each group of three loads in fresh
  block locals (`{ int e0 = w->m_0C; int e1 = ...; int e2 = ...; }`, each
  dying once) and the copy a local of the loop body (`u8 *rr`), so they
  take `$v0`, `$v1`, `$a0` and `$a1` before global alloc gives the givs
  and the count theirs (94 aligned). Then `ADD_PRIM_E` (the statement
  expression: the `do { } while (0)` weighted `rr`'s uses, 85), the face's
  last two colours in a block of their own (`c2`, `c3`; the mask moved
  from `$a0` to the original's `$a2`) and the Gouraud flat packet's loads
  grouped like the others (25), the textured flat packet's `do { } while
  (0)` dropped (21), the entry's index set at the top of each body so its
  `addiu` is hoisted before the length's constant (19), a swap pointer of
  its own after the clip call (17), the clip loop's own counter `j`
  (10), and the first point's address read in each `lwc2` (`*pts`), which
  reload loads once into `$s7` (0).

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Pose::Blend4`: 30 GTE moves and 18 `sub`s, all `MULSHIFT`'s (the first at
  0x80091C6C). A leaf with a 0x68 frame, `$fp` at 0x60 and `$s7` down to
  `$s0`: GCC's. `ClipPolygonPlane` stays listed for its `div` and `mflo`
  six GTE moves apart (GCC's volatile `asm` is a scheduling barrier) and
  its rounding.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D34

`Pose::Blend4` (271 aligned, unchanged; nothing kept). Read against the
original:

- The third and fourth sources' tests are laid out inverted (`bnez`
  into the else's shared tail) because the source steps their id
  pointers first (`ic++; sc = pc++;`, from an earlier sweep): the true
  arm's `sc = pc++` and the else's then cross-jump. Written as the first
  two (`sc = pc++; ic++;`), all four tests take the original's layout
  (`beqz`, the true arm, `j`, both copies), and the original's `ic` is a
  spilled pseudo (0x3C) stepped in place. That's the shape to keep, but
  the count goes up (282: the registers are further off), so it isn't
  in yet.
- The allocation is the rest: the original has `t` in `$t6`, the index
  in `$t7`, `0x1000 - t` in `$t8` and `w` in `$fp`, leaves `$s0` and
  `$t9` to reload (so `ic`, which had `$s0`, is spilled), and spills
  `0x1000 - w` (0x10), the counts and flags (0x14-0x2C), `n` (0x38, its
  slot reused for the destination's `+ 4` in the second loop) and `ic`.
  Ours (`tools/regprio.py`): the index 3701, `0x1000 - t` 3378, the
  second loop's pointers ~2500, `t` 2000 (30 references over 600
  insns): `t` comes after every pointer and gets `$fp`, `w` is spilled.
  For `t` to come first it needs more weight or a shorter life than the
  index's; the six `do { } while (0)`s in every combination (64 builds),
  a counter of its own for the second loop (285) and `0x1000 - t`
  written at each use (325) don't give it.

## Group D44: `Pose::Blend4` (271 aligned, no change kept)

The frame is 0x60 where the original's is 0x68: one spill slot short (the
original's `ic` at 0x3C, D34's reading). The original's prologue copies
`t` to `$t6`, computes `0x1000 - t` into `$t8` and `0x1000 - w` (spilled
to 0x10) first thing, and keeps `w` in `$fp`; with `REG_ALLOC_ORDER`
(`$t8` after `$s0`-`$s7`), `0x1000 - t` there means it was allocated
after the eight pointer pseudos, so its priority is below theirs (ours is
3390, above them, at 25 references over 295 insns). `ut` and `uw`
computed later (before the second loop, or after the first's setup):
319-339.

## Group D59: `Pose::Blend4` (271 aligned, no change kept)

Pins of the original's registers, each combination of `t` (`$t6`,
through a pinned copy of the parameter), `w` (`$fp`), the index `i`
(`$t7`) and `0x1000 - t` (`$t8`), on the parked C and on D34's shape
(the third and fourth sources' `sc = pc++; ic++;`, 282): `i` alone is
269 (270 on D34's), every other combination 272-326. Pinning `w` to
`$fp` is unsafe: global alloc still gives `$fp` to `n` before the loop
(it doesn't see the hard register's whole life), so it isn't a lever.
`regprio.py`: `t` (30 references over 598 insns) is still allocated
after the index and every first-loop pointer; the original needs it
ahead of the index and `0x1000 - t` behind the eight second-loop
pointers.

## Group D71: `Pose::Blend4` (271 to 236 aligned)

Read with `regmap.py` (registers paired by aligned opcodes) next to
`regprio.py`: every pointer of ours sat one saved register below the
original's (our `$s0` its `$s1`, ...), and the original's `$s0` and `$t9`
are reload's. That is one cause: the original has `0x1000 - t` in `$t8`,
so reload, short of `$t8`, takes `$s0` and spills what was there (`ic`,
the 0x3C slot D34 found). The root is `t`'s rank: with `t` first it takes
`$t6`, the index `$t7`, and `0x1000 - t`, which then finds `$t6`/`$t7`
taken and every saved register held by a pointer, `$t8`.

1. **`t` pinned to `$t6`** (`register int t asm("$14") = t0;`, the
   parameter renamed): the index `$t7`, `0x1000 - t` `$t8`, both loops'
   pointers `$s1`-`$s7` and `$s0` reload's, all as the original's; `ic`
   spilled. 316 aligned on its own: the frame was still 0x60 and `ed`
   (the positions' destination, 8 references over 112 insns, priority
   2143) took `$fp` where the original has `w`.
2. **`ed[i]`, not a stepped `ed`.** The original keeps two steps for the
   destination, both spilled (0x30 and 0x38, each `+= 8`): loop.c's givs
   for an indexed address. Indexed (`ed[i].m_x = ...`, no `ed++`) the
   givs rank low and spill, the frame is the original's 0x68, and the
   function reads 241. The pin is still needed (283 without it).
3. Two `do { } while (0)`s from earlier sweeps (around the second loop's
   `i = 0` and `c = n`) dropped (239), and D34's shape for the first
   loop's third and fourth sources (`sc = pc++; ic++;`, the tests laid
   out as the original's): 236.

Left: `w` is the original's `$fp`; ours spills it and gives `$fp` to the
counter `c` (14 references, priority 1550, to `w`'s 16 over the whole
function, 1060). Splitting `c` (and the flags pointer `f`) per loop moves
`$fp` to the other half each time (242-246), and `w`'s references can't
be raised by `do`s (each adds one). Reload also takes `$s7` where the
original's `ea` is (ours `ea` `$t9`, the original's other reload
register).

## Group D71b: `Pose::Blend4` (236 to 189 aligned)

Followed reload's spill registers, as D71 did for `t`. The original's
second loop has its pointers in `$s1`-`$s7` (`ea` `$s7`) with `$t9` and
`$s0` reload's; ours had `ea` in `$t9` and reload in `$s0`/`$s7`. Reload
spills the hard registers with the fewest references (a free one first),
and evicts what global alloc put there: in the original that is the
counter `c` (spilled to 0x18, reloaded into `$s0` for its decrement) and
`je`/`ic`. For that, global alloc has to give `c` `$t9` before the second
loop's pointers are allocated: `c` above `je` (2500), but with fewer
references than `$s0`'s two pointers (18), so reload takes `$t9` first.

1. **`c` at 17 references.** The first loop's step as `do { c--; } while
   (0); } while (c);` (+2) and its `c = n` in a `do` (+1): priority 2509,
   just over `je`'s 2500. `c` takes `$t9`, `je` `$s0` and `jc` to `ea`
   `$s1`-`$s7` (the first loop's the same way, `pd` `$s7`); reload spills
   `$t9` and `$s0`, as the original's (229). With the
   step in a `do` in both loops (18 references) `c` ties `$s0` and `$s1`,
   and reload takes those (273); the first loop's `c = n` set later
   instead (a shorter life): 259-263. The sweep's `do` around the second
   loop's `sa = ea++` is dropped: it kept `ea` above the other pointers.
2. **The second loop's flags pointer a variable of its own** (`s8 *fl`
   in that block): one `f` over both loops (14 references) ranked above
   `w` and took `$fp`; split, each half is under `w` or spilled (189).

Left: `w` is still spilled (the original's `$fp`): a giv of `ed`'s
(the first of three; the original has two, `ed` and `ed + 4` with `m_y`
at -2 off the second), `uw` and `fl` rank above it, and one giv takes
`$fp`. The stores written through `(&ed[i].m_z)[-1]` and the like fold
to the same three givs (189). `n` is in `$a3` where the original spills
it to 0x38.

## Group D71c: `Pose::Blend4` (notes, nothing kept, 189 aligned)

- **Why ours has three givs for `ed` and the original two.** This
  compiler's loop.c (its dump messages are egcs 1.1.2's) combines a giv
  into another only when the first one's add value is a constant
  (`express_from`). With `ed[i]` the givs are `8 * i + ed`, `+ 2`, `+ 4`:
  the add values are registers, so nothing combines (three givs). The
  original's two, `ed` (0x30) and `ed + 4` (0x38, with `m_y` at -2), are
  what a stepped `ed` gives: `ed` is then a biv, `&ed->m_z` a giv with
  add value 4, and `&ed->m_y` (add value 2) combines into it. So the
  original stepped `ed` (`ed->m_x = ...; ... ed++;`): 580 instructions
  built (586 indexed, 577 original), but 263 aligned. Without D71b's two
  `do`s on `c` the pointers come out as the original's `$s1`-`$s7` in
  both loops (238): the giv takes `$t9`, `je` `$s0` (both evicted by
  reload, as the original's), but `ed` (8 references over 111 insns,
  priority 2162) takes `$fp` over `w` (16 over 598, 1070). In the
  original `ed` is spilled (0x30) and `w` keeps `$fp`. The open question
  is what keeps `ed` off `$fp`.
- Tried: `w` (and `uw`) copied into locals of the second loop's block
  (`int w2 = w;`): the copy ranks first and takes a temporary, 298-361.

## Group D71d: `Pose::Blend4` (notes, nothing kept, 189 aligned)

- **The original's shared stack slots.** Several of its spill slots hold
  two variables: 0x14 the first loop's flags pointer and the second's,
  0x38 `n` (at the top) and the `ed + 4` giv, and 0x3C `ic` and `je`. `ed`
  (0x30) and `c` (0x18) have a slot each. Reload in this compiler gives the
  pseudos it evicts from one hard register that register's spill slot
  (`spill_stack_slot` in `alter_reg`), so each pair was allocated to the
  same hard register by global alloc and then evicted by reload. Unallocated
  pseudos would get a slot each. That makes `ed` either never allocated or
  evicted alone, while `w` keeps `$fp`: global alloc ranked `w` over `ed`.
- **`w` pinned to `$fp`** (`register int w asm("$fp") = w0;`, the
  parameter renamed): `$fp` is not reserved for it, and global alloc still
  gives it to `je`. 299 on the stepped form without D71b's `do`s, 274 on the
  file's indexed form, 253 stepped with them.
- **`ed++` at the top of the loop body**, storing through `ed[-1]`: `ed`'s
  biv goes and only givs are left (580 built). It reads 220 aligned on the
  stepped form without the `do`s, but now `c` takes `$fp` (1561 over `w`'s
  1067). With D71b's `do`s it reads 266: `c` is on the stack, and `ea` takes
  `$fp`.
- No change (238 stepped): stores through a block-local copy
  (`PosePosition *o = ed;`, one to three fields), `ed` loaded first in the
  block, the second loop's `fl` set later. One flags pointer for both loops
  reads 244.

Left as D71c: what puts `ed` under `w`. `w` would need about 32 weighted
references to beat `ed`'s 2162 over its 598-insn life.

## Group D80: `Pose::Blend4` (notes, nothing kept, 189 aligned)

- **The original's slots, by pair** (`spills.py`, with the original's
  reload register for each access):

  | slot | original | ours |
  |------|----------|------|
  | 0x10 | `uw` alone (stored at the top, read into `$s0` by each field's last MULSHIFT) | the `da` test |
  | 0x14 | the first loop's `f` (`$t9`) and the second's `fl` (`$s0`) | `fl` alone |
  | 0x18 | `c` alone (both loops) | `c` |
  | 0x1C-0x28 | `da`-`dd`, one each | `db`-`dd`, `uw` |
  | 0x30 | `ed` alone | the indexed givs |
  | 0x38 | `n` and the `ed + 4` giv | `n` (`$a3` at the top) and a giv |
  | 0x3C | `ic` and `je` | `ic` and `je` |
- **Ours, from `-dg`:** reload spills `$t9` (evicting `c`) and `$s0`
  (evicting `ic` and `je`), so those two match. Global alloc leaves `w`,
  `uw`, `da`-`dd` and `fl` without a register (a slot each), and gives the
  first loop's `f` `$fp` and `n` `$a3`. In the original, `f`/`fl` and
  `n`/the giv share a slot, so each pair was in one hard register that
  reload evicted. With only `$s0` and `$t9` as reload's registers, that
  means reload spilled more hard registers in the original than ours
  needs (2, for the MULSHIFT asm), or a register spilled in an earlier
  pass. `uw` and `w` are in different places too: `uw` has a slot of its
  own (never allocated) and `w` keeps `$fp`.
- The stepped form (D71c), re-measured: 264 alone, 238 without D71b's
  `do`s. `ed` set at the function's top (a longer life, to rank it under
  `w`): 229-259, 581-583 built.

Lead: what makes reload spill more registers in the original. It isn't
`uw`: ours leaves it without a register as well, and reload still needs
only two. The pairs say which pseudos global alloc put together: `f` with
`fl`, and `n` with the `ed + 4` giv. Ours gives `f` `$fp`, which keeps it
off reload's list.

## Group D85 (notes, nothing kept, 189 aligned)

`Pose::Blend4`: the original's reloads read against its spill slots.
Every reload register in the final code is `$t9` or `$s0` (the shift
constants alternate between them), and the evicted pairs are reloaded
through those two as well (`f` at 0x14 through `$t9` in the first loop,
`fl` through `$s0` in the second; `n`/the `ed + 4` giv at 0x38 through
both). So the hard registers that held `f`/`fl` and `n`/the giv were
spilled by reload and then left unused: an earlier pass of reload counted
more reload registers for some insn than the final code needs. A
`MULSHIFT` asm can need four (the constant shift, `uw` from the stack, and
both early-clobber outputs when global alloc has given an output the
register of an input that dies there, which reload then has to move:
chunk_15's `CobjetMotoHumain::SuspensionPitch` has that copy, Group D85 there). Ours
spills only `$t9` and `$s0` (`Spilling reg 25`/`16` in the `-dg` dump,
twice each). Not tried within the time: making the outputs global (so
local alloc's widened lives don't keep them off the inputs' registers).

## Group D86 (measured, nothing kept)

`Pose::Blend4` and the other parked `MULSHIFT` users with the macro's
constraints changed (a per-function copy of `include/mulshift.h`, the
same instructions; aligned counts, `-D NON_MATCHING`):

| constraints | Pose::Blend4 | CobjetMotoHumain::SuspensionPitch | Particles::Draw | Anim::DrawKind0 | Anim::DrawKind1 | CModuleMr3::ProgressGaugeDraw |
|---|---|---|---|---|---|---|
| `"=&r"(r_), "=&r"(t_)` (the header) | 189 | 107 | 45 | 104 | 10 | 10 |
| `"=r"(r_), "=&r"(t_)` (wrong: r_ may share s) | 189 | 107 | 45 | 104 | 10 | 64 |
| `"=&r"(r_), "=r"(t_)` (wrong: t_ may share s) | 189 | 107 | 100 | 104 | 10 | 10 |
| `"=r"`, `"=r"` (wrong) | 189 | 107 | 100 | 104 | 10 | 64 |
| s tied to a third output, `"=r"`/`"=r"`/`"=r"(s_)`, `"2"(s)` | 477 | 188 | 113 | 120 | 71 | 96 |
| the same, `t_` `"=&r"` | 477 | 188 | 124 | 120 | 71 | 96 |
| the same, both `"=&r"` | 477 | 188 | 124 | 120 | 71 | 96 |
| inputs `s, a, b` | 195 | 107 | 69 | 109 | 15 | 10 |

(D85's 17-opcode `CobjetMotoHumain::SuspensionPitch` form: 160 with the header's, the
same with the first four rows, 201 tied.) Only the `&` on both outputs
is correct with `s` an ordinary input: `t_` is written by the `ori`
before the `sub` reads `s`, and `r_` by the `mfhi` before the `srlv`
reads `s`; `r_` and `t_` could each share `a` or `b` (`mult` has read
them), but GCC 2.x has no way to say "not this input" short of tying `s`
to an output of its own, which costs a copy of every shift. So the
header stays. In `Pose::Blend4` the original never puts an output in an
input's register (no copy after any `MULSHIFT`), so the four-reload-
register idea of D85 doesn't come from that; chunk_15's fix (the output
written into the input's variable) has no place here.

## Group D86b (measured, nothing kept, 189 aligned)

`Pose::Blend4`, after chunk_15's `CobjetMotoHumain::SuspensionPitch` matched with an
asm output written into its input's variable (issue-16, Group D86/D86b):

- **No asm in the original has its output in its input's variable.** In
  a register, that shape leaves a copy out of a spill register after the
  asm. On the stack, it leaves a store of the result back into the
  input's slot. The original has neither. Its `MULSHIFT`s write fresh
  registers (`or $t1`, `or $a1`, ...), the sums are added into those, and
  the GTE reads (`mfc2`) write the next block's temporaries. Its only
  stores after an asm are to `ed`'s fields.
- **Measured anyway**, with a chunk-local `MULSHIFT_TO64` (the header's
  instructions and constraints, the result written into `d`), on the
  three position fields: the outer `w` product in place (`u = A + B;
  MULSHIFT_TO64(u, u, w, 12)`) 344; the outer `uw` one 404; both 423;
  the four inner ones in place (each source's field in a local) 296; all
  six 433 (581-599 built). Every form adds a copy after each in-place
  asm, so this isn't the original's shape.
- **Why two spilled hard registers can be left unused (a reading, not
  measured on the original).** This reload chooses each insn's spill
  registers by spill cost, the references of the pseudos that live there
  at that insn. On a tie it takes a call-used register first, then the
  lowest number. Ours needs two at insn 1124 (the `uw` `MULSHIFT`: `uw`
  from the stack and the shift constant). It spills `$t9` (evicting `c`)
  and then `$s0` (`ic`, `je`), and every later need ties at cost 0
  between those two. So a hard register spilled in an earlier pass is
  never picked again once `$t9` and `$s0` cost nothing, which fits D85's
  reading of the original's `f`/`fl` and `n`/giv pairs (evicted, with no
  reload through their registers). In this reload a spill only evicts
  the pseudos live at the insn that needs the register. The register can
  then still hold other pseudos elsewhere, so the original using every
  register in its code doesn't rule this out. Still open: which insn of
  the original needed the two extra registers. The `-dg` dump's `Need N
  regs ... (for insn I)` lines give ours, and a source shape that raises
  one insn's need to 4 is the next thing to look for.

## Group D90: `Pose::Blend4` (189 to 65 aligned)

- **No insn needed four reload registers.** The paired spill slots
  (D71d, D80) come from two spilled registers, not four: each pair was
  in `$t9` or `$s0` in global alloc. In this reload, a register spilled
  in one pass and not needed in a later one is never used (reload sets
  `n_spills` back to 0 each pass and refills it from the front of
  `potential_reload_regs`), but the round-robin in `allocate_reload_reg`
  would have used any final spill register, and every reload in the
  original goes through `$t9` or `$s0`. With one flags pointer for both
  loops (one pseudo, never allocated: slot 0x14), the counter without
  D71b's `do`s (never allocated: 0x18) and `ed` stepped (`ed->m_x = ...;
  ed++;`, two givs as D71c read), global alloc puts `n` and `ed`'s `+ 4`
  giv in `$t9` and `ic` and `je` in `$s0`. Reload spills those two, as in
  the original: 0x38 and 0x3C (244 aligned, 581 built).
- **The parameters' REG_EQUIV.** `w` (16 refs over the whole function)
  ranked under `ed`, `f`, `c` and `uw`, all of which the original leaves
  unallocated, so in the original `w` must outrank them. A register
  parameter with a stack home gets a REG_EQUIV note to it, and
  local-alloc doubles the live length of every pseudo with one. Copied
  into locals (`int t = t0;`, `int w = w0;`, the parameters renamed),
  `t` goes from 2006 to 4027 and takes `$t6` without D71's pin (the index
  `$t7`, `ut` `$t8`). `w` goes to 2155, just under `ed`'s 2162. With `w`
  declared after `ut` (a few insns shorter), it takes `$fp` and `ed` is
  left unallocated (0x30): 577 built, 107 aligned. `f` declared ahead of
  `c` and `da`-`dd` puts the slots in the original's order (uw 0x10, f
  0x14, c 0x18, da-dd 0x1C-0x28, the mask 0x2C, ed 0x30): 83.
- **The second angle block**: `qe`'s fields read into locals before the
  `mfc2`s (`ex = qe.m_x; ...`; the original extracts all six fields
  first): 65 aligned, 578 built. The same for `qa` in the first block, in
  any order, reads 67 with it and 85 without. Dropping the older `do`s
  (around `y = qb.m_y`, the `m_y` `mtc2` and `k`'s set) reads 86-102.
- Left: the prologue's schedule (the original's `addu $fp, $a2` and
  `0x1000 - w` sit lower, after the first `lbu`s) and the first angle
  block's (the original loads `qb` through `$a0` and extracts all six
  fields before the first `mtc2`).

## Group D92: `Pose::Blend4` (65 to 14 aligned)

All by plain source changes, each measured on the one before
(aligned, `-D NON_MATCHING`):

- **The first angle block's six fields read before the first `mtc2`**
  (`ax = qa.m_x; ...` into locals, then `x = qb.m_x; ...`): every
  `mtc2` is a volatile asm, which this scheduler treats as a barrier, so
  the original's extractions above them are the source's. The order
  decides registers, because sched1's order is what local alloc sees:
  with qb's fields first (any order) the sources' pointers come out
  swapped (`sa` `$a0`, `sb` `$v1`), and qa's fields take `$v0`/`$a0`
  and `sc` `$a1`. With two of qa's fields before qb's `m_x` (48 of the
  1440 orders of the six reads, times qa or qb declared first, all 14),
  qa's fields get `$a1`/`$a2`, `sc` `$t2`, `sa` `$v1` and `sb` `$a0`,
  all the original's. 65 to 50 on the way (`y` read first), 14 at the end.
- **x's copy (`addu $t3, $v0`).** Expand reads a bit-field into a
  temporary and copies it into the variable. CSE makes the variable the
  class's canonical register only when it lives past the CSE block's
  end, and a `do { } while (0)` (a loop note) ends the block: with the
  old `do` around the `m_y` `mtc2`, `x` lived past it and the `sra`
  went straight into `$t3`. Without it the temporary stays canonical,
  `ax - x` reads it, and the original's copy is back (the second
  block's `cx` has had it all along).
- **`ed` loaded before `ea`** (declared first): the second loop's
  pointer loads in the original's order (50 to 32).
- **The prologue: no `do` around `k`'s set.** The compare then takes
  `$a0` (`d`'s register, dead after its store) as the original's, so
  `0x1000 - w` and its store can sit lower (under the `lbu`, in the
  branch's slot), and the prologue matches (32 to 25, 578 built).
- **`i = 0` after `z`'s stores** (the last statement before the loop):
  25 to 20, 577 built.

Left (14): sched2 places qa's extractions above qb's, where the original
has qb's first with the same registers; and the second loop's fourth
source, where the original's `je++` is in the `bne`'s delay slot (ours
`nop`; `je++` written first cross-jumps the arm's tail, 23).

Group D92's sweep of #1184's lever (each parameter copied into a local,
alone and in every combination; aligned before / best):

| function | parameters tried | before | best |
|---|---|---|---|
| chunk_27 `CModuleMenu::Start` | `o`, `a`, both | 2 | 2 |
| chunk_28 `RaceSlots::Load` | `l` (at the top: 54; after `ok`: 4) | 4 | 4 |
| chunk_57 `TrickMsg::Place` | all 63 subsets of `h, i, k, w, flags, c` | 11 | 11 (`c` alone 56) |
| chunk_63 `Anim::DrawKind1` | `a`, `m`, both | 10 | 10 |
| chunk_64 `Pose::Blend4` | `d, p, q, r, s`, alone and pairs | 65 | 65 (`s` alone 222) |

None of the parked functions copies a parameter into a local apart from
`Pose::Blend4`'s `t`/`w` (#1184), so the reverse didn't apply.
`CModuleMr3::ProgressGaugeDraw` (D87's, changed by #1183) and `Particles::Draw` (`ps`
already in the original's `$fp`, #1187) weren't measured.

## Group D96: `Pose::Blend4` (14 aligned to a match)

Each step measured on the one before (aligned, `-D NON_MATCHING`):

- **The first word's fields in the second block's variables.** The
  first block read `qa`'s fields into `ax`/`ay`/`az` of their own. Read
  into `cx`/`cy`/`cz` instead (set again from `qc` in the next block),
  `cy` and `cz` are pseudos set more than once, so global alloc takes
  them, not local alloc, and the subtractions `cy - y` and `cz - v` no
  longer tie to them: they take `$v0`/`$v1` as in the original (ours
  had `subu $a1, $a1, $t0`). With that, `qc`'s fields read in the
  plain order (`cx`, `cy`, `cz`; `cz` had been read before `cy` to keep
  their registers) and, in a sweep of the 1440 orders of the first
  block's six reads, `qb`'s three before `qa`'s (`x`, `y`, `v`, then
  `cx`, `cy`, `cz`, with `qa` declared first) gave sched2 the original's
  order, `qb`'s extractions above `qa`'s: 14 to 6. D92's reading (the
  registers already right, only sched2 off) was half of it: the order
  that gave local alloc the right registers was not the source's, and
  with the shared variables the source's order gives both. A
  `KEEP_LIVE` on `ay`/`az` after their `mtc2`s gave the subtractions'
  registers too, but swapped `ay`/`az` (10).
- **The sources as `if / else if / else`.** The original's fourth
  source has `je++` in the `bne`'s delay slot. Written `if (dd) { se =
  ee++; } else if (je && *je == i) { se = ee++; je++; } else { se = &e;
  }` instead of `se = &e;` ahead of a nested `if`, the same instructions
  come out and the delay slot filler takes `je++` (6 to 4). The `je++`
  first (`je++; se = ee++;`) puts the spill store above `se`'s and lets
  jump2 cross-jump the tail (8), with or without `KEEP_LIVE`s in either
  arm (8 to 193); a nested `if (je) if (*je == i)`, a split `ee++`, a
  `do { } while (0)` or a barrier after the `if` change nothing or are
  worse; swapping the arms (`if (!dd)`) fills the slot but lays the arm
  out after the other (7). Every other source written the same way gives
  the same code, so all seven are.
- **The third word pinned to `$v1`** (`register PoseAngles qc
  asm("$3")`): local alloc gives it `$a0`. `localalloc_trace.py` shows
  `$v1` free over the range it tried (the earlier quantities in `$v1`
  end before it, the next starts after), so what keeps it off `$v1` is
  not in the trace; the read orders of the block (1440), the
  declaration order, a struct variable shared with `qa`/`qb`, reading
  through `sc->` directly and moving `ex`-`ez` out of the block all
  left it in `$a0`. The pin matches.
- The parameter copies (`t0`, `w0`; D90) are still needed: without them
  290 aligned.
