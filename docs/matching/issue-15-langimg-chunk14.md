# The game's chunk_14: more of the bike (#15)

More functions on the bike (`Bike`, `include/langimg/bike.h`, chunk_09
on):
- a value shown as text with its sign (`+` in 0xFF00, `-` in 0xFF, in
  `gTextWork`), from `SpeedInUnits`'s result, through chunk_44's
  `HudList::AddText` for the bike's index at 0x43, unless the game's value at
  0x304 is set or the mode `gGameMode` is 0 or 2 (`RaceEntry::ShowLandingSpeed`);
- the vector at 0x2A0 cut to 0 within 1310 on each axis, its length
  (`VecLength`, in 1/32) to 0x29C, limited to the value at 0x118 when
  the motion at 0x5C8 or 0x5CC has its value at 0x10 set; at 0 the value
  at 0x328 is cleared, 0x324 set and the vector zeroed (`CobjetMotoHumain::UpdateSpeed`);
- the value at 0x328 set (`CobjetMotoHumain::SetForwardSpeed`), or computed from the dot
  product of the vector at 0x2A0 with the one at 0x33C (adjusted by the
  vector at 0x260 or 0x254 by the motion's flags), limited to the value at
  0x29C, with 0x324 set (`CobjetMotoHumain::ForwardSpeed`);
- the vector at 0x354 from 0x330, then `Vector3::TurnSide` for the motor
  kinds 1 and 2 (`CobjetMotoHumain::SteerHeading`); two vectors out from 0x330 through a
  cross product for those kinds, or copied from 0x33C and 0x348
  (`CobjetMotoHumain::GroundAxes`);
- the x of the vector at 0x30C reduced by the value at 0xF4 (clamped to
  ±0x64000, plus the motor's value at 0x48 under conditions) times the
  motor's values at 0x148 and 0x14A, through `MULSHIFT` (`CobjetMotoHumain::AccelPitch`);
- a value at a pointer brought towards 0 by a dot product
  (`CobjetMotoHumain::SlopeDamp`, parked).

One file, `src/langimg/chunk_14.cpp`, 0x8002D700-0x8002F4E4. The fields
it reads are now named in `bike.h` (0x43, 0x328, the game's 0xC4 and 0x304)
and `motor.h` (0x48, 0x14A).

10 functions: 8 match, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **A nested `?:` for a dead zone.** `CobjetMotoHumain::UpdateSpeed` cuts each axis with
  two compares and the value or 0 in the delay slots: `return x < -1310 ?
  x : x < 1311 ? 0 : x;` in an inline function. Written as a range test,
  GCC folded it into one `sltiu`; as `if`s, it kept the value in the
  other register.
- **Two names for one buffer.** `RaceEntry::ShowLandingSpeed` writes the sign to
  `gTextWork` and prints the number after it; splat's `D_800D4799` is the
  same buffer plus 1: `sprintf(&gTextWork + 1, ...)` gave the original's
  scheduling, the separate symbol didn't.
- **An assignment and its result in one statement.** `CobjetMotoHumain::ForwardSpeed`
  stores the shifted dot product to 0x328 before setting 0x324: `b->m_328
  = d = f() >> 5; b->m_324 = 1;`.
- **Pointers to the stack vectors.** `CobjetMotoHumain::GroundAxes` passes two local
  vectors to four calls through pointers set at the start (`Vector3 *pw =
  &w;`), which put their addresses in saved registers before the first
  copy, but copies the last one out by `&w`.
- **Fields by the original's loads.** The motor's value at 0x14A is a
  `short` (`lhu`, then sign-extended), the bike's at 0x3F7 an `s8` (`lb`).
- **`MULSHIFT` matched again** for `CobjetMotoHumain::AccelPitch`, splat's "hand-written"
  function (its `sub`), with the branch for the motor's kind written as
  `if (!b->m_58) {...} else if (b->m_3F7)`.
- **Parked.**
  - `CobjetMotoHumain::SlopeDamp`: registers only. The original keeps the dot product
    in `$v1` and the first branch's result in the same register; GCC
    puts the dot product in `$a2` (20 off).
- **Still asm.** `CobjetMotoHumain::Landing` (822 instructions) and `CobjetMotoHumain::VelocityStep`
  (475), not tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `RaceEntry::ShowLandingSpeed` | matches | a value shown with its sign |
| `CobjetMotoHumain::Landing` | matches | the bike's landing and grip on the ground (group 1u) |
| `CobjetMotoHumain::UpdateSpeed` | matches | the vector at 0x2A0 cut and measured |
| `CobjetMotoHumain::ForwardSpeed` | matches | the value at 0x328 computed |
| `CobjetMotoHumain::SetForwardSpeed` | matches | the value at 0x328 set |
| `CobjetMotoHumain::SteerHeading` | matches | the vector at 0x354 from the heading |
| `CobjetMotoHumain::GroundAxes` | matches | two vectors from the heading |
| `CobjetMotoHumain::SlopeDamp` | matches | a value brought towards 0 (wave 2) |
| `CobjetMotoHumain::VelocityStep` | matches | the velocity stepped: force, drag, grip (wave 6) |
| `CobjetMotoHumain::AccelPitch` | matches | the x at 0x30C reduced |

## Wave 2, group 2: `CobjetMotoHumain::SlopeDamp`

Matches, from 20 off, with the permuter: each new value is stored and
kept in one statement, `t = *p = v - MULSHIFT(...)`, in all four
branches. Written as `t = ...; *p = t;` GCC kept the dot product and the
result in other registers. Three of the four were found by two runs;
with only those three the fourth branch was 9 off.

## Wave 6, group 1d: `CobjetMotoHumain::VelocityStep` matches, `CobjetMotoHumain::Landing` parked

`CobjetMotoHumain::VelocityStep` (475 instructions, the velocity at 0x2A0 stepped) matches
as first written but for four things:
- **A call's result in a local before a struct copy.** `dc = dot(v, &c);
  pc = c; scale(&pc, dc)`: written with the call as the argument, GCC
  copied `c` first.
- **The last sum through a pointer.** `pt = &t; add(&s, ...); add(pt, &s,
  ...)` puts `&t` in `$s0` and `&s` in `$s1`, as the original; with `&t`
  in both calls, `&s` took `$s0`. The same pointer in the grip block before
  it moved its registers the wrong way, so it's only in the last sum.
- **Copies to a field of the bike by its name.** `VecCopyL(&b->m_2AC,
  &b->m_2A0)`, not through the pointers `v` and `&b->m_2AC` held in
  registers: the first word's load and store are then `0x2A0($s4)` and
  `0x2AC($s4)` and the other two through the pointers, the original's mix.

`CobjetMotoHumain::Landing` (822 instructions) is written and parked 49 off, all in
registers: the lean and crash tests, then `CobjetMotoHumain::CrouchStep`, then the
suspension's grip on the ground. What got it from 775:
- **`if (a && b) x = 1; else if (a || b) x = 1; else x = 0;`** for the
  ground flag at 0x5D0's 0x10: the original loads 0x18 again on the path
  where 0x14 is set and jumps to the store (jump threading of the first
  test into the second leaves the load). It also moved the arguments'
  saved registers for a while.
- **`(s = f()) < 4 && s > 0`**: with `s` set in its own statement, GCC
  folded the two tests into one unsigned range test.
- **A `u8` copy of the motor's kind tested as `(s8)kind == 1`**: the
  original loads 0x58 twice (`lb` for the tests, `lbu` kept for later, then
  sign-extended).
- **The divisor in its own variable before the division** (`t = 438 +
  298; r = d * 1000 / t`, and the wheels' travel `t = AC - C0 - BC`): GCC
  then computes it first, as the original.
- **One variable through the clamps**: the grip `h` is the same variable
  from the two wheels' average to the last clamp before the call (its
  zero case can't then be hoisted into a delay slot).
- **A divisor that is a ternary is two divisions**: `x / (d > 0 ? 0x898 :
  0xC80)` became two reciprocal multiplications; `dv = 0xC80; if (d > 0)
  dv = 0x898;` is the original's one `div`.
- **Separate locals per part** (the motor pointer, the limits): one local
  used in both parts got a register live across them.
- **An inline for the second ground normal's sum.** The original keeps
  that sum at 0x40 and the by-value argument's temporary at 0x30 (where
  the first sum was); an inlined function's frame is placed as a block,
  so its local lands 0x10 into it, at 0x40. As a block local the sum took
  0x30 again and the temporary 0x40.

Left: that inline's pointer parameter is a pseudo live across its call,
so `&n` is in `$s0` (the original's is `$v0`), which shifts the registers
of the wheels' travel after it; and the two arguments passed through to
`CobjetMotoHumain::CrouchStep` take `$s4`/`$s5` the other way round (they tie in global
alloc's priority: a change of the insn count before the call can flip
it). The permuter (about 2000 iterations) found nothing.

## Wave 4, group 1f: `CobjetMotoHumain::Landing`, 49 to 43 off

- **The second argument copied into a local** (`int c2 = a2;`, passed to
  `CobjetMotoHumain::CrouchStep` for `a2`): the two arguments' saved registers (`$s4`,
  `$s5`) come out as the original's. Copying the first as well, or only
  the first, doesn't.
- Left: `Sum2`'s destination `&n` is its parameter, so it is computed
  before the call and kept in `$s0`; the original computes it after the
  call, in `$v0`. With the sum in a block of the caller instead, and an
  unused `Vector3` before it to push it to 0x40, the function comes to 33
  off (the rest is the motor's registers after it), but the block puts the
  sum at 0x30 without the dummy. Returning the sum by value, a separate
  inline for the call only and a dummy in a sibling block were all worse.

## Wave 4, group 1g: `CobjetMotoHumain::Landing`, 43 to 33 off

- The sum in a block of its own with the unused `Vector3` before it (the
  33-off version above) is now the parked code: the call and the copy
  match the original, and the inline `Sum2` is gone. An inline whose
  destination is `Vector3 *const`, or a reference, or the destination
  last, or the whole bike as the parameter still computes `&n` before the
  call.
- Left: the motor's registers after it (`$a3` for `$t0`, the first
  fraction in `$t0` for `$a1`). Moving `v = &b->m_2A0;`, the two `0x1000
  -` lines' order, `h`'s expression and `m2` for the second `m_5D0` read
  don't fix it.


## Wave 8, group 1j: `CobjetMotoHumain::Landing` (still 33 off)

The landing's two fractions, read with the bike's travel first (`f =
b->m_5D0->m_1C; t = ...; f = ((f - mo->m_BC) << 12) / t;`, the same for
`r`): every opcode in place (0 runs), but the motor and the travel's
pointer in each other's registers (`$a3`/`$a2` for `$t0`/`$a3`), 55 to
57 off. The permuter on that (an hour) only found noise (`r = 2` for the
`m_58 == 2` constant, a read through an inline, 32 off). The original
loads the motor first and keeps both fractions in place (`subu $v1, $v1,
$a0`, `div $a1, $v1` into `$a1`).

## Wave 9, group 1m: `CobjetMotoHumain::Landing` (still 33 off, 27 aligned)

The landing's two fractions, the divisor and the numerator each written
three ways (as now; `t = a - c; t -= d;`; all in place) and the numerator
four (as now; into `f` then shifted and divided; in place; subtracted then
in place), the same for both: 12 combinations, 27 to 71 aligned. The
numerator as its own statement (`f = b->m_5D0->m_1C - mo->m_BC; f = (f
<< 12) / t;`) is the one with 0 runs out of place (65 aligned, the motor
in `$t1` for `$t0`), the same shape as wave 8's.

## Group 1s: `CobjetMotoHumain::Landing` (33 to 10 off, 27 to 4 aligned)

The original keeps the first fraction in its numerator's register
(`$a1`, `mflo $a1`), so it is local to the block there; here `f` is
reused for the grip's clamp at the end (`f = h < 0 ? 0 : ...`), so it was
global and took `$t0`, pushing the motor to `$a3`. Three changes:

- The first fraction in a variable of its own (`q = ((b->m_5D0->m_1C -
  mo->m_BC) << 12) / t;`): 17 aligned, the motor and the travel's
  pointer in the original's `$t0`/`$a3`.
- `q = 0x1000 - q;` before `r = 0x1000 - r;`, summed `(r + q) / 2`: 9.
- The second divisor in a variable of its own (`u`, not `t` again): 4.

Left (10 by position): the scheduler leaves `v = &b->m_2A0` last before
the `m_58 == 2` test, and reorg puts it in the branch's delay slot; the
original has it right after the second division, the halving's `sra` in
the slot, and so the `2` in `$a1` (the sum still live in `$v0`). `v` set
anywhere from the motor's load to the sum gives the same code (before
the normal's block, 5 aligned and 38 off); `h /= 2` as its own statement
36 aligned. With the variables shuffled instead (the second divisor into
`r`, the first quotient into `t`) the scheduler computes the second
fraction first (51).

## Group 1t: `CobjetMotoHumain::Landing` (10 to 3 off, 4 to 3 aligned)

The scheduling pass (`-fschedule-insns`, before register allocation)
moves `v = &b->m_2A0` from after the second division down to the
`m_58 == 2` test, wherever it is written, and reorg then fills the
branch's delay slot with it. Its assignment in a `do { } while (0)` is a
barrier for that pass (its loop notes): `v` stays where it is written,
the halving's `sra` is the last free instruction before the branch and
goes in the slot, as in the original. The same with the `do` around `r =
0x1000 - r;` (3); around `q`'s and `r`'s, or `h`'s, 40 to 42. A
workaround: no plainer order of the same statements gets there.

Left: the test's `m_58` and `2` are in `$a1`/`$v1` where the original
has `$v1`/`$a1`. Both are local to the block; local alloc takes the
shorter-lived one first (the `2`, loaded after `m_58`), and it gets
`$v1`. In the original `m_58` went first, so its `2` was probably
loaded before it (sched2 then moved the load of `2` into the `lb`'s
delay). `2 == b->m_58`, `b->m_58 - 2 == 0`, a `(u8)` cast, a comma, and
a `switch` with one case all give the same.
With the barrier, the halving's other spellings were worse: `h = r + q;
h /= 2;` 58, `(q + r) / 2` 27, the two subtractions folded into the
sum 6 (821 built) or 41.

## Group 1u: `CobjetMotoHumain::Landing` matches (3 off to 0)

The `m_58 == 2` test's constant in a local set just before the
velocity's address: `int two = 2; v = &b->m_2A0;` and `if (b->m_58 ==
two)`. The `2` is then loaded ahead of `m_58` and gets the original's
`$a1`, and `v` stays right after the second division without group 1t's
`do { } while (0)`, which is gone. The same local set after `v` was 10
off, above the `q`/`r` subtractions 241 (one instruction more), just
before the halving 3; `k58 = b->m_58` read into a local, 3.
