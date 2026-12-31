# The game's chunk_16: more of the bike (#17)

More functions on the bike (`Bike`, `include/langimg/bike.h`, chunk_09
on):
- the value at 0x500 from a distance added up at 0x504 (the value at
  0x298 each call), by the byte at 0x185 of the motor's entry
  (11 bytes each) indexed at 0x170: for 0, 0x1000 up to 59999, falling to
  -0x1000 by 119999; for 2, rising from -0x1000 to 0x1000 by 119999;
  otherwise 0. Only for the motor kind 0 with the motor's value at 0x16C
  set and the speed above 0x3000 (`CobjetMotoHumain::TyreWear`);
- the bike placed at a position and angles, then reset: chunk_09's
  `CobjetMotoHumain::Place`, chunk_14's `CobjetMotoHumain::UpdateSpeed`, the gear to 0, the gearbox
  to 2, the engine speed from the motor's lowest (0x26), then
  `MotoBase::ResetDrive` (`CobjetMotoHumain::PlaceAt`);
- whether the speed is above the gear's upshift point, never for the
  motor kind 3 (`CobjetMotoHumain::ShouldShiftUp`);
- the bike set from another: its position, its angles from the other's
  matrix (`MatAngles`), the link at 0x1B4 member by member, then
  `CobjetMotoHumain::Place`, the vector at 0x78 (shifted by 5) and the motion at
  0x5C8, and `MotoBase::CopyColl` (`CobjetMotoHumain::PlaceFrom`).

One file, `src/langimg/chunk_16.cpp`, 0x80031500-0x80033720. New fields in
`bike.h` (0x61, the link at 0x1B4, 0x500 and 0x504) and `motor.h` (0x16C,
0x170 and the 11-byte entries at 0x185).

6 functions: 4 match, 2 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **The compare written the other way round.** `CobjetMotoHumain::ShouldShiftUp` loads the
  speed before the upshift point: `return b->m_29C >
  b->m_motor->m_upshift[b->m_gear];`. With the upshift point on the left
  the loads and the registers came out the other way.
- **A field read before the stores, unsigned.** `CobjetMotoHumain::PlaceAt` reads the
  motor's lowest engine speed (`lhu`) before its run of stores and stores
  it last: `u16 e = b->m_motor->m_26;` first; read in place GCC loaded it
  after the stores, and a `short` gave `lh`.
- **Two stack slots for the angles.** The original copies the angles
  `MatAngles` writes into a second stack slot and from there into the
  bike (unaligned `lwl`/`lwr` copies, at the `SVECTOR`'s alignment):
  `SVECTOR r, a; MatAngles(m, &a); r = a;`, declared in that order for
  the slots (declared `a, r`, 13 off).
- **A struct copied member by member.** The link at 0x1B4 (0x6C bytes) is
  copied with one statement per member (`RacePos::CopyFrom`): words with `lw`/`sw`
  alternating, its two vectors with all three loads first (`VecCopyL`);
  as struct assignments the vectors used `$t0`-`$t2` at fixed offsets.
  chunk_43's `MotoAi::Copy` copies the same link.
- **`CobjetMotoHumain::Turn`** (1350 instructions; splat marks it hand-written for
  `MULSHIFT`'s `sub`, but it's compiled) is written and parked, below.

## Large functions pass

- `CobjetMotoHumain::Drift` (539 instructions, the engine sound channel at 0x4B8:
  its range from the speed and the motor's values at 0x13A and 0x13C, now
  named in `motor.h`, its target by the bike's state, and the wheelie and
  slide flags at 0x4D8-0x4DA) is written and parked, 157 off. The speed
  ratio is clamped into a copy and the state byte read once, as the
  original's loads; the bytes at 0x4D8 are read as a word and a half
  through casts. Left: the original keeps the motor in a second register
  for its high end, clamps the power differently, and has two
  instructions more, which shifts the rest.

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::Turn` | matches | the velocity blended toward the heading; the values at 0x39C, 0x394, 0x3AC, 0xCC (group D41c) |
| `CobjetMotoHumain::Drift` | parked | the engine sound's range and the wheelie flags: the motor's copy kept (reads through `b->m_motor`) but its roles swapped, 22 off aligned |
| `CobjetMotoHumain::TyreWear` | matches | the value at 0x500 from the distance |
| `CobjetMotoHumain::PlaceAt` | matches | the bike placed and reset |
| `CobjetMotoHumain::ShouldShiftUp` | matches | whether it's past the upshift point |
| `CobjetMotoHumain::PlaceFrom` | matches | the bike set from another |

## Group 2g, wave 4

`CobjetMotoHumain::Turn` (1349 instructions) written from the asm and parked:
1078 differ, nearly all registers, 35 short runs out of place. It starts
as `CobjetMotoHumain::Drift` does (the speed ratio clamped, the ratio kept in a
second variable), turns the velocity toward the heading, sets 0x488 and
0x484, the force from the motor's values at 0x120-0x126 and
`CobjetMotoHumain::Wobble`, handles the slide at 0x4DA (eleven steps through
0x51C) and the turn at 0xF0/0xF2, blends 0x470, then the velocity with
0x45C by the motor's 0x128-0x134, and sets 0x3AC, 0x39C, 0x440, 0xF8,
0x394 and 0xCC. The motor's fields at 0x110 (a `short`), 0x124-0x138 and
0x144 are named by their loads in `motor.h`.

- **The tests of the byte fields are `lb`.** 0x2E3, 0x416, 0x4D8 and 0x4DA
  are `u8` in `bike.h` for their other users; read through `S8()` (a
  `*(s8 *)&` cast) they load with `lb` as the original's.
- **GCSE's loads.** The kind at 0x58 and 0xF0/0xF2 come back as `lbu`/`lhu`
  with `sll`/`sra` where a later test reads them again: GCC 2.91's GCSE
  makes the second read available early. Written as plain field reads,
  the original's loads appear.
- **One `sw` for three values.** `b->m_488` is set to 0x1000, 0x1000 - 2d
  or d / 2 through a local stored once (`k -= dot * 2` for the second, `k`
  holding 0x1000), and the zero case stored on its own with a `goto`
  past the shared store, the `!m_149` arm last.
- **The flag from `andi`/`sltiu`.** `ok = f & 8; ok = !ok;` where `ok = (f
  & 8) == 0` gave `srl`/`xori`/`andi` and `< 1` gave `slti`.
- **Copies member by member.** The vectors copied into 0x51C and 0x45C and
  from one stack vector to another load into `$v0`/`$v1`/`$a0`, not the
  struct copy's `$t` registers: `VecCopyL`.
- **Still off:** registers almost everywhere from the bike's register on:
  the original keeps the velocity's address twice (`$s7` and `$s3`, the
  second later reused for a stack vector's address), which spills
  `CobjetMotoHumain::Drift`'s result to 0xA0 (frame 0xD0, here 0xC8); a pointer
  variable `vel2` for it took the shape to 33 runs but didn't give the
  copy. In the shape: 0x45C's address set again after the chain, copies
  of the motor and of its 0x130 for the blend, the doubled ratio's clamp,
  and 0x110 read once here where the original reads it again.

## Group 2h, wave 4

`CobjetMotoHumain::Drift` from 157 off to 39, now 539 instructions, the original's
count:

- **The power's clamp into its own variable**, as the speed ratio's: `int
  c = q < -0x1000 ? -0x1000 : (q > 0x1000 ? 0x1000 : q);`, then `d = d *
  abs(c) / 4096; lo += d;` (the quotient in `d`'s register, as the
  original).
- **The low end of `hi` through `hi`.** `hi = r; hi = hi < 0x800 ? 0x800 :
  (m->m_13C < hi ? m->m_13C : hi);` in both arms, which cross-jumping
  merges into one block as the original's (`if (r < 0x800) hi = 0x800;
  else if (...)` gave another shape, 157 to 77 with this alone).
- **The flag bytes through `S8()`.** The three tests of 0x4D8 and the one
  of 0x2E3 load with `lb` (`(s8)b->m_2E3` loaded `lbu`).
- **The target stored in each arm.** `b->m_4B8.m_08 = 0x333;` in every
  arm, not a local stored once: cross-jumping merges the stores into one
  `sw $v0` at the join, and each arm loads its constant into `$v0` as the
  original. The bike's first `if` tests the kind against 0 with the 0
  arm last (`if (b->m_58 != 0) { ... } else { ... = 0x266; }`).

Left (39): the motor copies. The original copies the motor right after
its load in the `m_58 == 2` and `== 1` arms (`addu $a2, $a0` in the
`m_16C` test's delay slot) and reads its 0x13C (and only that) through
the copy. That is GCSE's PRE: with `b->m_motor->m_13C` for those reads,
`-dG`'s dump shows `PRE: bb 7, insn ..., copying expression 8 in insn 82
to reg 514`, the copy right after the load, and the reloads replaced by
the copy, as the original; but the copy propagation pass after PRE then
replaces the copy by the first register (`COPY-PROP: Replacing reg 514`)
and the code is the same as with `m->m_13C`. Inline functions taking the
motor (the bonus, the whole low end with its 0x13A, the kind from 0x185)
don't make a copy either: an unchanged parameter is the argument's
register, and CSE follows the `m_16C` test past its block. A second
`Motor *` local, a function-scope `m` set in every arm, a reassigned
`m` in the block, `-fno-cse-skip-blocks`/`-follow-jumps` and GCC 2.95.2
don't either. The copy of the ratio `t = r` does survive, its one use in a `mult`
(a `PARALLEL` on MIPS; GCSE's copy propagation probably only rewrites
plain `SET`s). The rest of the 39 is the ratio's registers at the start
and the `$t0`/`$a2` they shift. A permuter run from here (2000
iterations) found nothing.

## Group 2i, wave 4

The motor's copy in `CobjetMotoHumain::Drift` (still 39 off), read from GCSE's
dumps: with `-fno-gcse` the copy is gone (the 0x13C reads reload
`b->m_motor`, 451 off), so it is PRE's. What takes it away is the last
copy propagation (`CPROP ... pass 2`, after PRE), which only replaces
the copy's register where the copy reaches the use's block on every path
and `m` isn't set in that block before the use. A dead `m = 0;` before
`hi = b->m_motor->m_13C;` keeps the copy through GCSE, but then CSE's
second pass makes the copy canonical (it outlives a block-local `m`) and
reads everything through it; with `m` function-scope as well, arm 2 has
the original's shape (the `addu` in the `m_16C` test's delay slot, 0x13C
through the copy), other registers, 49 off. Arm 1 reads 0x120 through `m`
after the copied 0x13C read in the same block, so a dead store can't be
the original's form there; whatever the source was, it sets one of the
two registers between the copy and its use in a way flow deletes later.
Details in docs/matching_techniques.md, "Open problems".


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `CobjetMotoHumain::Turn`: 1078/446 -> 1045/268. The two `VecDivTo` calls
  in the other order (`p90` first; neither reads the other's output),
  `m = b->m_motor` before the `CLAMP16` and `dot >>= 5` in a `do { }
  while (0)`.
- `CobjetMotoHumain::Drift`: 39/36 -> 37/31, `lo = 0` in a `do { } while (0)`.

### Second batch

- `CobjetMotoHumain::Turn`: 1045/268 -> 1045/264, `VecNegTo` (which returns
  its output) called through a `void` alias (`tools/sweep.py ret`).

## Group 2l, wave 4

`tools/try_func.py --fields`: `CobjetMotoHumain::Drift` the same; `CobjetMotoHumain::Turn`
differs in `m_110`'s signedness (`lhu` once where the original reads it
with `lh` twice) and in the `m_45C` copy through `u` (stores at 0 from the
pointer, the original's at 0x45C from the bike): address forms, not
wrong members.

- `CobjetMotoHumain::Drift`, the second `m_4B8.m_08` chain: the original branches on
  `m_58 != 0` to the other cases, the 0x266 store falling through (`bnez`,
  the `m_04` store in its delay slot). Writing the 0 case first (as an
  `if`/`else if` chain, nested, a switch or a ternary) doesn't give that
  layout: GCC then puts 0x266 into the `beqz`'s delay slot and moves the
  store above it (26 aligned in every form, 36 to 44 for the switch and
  the ternary).

## Group 2m, wave 4

`CobjetMotoHumain::Drift` (26 aligned): `hi` read through `b->m_motor` again (in the
`m_58 == 2` arm, and in the `== 1` arm with the ratio's `m_13C` and a
reload of `m` after the slide's test) doesn't give the original's copy of
the motor: CSE merges the loads (26 aligned; 36 with the reload).

## Group 2n, wave 4

`CobjetMotoHumain::Turn` (252 aligned): the clamp of `y` by the motor's `m_110`.
The original reads `m_110` again with `lh`, negates it into the result
first, and branches with the bound in the delay slot. Written lower
bound first (`c = -lim; if (y >= c) { ... }`, with the bound in a local
or read in place) or as a ternary on a local, it gives 250 to 259. The
`lhu` that GCC keeps for the clamp, sign-extending each use, stays in
all of them (`--fields`: `lhu 0x110` 1/0).

## Group 2o, wave 4

- `CobjetMotoHumain::Turn`: 252 -> 244 aligned. The last clamp reads its bound
  through `b->m_motor` again (`CLAMP16(y, -b->m_motor->m_110,
  b->m_motor->m_110)`): it is then loaded again with `lh` at the clamp,
  as the original, where `m->m_110` reused the hoisted `lhu`. The bound
  in a local read through `b->m_motor` is 246; through `m` 252; the
  clamp as an `if`/`else if` chain 259.

### Second batch

- `CobjetMotoHumain::Turn`: 244 -> 241 aligned, `VecPerpY` called through a
  `void` alias (`func_80022D20_void`; chunk_08 defines it returning its
  output, and this call doesn't use it). Found with `tools/sweep.py ret`.
  `dowhile` and `swap` sweeps after it find nothing better.

## Group 3aj

- `CobjetMotoHumain::Drift` (26 aligned): the original lays out the `m_58 == 0` arm
  of the low gear first (`bnez`, `0x266` in the jump's delay slot). Written
  `if (b->m_58 == 0) ... else if (== 2) ...`, GCC puts `0x266` in the
  `beqz`'s slot instead (65 off, 537 built). As a `switch` it is 36 aligned.
  Kept. No sibling: the best opcode ranking is 0.25.

## Group D5

- `CobjetMotoHumain::Drift` from 26 to 22 aligned (37 to 33 off): the `m_58 == 1`
  arm reads the motor through `b->m_motor` at every use, with no local.
  GCSE's PRE then keeps the copy the original makes in the `m_16C` test's
  delay slot (`addu $t1, $a0`), which copy propagation folded back when the
  arm read it through `m`. A sweep over the arm's six reads (each through
  `m` or `b->m_motor`, 63 variants) shows the copy stays only with the `d`
  term's 0x13C and the 0x120 both read through `b->m_motor`; all 16 such
  forms are 22, so the plainest (no local) is kept. The `m_58 == 2` arm's
  four reads the same way (15 variants): 22 or 23, kept as it was. Left:
  in arm 1 the original reads 0x13C (twice) through the copy and 0x120
  through the load, ours the other way round (the load in `$a2`, the copy
  in `$a0`); the ratio's copy `t` in `$t1` for the original's `$a2`
  (`tools/regprio.py`: the arm's motor pseudo, priority 5455, is allocated
  before `t`, 667, and takes `$a2`); arm 2's copy; and the low gear's
  targets laid out with the `== 0` case last.
  - `s` reused for the copy (`s = r;`, the quotient's variable, as the
    original's `mflo $a2` and `addu $a2, $a3` suggest) gives the original's
    shape at the top but the registers one along (`$a3`/`$t0` for
    `$a2`/`$a3`): 32 aligned, and 32 with any of the 63 arm-1 forms.
  - `t` set later, in `do { } while (0)`, declared after the others, `t =
    r = ...`, `t * (...)`: 22 to 46.
  - The low gear's targets through a variable stored once (the original's
    one `sw $v0, 0x4C0` after the arms), as `if`/`else if` with `== 0`
    first, nested, a `switch` or an initialised `v`: 34 to 39 aligned; the
    `== 0` case first with the stores in the arms (`if`/`else if`, `!`, a
    nested `else`, `m_58` in a local first) 22 aligned but 61 by position:
    the `m_04` store goes into the `lb`'s load slot and the `beqz` takes
    `0x266` from the target, where the original leaves the store for the
    `bnez`'s slot.
  - Greedy `tools/sweep.py` from the new form, and a 60-minute `-j4`
    permuter run (base score 825): nothing better. A 60-minute run on the
    old form found only an uninitialised `m` (its other idea, the reads
    through `b->m_motor`, is the change above).

## Group D5b: `CobjetMotoHumain::Drift` (still 22 aligned)

- The `m_58` choice after `lo` (0x266, 0x51E, 0x2E1, 0x400): the original
  tests `m_58 != 0` first with the 0x266 arm falling through (`bnez`, `sw`
  in its delay slot, `j` with 0x266 in its slot); ours branches straight to
  the end with 0x266 in the delay slot (reorg's steal from the target, the
  `sw` already scheduled into the load delay). Written with the 0 case
  first or as `!b->m_58`: 22 still (537 instructions, reorg the same), 32 for the
  `switch` (545 instructions).

## Group D8

#916's finding (CobjetMotoHumain::PoseParts: no local for the motor, every read
`b->m_motor->...`) applied to both parked functions.

- `CobjetMotoHumain::Drift`: 22 -> 3 aligned (33 -> 13 off), in three steps.
  - Every arm reads the motor through `b->m_motor` (arm 2's `m` and the
    `m_58 == 0` arm's `m` dropped as well as arm 1's; the `b->m_state`
    local of the state arm too): 22 -> 18. Arm 2 then makes the
    original's copy in the `m_16C` test's delay slot (`addu $a2, $a0`),
    and in arm 1 the roles come out right: the copy reads 0x13C (both
    times) and the load 0x120, as the original's `$t1`/`$a0`. With arm 2
    alone written that way its `hi` read was cross-jumped into arm 1's
    tail (23); the two arms need each other.
  - The clamped ratio copied back into `s` (`s = r;` before `lo = 0`,
    the arm 1 term `* s /`, no `t`): 18 -> 6. The quotient, the ratio's
    copy and arm 1's constant 2 then take the original's `$a2`, `$a2`
    and `$t0`. Group D5 tried `s = r` with arm 1 alone read through
    `b->m_motor` (32); with every arm read that way it is the fit.
  - The motor's bound in the `m_58 == 0` arm compared as
    `hi > b->m_motor->m_13C ? b->m_motor->m_13C : hi`: 6 -> 3 (the
    `lh`, the `slt` on `$s2` and the `addu` in the delay slot). As
    `m_13C < hi` (before), `hi <= m_13C ? hi : m_13C` (6) or an
    `if`/`else if` (26) not.
  - Left: the low gear's targets (`m_4B8.m_08` when `f` is 0). The
    original tests `m_58 == 0` first (`bnez`, the `m_04` store in its
    delay slot, a `j` to the join with 0x266 in its slot). Written `== 0`
    first in every order of the other two tests (12 chains), nested, as a
    `switch`, a ternary, or with the `m_04` store after the chain: 3 at
    best, GCC branching to the join with 0x266 in the `beqz`'s slot and
    the store scheduled into the `lb`'s load delay. The permuter (30
    minutes from the 3): its best is the `== 0` case first again (as
    `!(b->m_58 != 0)`), the same 3.
- `CobjetMotoHumain::Turn`: 241 -> 205 aligned. The six `m = b->m_motor;` assignments
  dropped and every read written `b->m_motor->...` (no `m` left). One at
  a time they give 219 to 241; all six together 205.

## Group D5e

`CobjetMotoHumain::Drift` stays at 3 aligned. What puts 0x266 in the `beqz`'s
slot is not reorg but jump2 (the `-dJ` dump, after sched2). With `== 0`
first, sched2 still has the original's layout: `bnez` to the other tests,
then `v0 = 0x266`, the `m_08` store and a `j` to the join. jump2
cross-jumps the store into the join. It then applies jump.c's "if (...) {
x = a; goto l; } x = b;" rewrite (`jump_optimize`, just before "If we
have if (...) x = exp;"): `v0 = 0x266` is the insn before the `goto`, and
the next arm's first insn, `v0 = 2` for the `== 2` compare, sets the
same hard register. So it moves `v0 = 0x266` above the `bnez`, inverts
the `bnez` into a `beqz` to the join and deletes the `j`. reorg then
fills the `beqz` from before it with `0x266`, and the `m_04` store is
left in the `lb`'s load slot.

The rewrite needs `temp`, the insn before `x = a`, to be the conditional
jump. In the original it isn't fired, though every register matches
(`$v0` for both the 0x266 and the 2), so something there broke one of its
tests:
- the insn before `x = a` isn't the conditional jump. With `m_04 = lo;`
  written in each arm, the `m_04` store sits between them and the original's
  `bnez` ... `j` with 0x266 in its slot appears (38 off, 6 aligned), but
  the `bnez` then takes the next test's `v0 = 2` from its target and the
  store stays in both arms;
- `x = a`'s notes: only a lone REG_EQUAL/REG_EQUIV of its own value lets
  the rewrite through (ours has REG_EQUIV 614);
- `x = b` setting another register: with the targets in a variable `v`
  stored once, `v` takes `$v1` and `m_58` `$a0`, so the rewrite is
  blocked and the `bnez`/`j` shape appears (17 aligned), but those are not
  the original's registers.
`b->m_58 + 0x266` in the `== 0` arm folds back and changes nothing (3).

## Group D5f

`CobjetMotoHumain::Drift` matches. The jump2 rewrite above needs `x = a`'s notes to
be a lone REG_EQUAL/REG_EQUIV of its value; in the original the 0x266
also had `REG_EQUIV (mem m_08)`, which local-alloc adds to a temporary
stored once when the store can't alias anything in between. Ours didn't
get it: `memref_used_between_p` counts the base register's own
equivalence (b's stack home), and with `$a0` set again for the calls,
alias analysis no longer knows b's base. With `CobjetMotoHumain *const b`
the stack home is unchanging, never aliases a store, every target's
temporary gets the note, and the `== 0`-first chain keeps the original's
`bnez`, then `j` with 0x266 in its slot (the technique is in
matching_techniques.md, "A const pointer parameter"). That left two branch
targets the aligned count ignores: when `abs(m_lean)` fails its bound, the
original goes on to the next `else if` (`!m_braking`, `!m_boost`), so the
bound is part of the `else if`'s condition and only the `m_lastBraking`
/ `m_lastBoost` test is nested.

## Group D14

`CobjetMotoHumain::Turn` from 205 to 185 aligned (1008 off by position, from 1044):

- The slide's term `0x1000 - (m_2EC << 12) / 4000`: the build had
  `/ 1000`, which uses the same magic number with `sra 6`; the original
  shifts by 8 (`/ 4000`). Read the shift after a magic multiply, not only
  the constant.
- The gate `m_488` stored in each arm (`if (m_58 == 1) m_488 = 0x1000;
  else if (throttle) { ... dot / 2 ... 0 } else m_488 = 0x1000 - dot *
  2;`): cross-jumping leaves the one store at the join the original has,
  and the `0x1000` is loaded again in the `beq`'s and `beqz`'s delay
  slots as in the original. A `k` set to 0x1000 first and changed kept the
  constant in a register (no change with `k = 0x1000 - dot * 2` either).
- The clamped factor in a local before `VecMulFix(&w, g)` (the `do` around
  `dot >>= 5` dropped): `&w` then goes in the call's delay slot.
- The steering's `c` in one `MULSHIFT(b->m_424 * 0xB33 / 4096, ...)`: the
  asm's output then goes straight into `c` (194 to 185); as two statements
  the result was copied.

Tried, no better: `CobjetMotoHumain *const b` (the #947 note on
`CobjetMotoHumain::Drift`, 205 either way), the spin arm's copy through `u` or
`&b->m_turnDir` directly, `u` set inside the `else if` arm or each arm,
`&b->m_turnDir` instead of `u` after the join (185 to 204).

Left, read in the dumps (`-da`): gcse's PRE finds the join's `u =
&b->m_turnDir` partially redundant (each arm computes it) and inserts it
at the end of the `m_4DA` arm's else (`PRE: end of bb 72, insn 3736`),
deleting the join's; reorg then fills the `slti`/`bnez` slot with it,
where the original fills it with `&v`'s `addiu` and keeps the join's
`addiu $s5, $s4, 0x45C` (reached by every arm, the abs test's `bnez`
jumping past it with the same `addiu` in its slot). Whatever stops PRE
there (the expression not available at the join on some path) wasn't
found.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `CobjetMotoHumain::Turn`: nine `sub`s, all `MULSHIFT`'s (the first at 0x8003191C). The
  frame is GCC's: `$ra` in the top slot, then `$fp` and `$s7` down to
  `$s0`, stored in that order except for the registers the scheduler moves
  up to before their first write. The epilogue stores through `$s4`, then
  restores it last, as sched2 schedules GCC's RTL epilogue.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D22b: `CobjetMotoHumain::Turn` (no change, 185 aligned)

The opcodes are nearly the original's (19 runs, most of them one
instruction). The registers are off from the first block copy on: every
12-byte copy goes through `$t2`-`$t4` where the original uses `$t3`-`$t5`.
Those are reload's spill registers. Reload takes the first ones no pseudo
uses, so in the original `$t0`-`$t2` each hold a pseudo somewhere. `$t2`
is the motor's copy, `addu $t2, $a2, $zero`: it is made at the m_130
block (in the `bgtz`'s slot) and read for `m_134` under `m_454`. Tried, all
worse (202 to 210):
- the motor in a local before or inside the block, used for `m_134`
- a copy of the block's local made for `m_134` (GCSE propagates it, so
  both share one register)
- that copy pinned to `$t2`. The spill registers then move to `$t1`: the
  pseudo the original has in `$t1` is still missing.

## Group D41: `CobjetMotoHumain::Turn` (185 to 25 aligned)

Group D22b's reading was the lead: every 12-byte struct copy's scratch
registers (reload's, taken from the registers no pseudo uses) were
`$t2`-`$t4` where the original's are `$t3`-`$t5`, so the original has one
more caller-saved pseudo somewhere. It is a copy of the motor's `m_130`
(`addu $t1, $t0, $zero` in the `m_500` test's slot), the divisor of the
blend's `t / z`: `int z2 = b->m_motor->m_130;` read again in the arm and
used for the division gives it, and the motor's copy then takes `$t2` as
the original's (185 to 79). `CLOBBER_REG("$10")` at the top did nearly as
well (83) and is not needed.

Then, read off the diff, each a plain rewrite:

- `lim`: the original scales `g` in place (`g = g * b->m_speed / 40960;`
  under the speed test, `sll $v0, $a1, 1` in both paths), then `lim =
  0x1000 - g * 2; lim = (lim >> 1) + 0x800;` (79 to 42; in one expression
  or three statements 79).
- The speed ratio's clamp on a copy (`rr = r; rr = CLAMP16(rr, ...)`, the
  original's `addu $v1, $s6, $zero` first): 42 to 36.
- The yaw's step in `dl` (the slide, dead by then), not a new `x`: the
  original keeps it in `dl`'s `$s0`; and `dl <<= 4; b->m_yaw += dl;` (the
  shift in place, `sll $s0, $s0, 4`): 36 to 25.

Left (1346 of 1349 built): `u = &b->m_turnDir` is computed three more
times in the original (at the spin arm's and the last arm's uses and at
the join, `addiu $s5, $s4, 0x45C`), where ours computes it at the `m_4DA`
arm's entry (PRE) and reuses it; written without `u` in the last arm, or
`u =` as a statement of its own there: no change. The two `VecDivTo` calls
of the `m_4DA` arm are in the other order in the original (`&p70` from
`&p80` first, then `&p90` from `m_51C`), but swapped the frame is 8 bytes
smaller (`snd` no longer spilled) and every register moves (248): that
order wants the rest of the allocation first.

## Group D41b: `CobjetMotoHumain::Turn` (25 to 2 aligned)

- The three missing `addiu $s5, $s4, 0x45C` were GCSE's PRE: with `u`
  set before the last arm's test (`else if (u = &b->m_turnDir, ...)`)
  and the spin arm's before its `m_spin` test, every path into the join
  but the `m_4DA` arm's slow one had `u`, so PRE found the join's `u =
  &b->m_turnDir` partially redundant, inserted it on that path (our
  `addiu $s5` in the speed test's delay slot) and deleted it at the join
  (`-dG`: `PRE: redundant insn ... reaching reg`). Set in each arm's body
  (after its test) the join keeps its own, as the original. In the spin
  arm `u = ...; n = u;` makes CSE use `u` throughout and jump2 then
  cross-jumps its tail with the last arm's (8 instructions short); `n =
  &b->m_turnDir` alone, the later uses written `&b->m_turnDir`, has the
  original's registers (25 to 21).
- The `VecDivTo`s in the original's order shrank the frame because
  `&p50` and `&p70` then had no saved registers of their own (the
  original's `$s3`, `$s2`, set before `VecMulToK`), which freed one for
  `snd`; pointers `q = &p50; s = &p70;` set before the calls and used in
  the `VecDivTo`/`VecAddTo` give both (the copy into `m_turnDir` still
  from `&p50`): 21 to 10.
- `ok = b->m_motor->m_20 & 8; ok = !ok;`: the motor's pointer had `$v0`
  where the original loads `m_20` into it; the test's value in a block
  local (`int fl = b->m_motor->m_20 & 8; ok = !fl;`) gets `$v0` first in
  local alloc (10 to 2). `ok = b->m_motor->m_20; ok = !(ok & 8);` also
  gives the registers, but combine makes the test `srl`/`xori`/`andi`.

Left: the spin arm's pointer is computed into `$s5` and copied into `$s1`
(`addu $s1, $s5`) in the original, where ours computes it into `$s1`.
That pair is the shape of a PRE copy (`R = expr; n = R`, as with `u`
before the arm's test, where it came with the join's deletion); no form
tried gives it without that.

## Group D41c: `CobjetMotoHumain::Turn` (2 aligned to matching)

The spin arm's pointer is `u`'s: `u = &b->m_turnDir; OPAQUE(u); n = u;`
(match.h), its first use (`VecDotShift`) through `n` and the later ones
written `&b->m_turnDir`, matches. `u`'s pseudo gives the computation the
original's `$s5` (`u` is set again at the join), and the copy into `n`
stays: without the `OPAQUE`, CSE makes `u` the head of the pair (it lives
longer) and the arm reads `u` throughout, its tail then cross-jumped
with the last arm's (1342 built), or, with `u` renamed apart from the
join's so that it dies at the copy, combine folds it into `n = expr`.

The `-dG` dump of the parked C showed where the original's copy is not:
PRE does find the arm's two later `&b->m_turnDir` redundant with the
arm's entry (reaching reg copied from `n`), but the next copy-propagation
pass puts `n` back. Tried before the `OPAQUE` (none 1349 built and
better): `n` assigned again in one or both inner branches (1349 built,
18 aligned: the copy then comes after `VecDotShift`, and `n` crosses it in
`$s0`), the same assignments after the branches' uses, `u` used in place
of `n` in any of the three places, and the join's `u` through a copy of
`b` (CSE and copy propagation take it for `b`, and PRE deletes the join's
as D41b's form did). `KEEP_LIVE(u)` in place of the `OPAQUE`: 13 aligned; an `OPAQUE(n)`
after the copy too: 1; the later uses through `n`: 14.
