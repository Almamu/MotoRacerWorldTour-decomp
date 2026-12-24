# The game's chunk_42: more of a bike's model (#43)

More functions on a bike's model (`Model42`, chunk_43's `Model43`: the
bike at 0x54, its speed at 0x278 and velocity at 0x27C):
- the eight vectors at 0x388 and the values at 0x3E8 and 0x3EC cleared
  (`func_800671EC`);
- the velocity at 0x27C copied from a vector, passed with the value at
  0x454 to `func_80099718`, then `func_8009975C` (with 0x1000) and
  `func_80099898` with the vector at 0x78, the result copied to 0x64, 1 at
  0x308; then the bike's byte at 0x187 set to -3, or 25 at 0x35E
  (`func_80067230`);
- the motion's values reset: 0x1000 at 0x440, the vectors at 0x27C, 0x30C,
  0x318 and 0x164 and some thirty values cleared, 25 at 0x35E, -1 at 0x400,
  the small global `D_800CB42C` cleared (`func_800672F0`, parked).

One file, `src/langimg/chunk_42.cpp`, 0x800653F4-0x800673CC.

6 functions: 2 match, 1 is parked, 3 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `D_800CB42C`, `D_800CB450`, `D_800CB454` and `D_800CB474`.

## Notes

- **A callee's return type.** `func_80067230` matched once
  `func_80099898` was declared `void` (as `include/langimg/cobjet.h` has
  it): declared returning a pointer, GCC scheduled the copy after the call
  differently (4 off, the permuter's find).
- **Parked.** `func_800672F0`: registers only. The original computes the
  address of 0x318 into `$v0` after the stores through 0x27C, and 0x164's
  after storing -1, reusing `$v0`; GCC computes 0x318's into `$a1` at the
  start and keeps -1 in `$v1` (19 off). Taking the first two addresses
  into pointers first gave the same.
- **Still asm.** `func_800653F4` (344 instructions; it walks the models
  linked from this one like chunk_43's parked `func_80068900`, with `$fp`
  and stack spills), `func_80065954` (662) and `func_800663AC` (912), not
  tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `func_800653F4` | parked (wave 5) | each linked bike's target speed and speed: one `s = 0` short (36 off) |
| `func_80065954` | parked (group 3i) | the AI bikes steered along their lanes: 654 of 662 built, the original's frame |
| `func_800663AC` | asm | 912 instructions |
| `func_800671EC` | matches | eight vectors cleared |
| `func_80067230` | matches | the velocity and position set |
| `func_800672F0` | matched (wave 4) | the motion reset |

## Third wave, group 3

- `func_800672F0`: copying `m` into a second pointer used for any range of
  statements, and `m++; m--;` after any statement, gives 16 at best. A
  sweep wrapping each statement in `do { } while (0)` found 7 with it
  around `m->m_400 = -1;`. That isn't applied yet.

## Wave 4 (group 3)

`func_800672F0` matches. With `do { } while (0)` around
`m->m_400 = -1;` it was 7 off: the 25 for `m_35E` still went to `$v1`
before the stores through 0x318's address (gccdump.lreg: its pseudo
gets the block's lowest local-alloc priority). The permuter found the
block boundary that fixes it: the store of 25 in both arms of an
`if (m) { } else { }`, which cross-jumping merges back into one store
but which ends the block before it (2 off). The rest came from 0x164's
address taken into a pointer right after the store of -1
(`v = &m->m_164;`, `VecZero42(v)` at the end), with no `do { }` left.
Neither a `do { } while (0)` around the 25 nor one around the 0x318
vector does it (9 to 19 off).


## Wave 5 (group 3e)

`func_800653F4` (344 instructions, never tried before) is written and
parked 36 off. Like chunk_43's `func_80068900` it walks the bikes linked
from this one (`do { ... } while (KIND == 2 && own != m->m_54)`): each
bike's target speed from its two sections (chunk_41's `func_80065044`,
with the leader's or the camera's limits by the flags at 0x494), then
its speed towards it, by the slope (`func_800650F8`) or, when the bike
is the player's (`mask`), towards the leader.

- **The chunk takes `-fmove-all-movables`**: the original keeps 2 (the
  kind compared at the bottom) and three stack vectors' addresses in
  saved registers through the loop, and reloads -1, 0x400 and 1 through
  `$t0` where they're used (hoisted pseudos that got no register). No
  other function of the chunk changes with it (333 to 61 off).
- The three vectors at function level, with pointers to them set before
  the loop (`Vec42 *pa = &a, *pc = &c, *pb = &b;`), `own` read before
  them and the 2 a local (`int two = 2;`) set first: that gives the
  original's frame (0x80), saved registers and prologue order. Hoisted by
  the flag instead, the pointers came in the wrong order, and pointers
  set inside the loop aren't hoisted at all.
- `1 << m->m_54->m_44` into a local before the `&`: in the test GCC
  folds it into a shift of the mask and an `andi 1`.
- `func_8009975C` called through a `void` alias: the copy after it then
  loads into `$v0` first.
- Left (36): the original sets `s` to 0 twice when the flags have no 8,
  once in the `bnez`'s delay slot and again on the fall-through, and
  computes `f & 0x202` into `$v0`; here the second store is gone
  (reload's CSE knows `$s0` is 0) and the `andi` goes to `$v1`, which
  moves the block's scheduling. An `else s = 0;`, a separate `s1` for the
  block, `s2 = 0` first and `f & 0x202` in a local all gave the same.
  The permuter got to 10 by copying `f` into `s1` before the test, which
  changes what the function does.

## Wave 5 (group 3i)

`func_80065954` (until now asm) is written and parked: each AI bike of the
run from this one (the loop follows `m_1B4`'s links while the owner is of
kind 2 and isn't the first one) steered along its lane of the track. The
track (`g->m_3EC`) has 20-byte sections, each with its points (a position
and the room to each side at 0x12 and 0x13) and, by lane, 32-byte records
(the speed at 0x07, the target speed at 0x0E, bit 7 of 0x0F a stop). The
point ahead is stepped with a macro (`NEXT42`: past the section's end, back
to 0, or from a side section to where it joins the main one at 0x10), once,
three times in mode 2, and on to the next stop while stopping. What
mattered: the loop's invariants written as the original's spills (the
divisor `0x1388000` and five vectors' addresses in locals, as
`func_800653F4` does; `-fmove-all-movables` keeps them), and the three
drifts at 0x19C eased to 0 with a macro storing before its test.

Left (654 of 662 built, all calls in order, the frame right): the repeated
steps (mode 2's and the stop's search) are laid out differently, the
original recomputing each section's address, and the registers that
follow.
