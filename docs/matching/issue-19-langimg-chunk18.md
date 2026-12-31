# The game's chunk_18: shapes, a bike's sound and a menu cursor (#19)

- a shape's points placed through its matrix at 0x60: each point's
  position at 4 transformed (`VecRotate`) and moved by the matrix's
  translation into 0x10, then the shape's own at 0x18 into 0x44
  (`CrashBody::Place`);
- a race object's bike (at 0x154): bit 12 of a channel's flags cleared,
  the channel's value at 0xC set from its reference, a byte at 0x34
  cleared, then, with a sound at 0x158, chunk_04's `CollPos::Move` and
  `CollFace::Height` with the bike's model's position, the result written
  to the position's y; five bytes from 0x16F cleared (`CrashBody::End`);
- `MatRotation` called with a short vector's three values
  (`MatRotationSV_18`);
- a menu cursor moved by a direction: its entry and a second counter
  stepped, wrapped or stopped by the mode at 0x2F, then the new entry's
  sequence started through `Seq::Start` (`ControlListStep`).

One file, `src/langimg/chunk_18.cpp`, 0x80035518-0x8003762C.

7 functions, all matching (since group D78b; `CrashBody::Collide` matched in group 2l, #551).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **A callee's result, unused.** `CrashBody::End` calls chunk_04's
  `CollPos::Move` without using its result, but the callee returns one
  (`$s2` into `$v0` before its `jr`); declared `void`, the vector's copy
  before the call came out in other temporaries (8 off). Declared `int`,
  it matched (the permuter's find, checked against the callee).
- **A pointer from an inline function.** The same function reaches the
  channel at 0x100 of an object through an inline function returning its
  address, called twice; written as a field path GCC folded 0x100 into the
  loads.
- **A switch's range check.** `ControlListStep` tests the mode for 0, then
  below 0 and below 3: a `switch` with `case 0:` and `case 1: case 2:`;
  `>= 0 && < 3` became one unsigned compare. Its last two tests (the mode
  after moving) are an `if` on the mode with a two-case `switch` inside
  for 1 and 2.
- **`ControlListStep`** was parked here: moving back, the original lays
  mode 0's body before modes 1 and 2 (a switch's bodies after its
  compares); here mode 0 was an `else` after them (15 off). As a full
  `switch`, GCC compared 1 first. Matched in wave 2 (below).
- **Parked.** `CrashBody::Collide`, a shape's points pushed out of the ground
  (up to three passes, each point up to 50 tries): 43 off, the saved
  registers of the point, its try counter and its hit flag rotated. The
  chunk is now built with `-fmove-all-movables` (the 0x19000 limit and the
  stack addresses are hoisted to spill slots in the original); the other
  functions match under it. The passes are a `goto` into the body with the
  `iter < 3` test above it (no C loop gave that layout), and the largest
  move by axis is an inline `Max18` returning `Abs18(v) > Abs18(m) ? v : m`
  (as `if`s, 112 off). The decomp-permuter found reading the translation
  through a `long *` (225 off before these).
- **Still asm.** `CrashBody::Contact` (914) and `CrashBody::Move` (609), not
  tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `CrashBody::Collide` | matches | a shape out of the ground: the per-axis maximum written out (group 2l) |
| `CrashBody::Contact` | matches | the shape against the ground: by the points touching, turned about them (group D74b) |
| `CrashBody::Place` | matches | a shape's points placed |
| `CrashBody::End` | matches | a bike's channel and sound |
| `CrashBody::Move` | matches | the shape's flight frame (group D78b) |
| `MatRotationSV_18` | matches | a short vector passed on |
| `ControlListStep` | matches | a menu cursor |

## Group 2, wave 2

`ControlListStep` matches: the second wrap is a full `switch` on the mode
with an empty `case -1: break;` besides cases 0, 1 and 2. With it, GCC's
compare tree tests 0 first, then below 0, then 1 and 2, and lays the
bodies out in case order, mode 0's first, as the original. A `goto`
version of the same tree matched too; the empty case is the plainer.

## Group 2b, wave 4

- **`CrashBody::Collide`, 43 to 18 off.** The matrix through a pointer,
  `MATRIX *m = &o->m_60;` (its translation then at `0x14($t0)`, as the
  original; the copy back written out on `m->t`), and the outer loop as a
  `do { ... } while (moved && iter < 3);`: the decomp-permuter's find was
  the `goto` body wrapped in `do { } while (0)`, which rotated the point,
  the try counter and the hit flag into the original's registers; the
  plain do-while gives the same. `hit = 1;` after its call, and `Max18`
  with the two abs values in locals (`av`, then `am`) fixed all but its
  own two registers: the result (the old maximum) in `$a1` and the new
  value in `$a0`, the other way round. `?:`, `if`/`else`, a result local,
  swapped arguments, a pointer and turned comparisons don't change that.
- **`CrashBody::Move` parked, 588 off** (the shape's flight frame: its
  speed falls and drags, it turns, it is moved to the bike's aim and put on
  the ground, then bounces off it). The same length and the original's
  frame, but its registers rotated (the shape in `$s5`, the original
  `$s6`) and two spill slots fewer. What gave the frame (see
  matching_techniques.md, "An inline function's frame is one slot"): the
  first step as an inline function (its 32-byte frame is reused whole by
  the turn's product matrix), the turn in a block, the bike's vectors
  copied with `VecCopyL18` (int loads, not a struct copy), and the aim as
  an inline (`Aim18`) whose frame (a short vector and two vectors) lands
  in the freed scratch vectors at 0x80. The aim matrix sits at 0xB0, past
  the scratch vectors, and stays while they are freed: only declaring it
  in their block and using it through a pointer after the block gave that
  (not the original's form; nothing plainer found). Also: `0xC00` in a
  local (`k`), so GCC multiplies (a constant is folded to `x * 3 >> 2`);
  the packed 10-bit triples read as a `Pack18` bit-field word, once each;
  the speed tests are the branchless `abs` macro.

A flag sweep: `CrashBody::Move` is 539 off with `-fno-rerun-cse-after-loop`
(588 without); `CrashBody::Collide` is far off with it or `-fno-gcse`.

## Group 2e, wave 4

`CrashBody::Contact` (914 instructions, never written before) is written and
parked at 563 off (47 opcode runs out of place, from 876). It is one
frame of the shape's flight against the ground: the points that touch
(`m_00` set) are gathered, the speed copied (dropped by 200 below 100),
and then by how many touch:

- 0: the shape turned by its spin (`m_08`) about its centre
  (`MatRotationSV_18`'s matrix with its translation set so that it turns about
  a point, multiplied into the matrix at 0x60).
- 2: if the two normals' sum points along the speed, both points are let
  go; else, if the two contacts are on either side of the speed (or flag
  `m_C1`), the spin is kicked by a turn about the line between them and the
  shape turned about the first; otherwise the point further along the speed
  is let go and it falls through to 1.
- 1: the spin kicked by a turn about the contact (the angle from the
  speed along the lever, over the point's radius at 0x28, at most 0x1000),
  then turned about it.
- more: the speed's part along the mean normal taken out, the rest scaled
  down; if still over 1000, the shape turned about the contacts' centre.

Last, the position moved by the speed times the frame's time
(`gTimerFrameMs << 12 / 33`), gravity, the rest flag (`m_07`) when it moved
less than 1000, the touch-count change flag (`m_C3`), and the spin and
speed damped while touching or slow. `Shape18` gained `m_06`-`m_08`,
`m_38`, `m_50` and `m_C1`-`m_C3`; `Pt18` gained `m_28` (the radius) and
`m_30` (its flags).

What placed it:

- The frame (0x180) and every slot: the pivot's two blocks (`{ Vec18 d,
  rc; } { MATRIX n; }`) as a macro, so `n` takes `d`'s slot as in the
  original (an inline's sub-blocks don't share slots, the case 0 code
  doesn't: it is written out flat). The spin's matrix in cases 1 and 2
  comes from an inline that writes through a pointer (`SpinM18(&r, o)`:
  its own matrix, then one copy), returning it by value added a second
  copy. The angles from `MatAnglesXYZ` returned by value from an inline
  into a local (`SVECTOR d = Angles18(m)`: the local at 0x120, the inline's
  at 0x128). The turn matrix is the same local as the spin's (one slot,
  `Kick18` writing into it).
- `dt = gTimerFrameMs;` then `dt = (dt << 12) / 33;` loads it straight into
  `$fp`. `k = 2500;` before the call keeps the original's `mult` by a
  register (as a constant GCC folded `* 2500 / 25` into shifts).
- The `m_C1` tests as `if (n >= 3) ... else if (n == 1) ... else if (n ==
  2)`, the two `n == 2` tests cross-jumped into the `n == 1` one; `(m_30 &
  1) == 0` for `andi`/`bnez`.
- `VecSubTo(&d, c, ApplyR18(&rc, &r, c))` (an inline returning `out`
  around an inline around `VecRotate`) and dropping the `MATRIX *m =
  &o->m_60` pointer in the tail (the permuter's find) put the shape in
  `$s4` and halved the count (876 to 563).

What's left: which addresses are kept in saved registers (the original's
`&d`, `c` and `r.t`; here `&r` and `&rc`; in cases 1 and 2 the original
keeps the turn matrix's address), the spin's sum (the old x and y loaded
before the angles' copy), and the struct copies' `$t2`-`$t5` (here
`$t1`-`$t4`). A pointer to the turn matrix (`MATRIX *pm = &r`, the
permuter's idea) gives the original's structure there (38 runs) but moves
every register after it.


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `CrashBody::Contact`: 563/173 -> 563/167: `k = ... >> 12; k <<= 12;` and
  `VecDiv(&c, n)` in a `do { } while (0)`.
- `CrashBody::Move`: 588/374 -> 399/259: `MatRotationSV_18(&m, &o->m_10)`, the
  `CollEdge::Direction` call and `o->m_D4.y -= 0x7F8` in `do { } while (0)`s.
  A swap of `VecShlTo(&t, ...)` after the `VecCopyL18(&c, &t)` that
  reads it was offered and dropped.
- `CrashBody::Collide`: no variant better (18/18).

### Second batch

- `CrashBody::Move`: 399/259 -> 365/217, the four `VecShlTo` calls
  through a `void` alias (`VecShlToV`, `tools/sweep.py ret`):
  chunk_68 defines it returning its output, and this caller doesn't use
  it.

## Group 2l, wave 4

`tools/try_func.py --fields` on the three parked functions: no wrong
members. `CrashBody::Contact` and `CrashBody::Move` differ in which stack
addresses are kept in registers (the offsets 4 to 0x1C through other
bases) and in one more store of `m_60.t[1]` (0x74).

- `CrashBody::Collide` matches: the push's per-axis maximum written out,
  `acc.x = Abs18(a.x) > Abs18(acc.x) ? a.x : acc.x;`, where the `Max18`
  inline taking `(acc.x, a.x)` put the old and new values in swapped
  registers (18 off, registers only).

## Group 2m, wave 4

`CrashBody::Contact` (128 aligned): its three `for (i = 0; i < n; i++)` loops
over the points with counters of their own (each, in pairs, all three)
are worse (131 to 153 aligned).

## Group 2n, wave 4

`CrashBody::Move`: 365/172 -> 342/156 (position / aligned). The two packed
vectors (`Pack18`, three signed 10-bit fields) are read into locals
first (`int x = p.x, y = p.y, z = p.z;`) and then scaled (`u->vx = x *
4;` and so on). The original extracts all three fields (`sll`/`sra`
pairs) before it scales any. With each field read at its store, GCC
extracts and scales them one by one. Both blocks now match
instruction for instruction, including the copy of `y * 4` into `$a2`
for `MatRotation`.
- A greedy sweep (two rounds) found only `VecDivTo` declared `void`
  (154). Other functions in the chunk call it, so that isn't kept.

## Group 2o, wave 4

- `CrashBody::Move`: 156 -> 154 aligned, `VecDivTo` declared `void`.
  Its only C caller in the chunk is this function (the declaration is
  inside its `NON_MATCHING` block; the other callers are still asm), so
  no alias is needed.
- `CrashBody::Contact` (128 aligned): the original keeps `&d`, the shape's
  pivot `c` and `r.t` in saved registers in case 0 (and the matching
  addresses in the other cases), rematerializing `&r` and `&rc`. Our
  `ApplyR18` inline makes pseudos of its `out` and `m` parameters
  instead. The apply written out as a comma expression in
  `VecSubTo`'s argument keeps `c` and `&d`, but makes `&rc` a
  pseudo (256 aligned), so it isn't kept.

### Second batch

`CrashBody::Contact`: the pivot as an inline `Turn18(MATRIX *r, Vec18 *c,
Vec18 *d, Vec18 *t)` (the apply, the add of `t`, the difference into
`d` and its copy into `t`, `rc` its own local) keeps `c` in a saved
register as the original, but the inline's `r` stays a pseudo where `d`
and `t` don't (the opposite of the original), and the frame shrinks by 8
(327 aligned). Not kept. Sweeps (`ret`, `dowhile`, `swap`) on the
current source find nothing.

## Group D5d

`CrashBody::Move` (156 aligned), `--fields`:
`sw 0x0 1/0, lw 0x4 6/7, sw 0x4 5/3, lw 0x8 5/6, sw 0x8 5/3, sw 0x14
1/2, sw 0x18 1/2, sw 0x1c 1/2, sw 0xd4 3/4, sw 0x128 4/2, lw 0x14c 2/1,
lw 0x150 2/1`. In the original, both copies of `&o->m_E8` into the
matrix's translation (Aim18's and the last line's) store through
`$s4 = &o->m_114`, at 0x14, 0x18 and 0x1C. The build stores through `o`
(at 0x128) and through a spilled `o + 0x128`. A `MATRIX *mt = &o->m_114`
used for the MatMul, Aim18's copy and Apply18, and the final copy, fixes
`sw 0x128` (157 aligned). The vy/vz stores still go through the CSE'd
`o + 0x12C` address. Not kept. The frame tells more: the original's
spill slots are `&o->m_E8` (0xD0), `sp + 0x30` (0xD4: the rotation
matrix `m` and later `a`, which share that slot, CSE'd into one long-lived
pointer), `o + 0x128` (0xD8) and a copy of `sp` (0xDC, `sp2`, for the
else branch). The build has only the first two. X1's `u` as `u16`
(140) adds an `andi 0xFFFF` and an `sltiu` where the original has `srl`
then `slti`, so it isn't kept.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`CrashBody::Contact`: 131 to 123 aligned. The kick's matrix (`MATRIX *pr = &r; Kick18(o, &q, pr);`) and the friction vector (`VecMulTo(pf, ...)`) are passed through block-local pointers.

`CrashBody::Move`: 156 to 151 aligned. `VecDivTo` is called as `void`, and the damped speed is passed to `VecCopyL18` through a block-local pointer. Doing the same for `&o->m_148` and `&pos` gives 150, with the position count going from 279 to 400, so it isn't kept.

## Group X3: correctness audit

Every parked function's loads and stores, immediates, relocations and
call arguments were compared with the original's by script.

`CrashBody::Contact`: 123 to 121 aligned. Fix: the original narrows both
angles passed to `QuatFromAxis` to `short` (`sll`/`sra` by 16 before the
`jal`), as chunk_42's caller does. The C passed them as `int`. Now
`(short)(0x1000 - (k & 0xFFF))` and `(short)k`. The values fit in a
short, so the result is the same, but the types now agree with the
original. Its other `--fields` differences (0x14 to 0x1C against 0x74,
and 0x4/0x8) are the same addresses reached through another base
(`o + 0x60` in the original).


## Group D21: register pins (nothing kept)

- `CrashBody::Contact` (121 aligned): case 0's pivot keeps `&o->m_44`, `&d` and
  `r.t` in `$s1`, `$s0`, `$s2` and builds `&r`, `&rc` and `&n.t` again at
  each use; here `&r` and `&rc` are kept in saved registers (they pass
  through `ApplyR18`'s pointer parameters). Pinning `&o->m_44` to `$s1`
  around the call: 118, nothing else moves. Written out without the
  inline (`VecRotate(&r, c, &rc); VecAdd(&rc, t); VecSubTo(&d, c, &rc);`),
  plain 123, through block-local pointers (pinned or not) 240-276 (the
  parameter moves to `$s5`), through a new inline taking `r` 115 (`&r` is
  still kept). The other differences are structural (`Kick18`'s `SAdd18`
  loads in another order, 0x4DC), so this needs the shape first.
- `CrashBody::Move` (151): the frame is 8 bytes smaller than the original's
  (0x100 for 0x108), so the stack slots differ throughout; not a pin
  problem.

## Group D23

`CrashBody::Move` 151 to 143 aligned, the frame now 0x108 as the
original's. The original keeps the aim's two sums (`Aim18`'s `f` at
0x88 and `g` at 0x98) in `$s1` and `$s0` and the caller's `e` (0x20) in
`$s3`, and spills four values at 0xD0-0xDC where ours spilled two:
`Vector3 *pf = &f`, `*pg = &g` (declared at their first use in
`Aim18`), `Vector3 *pe = &e` passed to it, and `MatRotationSV_18` without
its `do { } while (0)` give four spills and the frame. The four aren't yet
the original's: it spills `&o->m_E8`, sp+0x30 (`a`, set right after the
matrix copy, not at the rotation's call), `&o->m_114.t` and the copy of
`sp`, and keeps `&o->m_114` in `$s4`; ours keeps sp+0x30 in `$s4` from the
rotation's call and spills `&o->m_114` instead. The original's `$s3` is
sp+0x20 from the fall's first call (`Fall18`'s `b`, the same slot as
`e`): written as a block instead of the inline, that address is kept from
there as the original's, but the block's slots move the matrices to 0x50
(168-174).

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`CrashBody::Move`: still 143 aligned, 566 to 460 by position, without the `do` around `o->m_D4.vy -= 0x7F8`. The other `do` is still needed.

## Group D32

`CrashBody::Contact` 121 to 115 aligned (604 to 523 off by position), still
parked. Case 0's pivot through an inline taking the rotated point's
buffer as a parameter, `PivotU18(&o->m_44, &d, (Vector3 *)r.t, &rc,
&r)` (`VecRotate(r, c, rc); VecAdd(rc, t); VecSubTo(d, c, rc);`): `c`
stays in `$s1` and `&rc` is built again at each call, as the
original's. With `rc` a local of the inline (`PivotT18`) it is 123, and
with the copy into `r.t` inside the inline too, 115 or 123. The same
inline in `PIVOT18` (the other three pivots): 244. Left in case 0:
`&r` is kept (the inline's `r`, which CSE then uses for `MatMul`) and
`&d` and `r.t` are built again, where the original keeps `&d` in `$s0`
and `r.t` in `$s2` (for both `VecAdd`s) and builds `&r` again; a comma
expression in `VecSubTo`'s argument instead (`(VecRotate(&r, c, &rc),
VecAdd(&rc, t), &rc)`) is 123.

## Group D34

`CrashBody::Move` 143 to 134 aligned (460 off by position, 611 built for
609), still parked.

- The rotation matrix's translation cleared as one chained assignment
  (`m.t[0] = m.t[1] = m.t[2] = 0;`): the original stores `t[2]` first
  (140).
- `Fall18(o, sp)` taking `o` and adding into `&o->m_E8` itself: the
  address is then made after `VecShrTo`, where the original makes and
  spills it, and the `m_D4.vy` store goes into `VecMulTo`'s delay slot
  (134).

Tried: `Fall18` taking its `b` from the caller (`&e`, `e` moved to the
function's scope) keeps `sp+0x20` in `$s3` from the first call as the
original's, but `e` then takes 0x10 and the frame shrinks by 8 (214);
the same through a nested inline taking `&b` or `&a, &b`, or `b` through
a pointer local (`pb`), is folded back (134-138). `&o->m_114` through a
`MATRIX *mt` for the copy and `MatMul`, or for the aim's last two
statements: no change. The abs tests as an inline (`s = x >> 31; (x ^
s) - s`, or `x ^= s; x -= s`): no change; the original keeps the field
in `$v1`, the sign in `$v0` and tests into `$a0`. Left: the copy of
`sp` the original spills at 0xDC for the `else` branch (ours is copy
propagated away), `&o->m_114` in `$s4` and `sp+0x30` spilled (ours the
other way), and the abs tests' registers.

## Group D34b

`CrashBody::Move` still 134 aligned (460 off by position, 611 built for
609), still parked. Tried for the copy of `sp` that the original keeps for
the `else` branch (no register: stored at 0xDC by `sw $s5` at 0x78, the
`else` branch's four calls each reload it with `lw $a0, 0xDC($sp)`):

- `OPAQUE(sp2)` after the copy, or before the first statement: the copy is
  kept and spilled, but the asm needs it in a register, so a move comes
  first (`addu $t2, $s5`) and the slot is 0xD0 (157, 612 built). Inside the
  `else` branch: 143. `OPAQUE(sp)` before the copy: 162. `KEEP_LIVE(sp2)`
  at the end: 169 (it doesn't stop copy propagation).
- `Vector3 *volatile sp2`: 265 (a stack variable, stored and loaded at
  every use); declared in the `else` branch, 141. `sp2 = &o->m_D4` (CSE
  makes it the same copy): 134, no change.

The original's spill is what reload does to a pseudo that got no register:
the copy insn becomes the store from `$s5`, and each use a load. So the
copy has to survive to global alloc as a plain `set` of a pseudo set once
(no asm on it), and lose its register there. What keeps GCSE's copy
propagation from replacing its uses in the original is still open: a source
set again on some path would, but `sp` is set once.

## Group D39 (notes, nothing kept)

`CrashBody::Move` (134 aligned). The copy of `sp` the original spills at
0xDC can come from GCSE's PRE: with the `else` branch written with
`&o->m_D4` (no `sp2`), its first `o + 0xD4` survives CSE (the branch is
off CSE's followed path), PRE finds it redundant and puts a copy of
`sp` after `sp`'s set, but the last copy-propagation pass then folds
that copy back into `sp`, set only once. A second `sp = &o->m_D4;` at
the top of the `(u8)(o->m_16C - 4) < 2` branch (also off CSE's path, so
not deleted as a no-op) stops that: the copy survives, gets no register
and is stored from `$s5` at 0x78 in the first branch's delay slot,
exactly the original's `sw $s5, 0xDC($sp)`. But there the second set is
the redundant one, so the copy serves the turn's four uses and the
`else` keeps `$s5`, the original the other way round (141 aligned).
The same set at the `hit` block's start, after `turn:`, before either
`m_168` test, at the end of that branch or in the `else` itself (with
`sp`, or `sp2` set there): no copy, or `sp` itself spilled (133-165).
`Bounce18`, an inline taking the `else`'s pointer (`&o->m_D4` or `sp`):
no copy (134-136).

`CrashBody::Contact` (115 aligned), case 0's pivot. The original's
`&r` (sp+0x80) is built again at each call and `&rc` too, while `c`,
`&d` and `r.t` sit in `$s1`, `$s0` and `$s2`. Each call's `&local`
argument is its own pseudo at expand, and CSE merges the equal ones, so
ours keeps one for `&r` from `MatRotationSV_18`'s call to `MatMul`'s;
a pseudo for such an address that gets no register is rebuilt at each
use (that is how `&rc` comes out, as the original's). `PivotU18`'s
`d`, `t` and `c` copied into locals pinned to `$s0`, `$s2`, `$s1`:
those three right, but `&r` then takes `$s3` (113 aligned, 917 built),
so the original can't have had a pseudo for `&r` across the calls at
all. `PivotU18`'s parameters in all 120 orders: 115 each. Written out
(`VecRotate` in the case, an inline for the add and difference):
122-123. A `do { } while (0)` around `MatRotationSV_18`'s call, the
translation's zeroing or `MatMul`: 114-123. Kick18's `SAdd18` (the
original loads the spin's `vx`, `vy` above the angles' copy): its
operands swapped or loaded first, or written out in `Kick18`: 115-146.

## Group D50 (notes, nothing kept)

`CrashBody::Contact` (115 aligned), case 0's pivot. The whole case written as
an inline taking `o` (`Case0_18(o)`: `r`, `d`, `rc` and `n` its locals,
`c = &o->m_44` and `t = (Vector3 *)r.t` pointer locals, the pivot written
out: `VecRotate(&r, c, &rc); VecAdd(&rc, t); VecSubTo(&d, c, &rc);`) gives
the case's addresses as the original's: `&r`, `&rc` and `n`'s built again
at each call, `c` kept from after `MatRotationSV_18` and `t` from after
`VecRotate`, each in a saved register. As the case's own block, CSE gives
`&r`'s three uses one pseudo (the inline `PivotU18`'s `r` too), which takes
`$s0`. Two things are still off. `&d` isn't kept: through a pointer local
or a parameter it is folded into `VecSubTo`'s argument (the original keeps
it in `$s0`, set before `VecRotate`, with that one use). And the frame is
8 bytes smaller (0x178), which moves every stack slot after it: 183
aligned. With `d` passed in from the case's block (`Case0_18(o, &d)`), the
frame is the original's, but the inline's locals take other slots (`r` at
0xE0): 173-197. A lead for `&d`: a pseudo set once to a stack address and used
once is what `update_equiv_regs` moves down to its use (it has a
`REG_EQUIV`). The original's `$s0` is set to six stack addresses across the
cases (`sp+0x60`, `sp+0xC0`, `sp+0xF0`, ...), so `&d` may be one pointer
variable of the function's, set in several cases, which gets no `REG_EQUIV`
and stays where it is set. Not tried. Declared `T *const`, `PivotU18`'s parameters change
nothing (115). Pointer locals for `d` and `r.t` with `PivotU18` as it is:
119-122; the pivot written out in the case with them: 248.

`CrashBody::Move` (134 aligned): the plain-read sweep found nothing. Tried:
the bike read at each use instead of `bk`, the `else`'s `sp2` as `sp` or
`&o->m_D4` (all 134), the turn's first `VecSub` on `&o->m_D4` (134), and the
landing table's `c` read at each use (150).

## Group D53: `CrashBody::Contact` (115 to 111 aligned)

Still parked, now at the original's length (914 built for 914). Case 0 is
`Turn0_18(o, &r, &d, &rc)`: D50's whole-case inline (`c` and `t` pointer
locals, the pivot written out) with the case's `r`, `d` and `rc` passed in
and only `n` the inline's own. As an inline, `&r` and `&rc` are built
again at each call and `c` and `r.t` kept in `$s1` and `$s2`, as the
original; with `r`, `d` and `rc` the case's, the frame is the original's
0x180 and every slot in place (D50's inline with all four its own: 0x178,
183 aligned). Each other split of the four between the case and the
inline is worse (127-210).

D50's lead for `&d`, tried: a function-level `Vector3 *dv` set to `&d`
(once) stays a pseudo where it is set, kept in a saved register to the
`VecSubTo`, as the original's `$s0`. With `PivotU18` as it was, `&d` kept
but `&r` too (117-118; `dv` also set to `&nrm` in case 2, so set twice:
128). With `Turn0_18`, `dv` passed in by reference or set in the case
before the call: every instruction of the case as the original's, but `dv`
and `c` the other way round (`$s1`, `$s0`), 110-111 at 915 built; `dv`'s
set in a `do { } while (0)` or moved (before `c`, after the zeroing, before
`VecRotate`): 110-120. The parked C has no `dv` (111 at the right length,
no workaround): `&d` is folded into the `VecSubTo`'s argument there, and
the case is two instructions off.

## Group D57 (notes, nothing kept)

`CrashBody::Contact` (111 aligned).

- Case 0's `&d` through a function-level `Vector3 *dv`, set in
  `Turn0_18` through a `Vector3 **` parameter (`*dv = d;`, then
  `VecSubTo(*dv, c, rc)`): case 0 is the original's instruction for
  instruction but `dv` and `c` swap `$s0`/`$s1`, 111 aligned at 915
  built (the extra instruction is elsewhere). The set's place in the
  inline doesn't matter (each of seven: 111): `dv` crosses calls, so
  sched moves its set above `MatRotationSV_18`'s `jal` (it lands in that
  call's delay slot) wherever it is written. `VecCopyL18(t, *dv)` as well:
  109.
- The original's case 2 keeps the kick's matrix in `$s2` from before
  `QuatMatrix` to `MatMul` (as case 1's `pr`), `rc` (0x130, the spin's
  slot reused) in `$s0`, `d` (0x120) in `$s1` and `r.t` in `$s3`, and
  builds `n.t` (0x134) at both of its uses: the same shape as case 0's.
  Case 2 through a `MATRIX *pr = &r;` for `Kick18`, `SpinM18` and a
  `PIVOT18P` macro written as `Turn0_18`'s body (`t` a pointer local):
  the kick and `QuatMatrix` regions align, `rc` takes `$s0`, but `n.t`
  is kept in `$s0` (CSE shares it between `VecRotateGte` and `VecAdd`),
  and the count stays at 111; cases 1 and 2 both: 119; the default case
  too: 243. As an inline (`Pivot2_18`, the blocks' locals in it), which
  in case 0 builds such addresses again at each use: 151-154 (the frame
  changes).
- The lead: case 2's (and case 1's) pivot written as an inline whose
  locals keep the original's slots, as D53 did for case 0 by passing
  `r`, `d` and `rc` in from the case.
- Tried for that lead: the pivot split in two inlines, `PivA18(r, c, d,
  rc)` (returning `t = r->t`) and `PivB18(o, r, n, t)`, called in two
  blocks of the case (`{ Vector3 d, rc; t = PivA18(...); } { MATRIX n;
  PivB18(o, pr, &n, t); }`, so `d` and `n` share a slot as the
  original's). In case 2 with `pr`: its pivot's opcodes align with the
  original's (`n.t` built at both uses), 114 at 914 built (the registers
  around it off); case 1 too: 117 at 913; the default case too: 110 at
  911; case 2 and the default case: 107 at 912. Not kept: each is shorter
  than the original or worse, but the default case's 4 suggest its pivot
  is this shape, with something else (two instructions) still missing.

## Group D61: `CrashBody::Move` (134 to 104 aligned)

Still parked, 610 built for 609.

- **The rotation through an inline.** `RotSV18(&m, &o->m_10)` (a one-call
  inline): `&m` (sp+0x30) is passed fresh to `MatRotationSV_18`, as the
  original's. Written in place, it came from the pseudo for the aim's
  `&a` at the same slot, which then took `$s4`. Now `&o->m_114` takes
  `$s4` and sp+0x30 is spilled at 0xD4 after the matrix copy, as in the
  original (110).
- **The product's translation.** `TAddO18(n.t, o->m_114.t, o)`
  (`VecRotateGte`, then `VecAdd` of `o->m_80.t` built in the inline):
  `n.t` and `m_80.t` are passed fresh, as the original's, and
  `o->m_114.t` comes from the caller's spilled pseudo (0xD8). Taking
  `m_80.t` as a parameter keeps it in `$s0` (109); taking `&n` costs an
  instruction (130).
- **The turn's slots.** `Vector3 b, a;` puts `b` at 0x60 and `a` at 0x70,
  as the original's (106). Without the `pb` pointer for the copy: 109-111.
- Tried: the fall written in place (`{ Vector3 a, b; ... }`, `b` through
  `pb` or not) gives sp+0x20 in `$s3` from the first call, as the
  original's, but the freed `a`/`b` slots aren't reused whole, so `m`
  moves to 0x50 (166-173).
- Left: sp+0x20 in `$s3` across the fall, the `else` branch's spilled
  copy of `sp` (D34b/D39), the aim's `hit = 0` and the registers around
  it.


## Group D63: `CrashBody::Move` (104 to 99 aligned)

Still parked, 612 built for 609 (the landing's region now has the
original's length; the other differences are in the fall and the aim).

- **The landing's test.** `if (c == 2 && hit == 1) { } else if ((u8)(o->m_16C
  - 4) < 2 && hit == 1) { } else { ... }` instead of `if (!(...) &&
  !(...))`: the `2` is kept in `$a1` (set in the `m_189` test's delay
  slot) for `c == 2` and `hit == 2`, and the `c == 2` arm comes first,
  as the original's. That region now matches. `(c != 2 || hit != 1) &&
  (...)` and `!(A || B)`: 104, no change.
- Tried, no change (99): `hit = 0` in four other places, `sp2` set in
  the `else` branch, `sp2 = &o->m_D4` at the top or in the `else`, the
  `else` on `&o->m_D4`. D39's second `sp = &o->m_D4;` at the top of the
  turn branch: 106. The branches swapped (`>= 2` first), with or without
  that set there: 114. Aim18 given `&e` instead of `pe`: 217.
- **sp+0x20.** The original's `$s3` is the fall's `b` and also the aim's
  `e` (both at 0x20): `addiu $s3, $sp, 0x20` at the fall, used again at
  the aim's `VecCopyL18(e, pf)`, and set again for the hit block's `e`.
  So one pseudo for `sp+0x20` lives from the fall to the aim. Ours builds
  it at each of the fall's calls, and the aim's `pe` is a pseudo of its
  own (`$s1`). A `Vector3 *pb = &b` in `Fall18`: 99; with `KEEP_LIVE(pb)`
  or `OPAQUE(pb)`: 101-103. Lead: a single function-level `Vector3 *`
  for 0x20, set at the fall and passed to both the fall and the aim
  (D34's "Fall18 taking b from the caller" kept `$s3` but moved the
  frame).

## Group D65 (notes, nothing kept)

`CrashBody::Move` (99 aligned, 612 built, unchanged). The lead was one
pseudo for sp+0x20, serving as the fall's `b` and the aim's `e`.

- **What the original's `$s3` is.** The aim's `f = *e` and `ZeroT18`
  stores use `0x24($sp)`/`0xC4($sp)`, while its calls take `$s3`/`$s2`.
  So the original's pointer is a pseudo whose value CSE knows is
  frame+0x20, not an opaque one: the field stores fold to sp-relative,
  and the call arguments keep the register.
- **Why `Fall18`'s `pb` is never a register.** With `-da`, the
  integrated body already has `(set a0 (plus vsv 16))` at each call:
  integrate.c's constant equivalences put `&b`'s value in place of the
  inline's local pointer. The `pb` set is then dead and jump deletes
  it. Any pointer to the fall's `b` has to be set in the caller's own
  RTL, or made opaque (`OPAQUE(pb)`: `$s0` in the fall, 99).
- **The fall in place** (a caller block with `Vector3 a, b`, `pb` or
  not; or one 32-byte `struct { Vector3 a; int pad; Vector3 b; }` so
  that `b` stays at 0x20; `Vector3 ab[2]` puts `b` at 0x1C and shrinks
  the frame, 215): sp+0x20 is in `$s3` from the first call, as in the
  original. But the block's slots aren't reused by the turn's `n`: `n`
  goes to 0x30 and `m` to 0x50 (159). Only the inline's frame, one
  temp slot, is reused whole.
- **`Fall18` returning `&b`** into a caller pointer `p20`, passed to
  `Aim18` as its `e`: the aim takes `$s3` (374 by position, from 499;
  100 aligned). But it hands the aim a dead inline's storage, so it is
  not kept. With `p20` unused and `pe = &e` as before, CSE doesn't
  merge the two addresses: 99.
- Left as it was: the fall's three uses of sp+0x20 through one register
  while the frame stays the original's, the `else` branch's spilled
  copy of `sp` (`sw $s5, 0xDC($sp)` in the `m_189` test's delay slot),
  and the aim's registers.

## Group D70 (notes, nothing kept)

`CrashBody::Contact` (111 aligned, unchanged). Which priority swaps D57's
`dv` and `c` (`$s1`/`$s0` against the original's `$s0`/`$s1`):
`tools/regprio.py --local` shows case 0's pointers are local alloc's
(block 27, they live in one basic block): `c` 2308 (3 references, 13
long), `r.t`'s `t` 1364, `dv` 1333 (2 references, 15 long), each taking
the lowest free saved register in that order. `dv`'s set is hoisted by
sched1 (which runs before local alloc) into `MatRotationSV_18`'s
arguments, so it lives from before that call; even at the original's
place (just before `VecRotate`, 9 long) two references give 2222, under
`c`'s 2308, so the original's `dv` has more references than ours.
- `VecCopyL18(t, *dv)` as well (D57's 109): `dv` 4 references, 3478,
  ahead of `c`: `dv` `$s0`, `c` `$s1`, `t` `$s2`, all three the
  original's, 109 aligned. Not kept: 915 built for 914, and the copy's
  second and third loads go through `$s0` (`lw $v1, 0x4($s0)`) where the
  original's are all `sp`-relative (the first one CSE folds).

## Group D74: `CrashBody::Contact` (111 to 72 aligned)

Still parked, 914 built for 914.

- **Case 0's `&d` in `$s0`.** D70's `dv`/`c` swap came from where `dv`
  was set: passed to `Turn0_18` (or set through a `Vector3 **`), its
  value is the inline's argument copy, set before the body and so before
  `MatRotationSV_18`'s call (reorg puts it in that call's delay slot);
  15 long, under `c`. `KEEP_LIVE` on it: on `*pdv` it puts `dv` in
  memory (917-920 built); on a by-value `dv` two of them give the
  original's registers (107) but the set stays before the call. With the
  rotation called from the case through a one-call inline (`Rot0_18(&r,
  o)`, so `&r` is still built fresh; written plainly, CSE keeps `&r` in
  `$s1`: 116) and `dv = &d` after it, the set is the original's and `dv`
  ahead of `c` with no `KEEP_LIVE`: case 0 matches (105). `dv` can be the
  case's own. A `DELAY_SLOT_BARRIER` after the call doesn't help (the set
  is already above it in the RTL).
- **The default case's pivot** as two inlines in two blocks: `PivA18(&r,
  &c, &d, &rc, dw)` (zeroing r.t, `VecRotate`, `VecAdd`, `VecSubTo(dw,
  ...)`, the copy, returning `t = r->t`) and `PivB18(o, &r, &n, t)`, after
  `Rot0_18`. `d` and `n` share 0xC0 as the original's, `dw` in `$s1` and
  `t` in `$s2`; alone it moves `o` from `$s4` to `$s3` (215), since our
  tail used fewer saved registers.
- **The tail.** The original keeps `&a`, `&b`, `&c`, `&d` in `$s2`, `$s0`,
  `$s1`, `$s3` from the block's top, and `&o->m_60` in `$s5` (the
  translation read and written as `0x14($s5)`..). Pointers `pd`, `pc`, `pb`,
  `pa` declared in that order at the top (90 in `a`..`d` order, 82 in
  this one), `MATRIX *m = &o->m_60` with the copies as field accesses
  through `m` (75; with `VecCopyL18` or a struct copy through `m`:
  241-355), and `k = len * k; k /= 25;` (the product in `k`'s `$s0`, 72).
- Left: cases 1 and 2 (each one instruction off around `Kick18`'s angle
  add, where the original reads `o->m_08.vx`/`.vy` before the angles'
  copy). Case 2's pivot through `PivA18`/`PivB18` with `pr` (75, 19 runs
  out of place from 24): the original builds `&pts[0]->m_10` again at
  each use and keeps `rc` (0x130) in `$s0`, `dv` (0x120) in `$s1`; the
  inline's `c` parameter is kept in a register instead. Case 1 the same
  way: 82.

## Group D74: `CrashBody::Move` (99 to 67 aligned)

Still parked, now 609 built for 609.

- **sp+0x20 from the fall to the aim.** `Fall18(o, sp, &p20)` sets
  `*pb = &b` and passes `*pb` to both its calls: the caller's pointer
  (D65: a pointer of the inline's own gets integrate's constant), so
  sp+0x20 is one pseudo in `$s3` from the fall's first call, and the
  aim's `p20 = &e` (the same slot) keeps it (CSE): 96, 611 built. With
  the aim's `pe = &e` left as it was: the same.
- **m_114's translation through its matrix.** The original stores the
  aim's and the end's translation as `0x14($s4)`.. off `&o->m_114` (kept
  in `$s4` for the aim's `Apply18`); `VecCopyL18((Vector3 *)o->m_114.t,
  ..)` made `m_114.t` a pointer of its own, spilled at 0xD8 and reloaded.
  `SetT18(&o->m_114, v)` (three loads, then three field stores through
  the matrix) at both: 67, 609 built. Written in the aim with a
  `MATRIX *mt` and stores of `pe->vx`..: 82; with the loads first: 73.
- Tried: `Vector3 *pn = &o->m_148` before the collision test (the
  original sets `&o->m_148` in the `bne`'s delay slot, common to both
  arms): 84.
- **The `else` branch's copy of `sp`.** `-da` shows `sp2` is gone after
  CSE (cse follows the jumps into the `else` and replaces it by `sp`), so
  nothing later (GCSE's copy propagation, global alloc) sees it. A second
  `sp2 = sp` (at the top, at the `hit` block's start, in the `else`), a
  dead `sp2 = 0` or `sp = 0` at the end: all 67, no change. Left: that
  copy (the original stores it at 0x78, in the first branch's delay
  slot, where ours has the fall's `addiu $s3, $sp, 0x20`) and a few
  schedule differences in the collision and hit blocks.

## Group D74b: `CrashBody::Contact` (72 to 0 aligned, matched)

- **Cases 1 and 2's pivot as the default case's.** `PivS18(&r, pts, &d,
  rc, dw)` (VecRotate, VecAdd into r.t, VecSubTo, the copy, returning
  r.t; SpinM18 has already zeroed r.t) and `PivB18` in a second block,
  with `dw = &d` set in the case: d and n share a slot, d's address and
  r.t's in saved registers. The contact point is written `&p[0]->m_10` at
  each use inside the inline, so it's read again from `pts[0]`, as the
  original's (a `Vector3 *c` parameter is kept in a register). Case 1:
  72 to 63.
- **Case 2's addresses.** The original keeps `&r` (QuatMatrix to MatMul)
  and `&rc` in saved registers: the kick called through a block-local
  `MATRIX *pr = &r` (as case 1 already was) and `rc` passed as a pointer
  set in the case (`pc = &rc`, after `dw`). With both, case 2 matches;
  either alone 15 or 8.
- **The angles' registers.** Case 1: `k /= pts[0]->m_28; k = (k << 12) /
  12868;` (63 to 51). Case 2: `k = dot * 0x66 >> 12 << 12;` with the rest
  in QuatFromAxis's argument (`0x1000 - ((k / s << 12) / 12868 & 0xFFF)`),
  so the final value is no longer `k` (51 to 39); splitting the steps
  differently, or the subtraction into `k`, didn't.
- **The spin's sum (`Kick18`).** Through `SAdd18(&o->m_08, &d)` the
  inline's `b` was a pseudo for d's address, and CSE reused it for the
  pivot's d (the same slot), whose saved register was then set in the
  kick (`OPAQUE`/`KEEP_LIVE` on `dw` changed nothing: it was the earlier
  pseudo). Written in `Kick18` with `MatAnglesXYZ(m, &w)`, then `a =
  &o->m_08; x = a->vx; y = a->vy; d = w;` in that block, and `z = a->vz;`
  first after it, then the three adds and stores: x and y load ahead of
  the copy, as the original's (39 to 15). With `a` set before the call
  it's a saved register; `z = a->vz + d.vz` with the adds: 37.

## Group D74b: `CrashBody::Move` (notes, nothing kept)

Still 67 aligned, 609 built. All on the `else` branch's spilled copy of
`sp` (the original stores `$s5` at 0xDC in the first branch's delay slot
and loads it at each of the else's four calls):

- `OPAQUE(sp2)` after `sp2 = sp` (or with `sp2 = &o->m_D4`): the copy
  survives, but as the asm's operand: `addu $t2, $s5` and `sw $t2,
  0xD0($sp)` (another slot), 611 built, 114. `OPAQUE(sp)` instead: 79;
  `sp2` set first and `sp = sp2` after an `OPAQUE(sp2)`: 101.
- `Vector3 *volatile sp2`: a frame slot of its own, 613 built, 263.
- Through inlines: `SetP18(&sp2, sp)` (`*pp = v`), `sp2 = Id18(sp)`
  (returning its argument), `sp` itself set through `SetP18`: all 67,
  unchanged (CSE sees through them).
- `sp2 = sp` in both arms of the `m_189 < -2` test (first or last in the
  arm, or `&o->m_D4` in one): 67, unchanged; so are `sp2 = &o->m_D4`
  before `sp = &o->m_D4` (or `sp = sp2`), and `sp2` from a copy of `o`.
- So whatever keeps the copy apart in the original, it isn't a second
  name for the same address: every plain form is one pseudo after CSE
  and GCSE's copy propagation.


## Group D77: `CrashBody::Move` (67 to 58 aligned)

Still parked, 609 built for 609.

- **Field stores off a pointer that CSE knows.** In this function a
  pointer pseudo whose value CSE knows is `sp+N` (or `o+N`) gets only its
  offset-0 access folded (`find_best_addr` takes the costlier equivalent
  of a bare register); `(plus reg 4)` keeps the register, the costs being
  equal. So where the original stores `0x24($sp)`, `0xC4($sp)`.. the inline
  was given a constant address (integrate substitutes it), and where it has
  `0x148($s6)`, then `0x4($s1)`, `0x8($s1)`, it reads through a pointer.
- **The aim's `e`.** `Aim18(.., &e, ..)` instead of `p20 = &e` and
  `p20`: the copies into `e` fold to `0x20($sp)`..`0x28($sp)`, and the
  calls still take `$s3` (CSE replaces the constant by `p20`, set in the
  fall and holding the same value): 67 to 63.
- **`&o->m_148`.** `pn = &o->m_148` after `CollPos::Move`, used by both arms
  and the hit block's two `VecDotFix`, the second copy
  `VecCopyL18(&n, pn)` (the first stays `n = o->m_148`, the block copy):
  `&o->m_148` and the hit block's `n` now take the original's `$s1` and
  `$s2` (63 to 59). The set in the `if`'s condition: the same. Before
  `CollPos::Move`: 64-82; set again in the hit block: 75-83.
- **The turn's copy.** `VecCopyL18(&o->m_D4, pb)`: the first store folds
  to `0xD4($s6)` and the others use `sp`'s `$s5`, as the original's (59 to
  58). `VecDivToV(&b, ..)` with the copy from `&b` (the original reads
  `0x60($sp)`..`0x68($sp)` but keeps `&b` in `$s0` across `VecDivTo`):
  62-63, `&b` is then built in `$a0` and `&a` moves to `$s0`.
- **The aim's matrix.** The original zeroes `m.t` as `0xC4($sp)`.. and
  keeps `&m` in `$s2` for `MatRotation` and `VecRotate` (ours `$s1`, with
  the stores through it). Passing `&m` itself needs the call inside the
  scratch block: with `MATRIX *mr = pm` for `Rot18` as well, the stores
  fold, `&m` takes `$s2` and the aim's `f` `$s1` (the original's), but
  `t`, `v`, `w` are still live, so Aim18's frame no longer reuses them
  (frame 0x130, 98); with them in a nested block, `m` reuses their slot
  (0x80, 104). Through a wrapper inline holding the scratch block
  (`AimB18`, `*ppm = &m` and a local `pl = &m` passed on): the frame
  stays, but `pl` is not substituted (the stores still go through a
  register) and the scratch's `&t` is no longer one register (96, or with
  `*ppt = &t` for its calls, 96).
- **`r`'s register.** The original keeps `CollPos::Move`'s result in `$v0`
  into the `else` (`sll $a0, $v0, 2`) and the `-1` in `$v1`; ours has `r`
  in `$a0`: the `-1` is local to the test's block, so local alloc gives it
  `$v0` before global alloc sees `r`. `hit = 1` after the call, the offset
  in a local, `r = r * 4 + 0x1C`, the operands swapped: no change or
  worse.
- Left: `r`'s register, the aim's matrix, the `else` branch's spilled
  copy of `sp`, `&b` across `VecDivTo`, and a few schedule differences
  (`l - 10`, the `0xF33` load).

## Group D78: `CrashBody::Move` (58 to 12 aligned)

Still parked, 608 built for 609 (the one missing instruction is the
`else` branch's spilled copy of `sp`).

- **The aim's `m.t`.** D77's rule (CSE folds only a pointer's offset-0
  access to the address it knows) used the other way: `ZeroT18` stores
  through `long *t`, set to `&m->t[0]`, then `&m->t[1]`, `&m->t[2]`, so
  each store is an offset-0 access and folds to `0xC4($sp)`..`0xCC($sp)`.
  `&m` then has three references fewer and takes `$s2`, after the aim's
  `f` (`$s1`), as in the original (58 to 49). Three pointers of their own
  (`t0`, `t1`, `t2`): 210.
- **`r` in `$v0`.** `register int m1 asm("$3") = -1;` and `r == m1`: the
  `-1` was local to the test's block, so local alloc gave it `$v0` before
  global alloc saw `r`, which then got a copy in `$a0`. Pinned, `r` stays
  in `$v0` into the `else` (`sll $a0, $v0, 2`) and the copy is gone (608
  built). Pinning `r` to `$2` instead gets the registers but not the
  `else`'s order (50).
- **`n` from `pn`.** The second copy's first load is `0x148($s6)` in the
  original, the others `0x4($s1)`, `0x8($s1)`: written out with `x =
  o->m_148.vx` and `pn->vy`, `pn->vz` (CSE doesn't know `pn` in the hit
  block, so `VecCopyL18(&n, pn)` read `0x0($s1)`).
- **`&b` across `VecDivTo`.** `pb = &b` set before `VecMulTo`, passed to
  `VecDivToV`, then `KEEP_LIVE(pb)` and `VecCopyL18(&o->m_D4, &b)`: the
  copy reads `b` by name (all three loads `sp`-relative), `pb` stays live
  across the call in `$s0`, and its set goes into `VecMulTo`'s delay slot
  with the `0xF33` before the call, as the original's. `KEEP_LIVE` after
  the copy instead: 46-52 (`&a` and `&b` swap, or a `jal` if `match.h`
  isn't included).
- **The speed tests.** `ABSLT18(v, k)`, a statement expression with the
  field pinned to `$v1` and the test to `$a0` (the sign is left to the
  allocator and takes `$v0`): all four tests take the original's
  registers, and `m_168`'s pointer (live across them) goes from `$a0` to
  the original's `$a1` (42 to 12). Only the test pinned: 38; only the
  field: 26; nothing pinned: 43.
- **The `else` branch's copy of `sp`** (still open). The original's slot
  for it is 0xDC, after the other three spills (0xD0 `&o->m_E8`, 0xD4,
  0xD8): reload numbers spill slots by pseudo, so the copy is a pseudo made
  late, as gcse's PRE makes them (D39). D39's form (a second `sp =
  &o->m_D4;` at the turn branch's top and the `else` written with
  `&o->m_D4`) still gives `sw $s5, 0xDC($sp)` at 0x78 (609 built, 18
  aligned), but the turn's uses get the copy and the `else` keeps `$s5`.
  The second set in either arm of the `r == -1` test, or in the first
  branch (`m_189 < -2`), with the `else` on `&o->m_D4`: no copy (12).
  `__asm__("" : "+g"(sp2))` after the copy: `addu $t2, $s5` and slot 0xD0
  (58). Final copy propagation is path-aware: the `else`'s use of the copy
  is folded back to `sp` unless `sp` is set again on every path to it.
- Tried for `hit = 1` in the `else` arm (the original sets it after the
  moves of `pn` and 14, before the address): after the call, in the `do`,
  in either argument through a comma, the address in a local first: 11-12
  (none the original's place); without the `do`: 58-62. `l = ..; l -= 10;`:
  no change.
- Left: the copy of `sp`, `hit = 1`'s and `l - 10`'s places, and `m_D4.vy`'s
  `$v1` (the original's `$v0`) at the fall.

## Group D78b: `CrashBody::Move` (12 aligned to a match)

- **The `else` branch's copy of `sp`.** In egcs 1.1.2's gcse.c the final
  copy propagation replaces a use of PRE's register `R` (from `R = sp`,
  inserted after `sp`'s set at the top) by `sp` when that copy is
  available at the use's block: no block on any path in between sets `sp`
  or `R`. The copy itself is propagated as a pattern copied into the set
  table, so turning the set it came from into `sp = sp` doesn't stop it.
  So `sp` has to be set on every path to the `else`, in a block before it,
  by something that isn't a register copy: `OPAQUE(sp)` at the end of the
  hit block, before the `m_16C` test, with the `else` written on
  `&o->m_D4` (`sp2` dropped). The `else`'s reads are PRE's copy, which gets
  no register: `sw $s5, 0xDC($sp)` at 0x78 and a reload at each of its
  four calls, as the original's (`-dG`: "PRE: redundant insn ... reaching
  reg is N", then no `COPY-PROP` into the else). A plain `sp = &o->m_D4;`
  there instead becomes `sp = R`, which copy propagation then puts in the
  turn's uses (the copy in `$s5`, `sp` spilled); `sp = sp2` the same.
  Past the asm CSE no longer knows `sp`'s value, so the turn's
  `VecCopyL18(&o->m_D4, &b)` became PRE's too; written out with the first
  store on `o->m_D4.vx` and the others through `sp`, it is the original's.
  12 to 6 aligned, 609 built.
- **`hit = 1`.** After the call, inside the `do` (before its
  `NOTE_INSN_LOOP_END`, which would make it a barrier): the scheduler moves
  it above the call, between the argument moves and the address, as the
  original's (6 to 5). Before the call, the `do`'s `NOTE_INSN_LOOP_BEG`
  makes the insn after it a barrier and `hit = 1` stays first. Without the
  `do`, `pn` and the hit block's `n` swap `$s1`/`$s2`.
- **`l - 10`.** sched1 raised the subtraction (it sets `l`, which combine
  leaves set once: the second `l = VecDotFix(sp, pn)` folds into its use),
  so it was placed below `n`'s address; `OPAQUE(l)` after it sets `l` a
  second time and it comes right after the call (5 to 3). Pinned to `$v0`
  the same; `l` reused for the turn's `u`: the order, but `l` in `$a1`.
- **The fall's `m_D4.vy` in `$v1`.** `VecMulTo`'s call set `$v0` (its
  result, unused) inside the sum's lifetime as local alloc stretches it, so
  the sum took `$v1`. Called as `void` (`VecMulToV`, an asm-label alias, as
  `VecDivToV`): `$v0`, and the function matches.
- `KEEP_LIVE(pb)` (group D78) is no longer needed; `pb` still is (608
  built without it). The old pins (`m1`, the abs tests') still are.
