# The game's chunk_12: more of the bike (#13)

Bike methods (chunk_09): running into the back of another bike, a push
sideways, the motion's two limits from the motor, and larger ones. One
file, `src/langimg/chunk_12.cpp`, 0x800297B4-0x8002B800.

11 functions: 7 match, 3 are parked, 1 is still asm.

## The settings

As chunk_11: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks, no small globals (`langimg.chunk_12_*`).

## The functions

| Function | State | Notes |
|---|---|---|
| `func_800297B4` | matches | slowing behind another bike (recursive, once, the other way round): the second dot product through `abs()` (wave 4) |
| `func_8002993C` | asm | 586 instructions |
| `func_8002A260` | matches | empty |
| `func_8002A268` | matches | a push sideways, scaled by `m_3AC` |
| `func_8002A394` | matches | one of two setups by the motor's flags, then a third call |
| `func_8002A3F0` | matches | the speed's vector scaled and passed to the motions |
| `func_8002A7A0` | parked | the lean from the steering, wrapped within the motor's limit: two registers swapped in one branch (12 off) |
| `func_8002AF8C` | parked | the springs: a first draft |
| `func_8002B40C` | matches | a wheel's suspension travel: its speed limited, then its range (group 1) |
| `func_8002ABE8` | parked | the slope's pull: a first draft |
| `func_8002AF3C` | matches | the motions' limits from the motor |

The bike's header gained its position (0x64), its velocity (0x11C) and
the fields these read; `m_59` is signed (`lb`).

Fourth pass: `func_8002A3F0` and `func_8002A7A0` written and parked. For
`func_8002A7A0` the shapes that mattered were the builtin `abs` (a copy,
then `negu`), the target picked with `g = 0; if (steer > 0) ... else if
(steer < 0) ...` (a ternary became `sra`/`andi`), the clamp into a
temporary laid out with its `else` first, and the two wrap loops written as
`while (limit < x && i < 100)` and `while (x < -limit && i < 200)`. The
header gained the bike's 0x3A4, 0x40D, 0x411 and 0x43D and the motor's
`short` at 0x14C and `int` at 0x15C.

Fifth pass: `func_8002A3F0` matches, found by the permuter: it calls
chunk_68's `func_800998D0` (a - b) through a declaration returning nothing.
The definition returns its first argument, and declared so (as in
`cobjet.h`) the last copy's registers came out swapped. The call goes
through `func_800998D0_void`, a `void` declaration of the same symbol
(`__asm__("func_800998D0")`), so the header and the definition stay as
they are. The same for `func_80022D20`, which only this file calls,
declared `void` here: `func_8002A268` went from 31 off to 24.

## Sixth pass

`func_8002AF8C`, the springs, is written as a first draft and parked (197
of 288 off, mostly the same code shifted by register moves): each wheel's
stiffness and damping (the motor's values at 0xE0/0xE4 and 0xE8/0xEC,
raised by its tuning entry at 0x185), two thirds of it for a slow bike
whose owner's value at 0x4FA is under 0x1000, push the force's y; then the
value at 0x554's change, and for kind 3 bikes in the air a push along the
heading. `motor.h` names the four spring values and `bike.h` the owner's
short at 0x4FA.

## Near-misses pass

- `func_8002A268` matches, from 24 off: the length's absolute value through
  `abs()` (it branches on the variable itself, as the original), where the
  `IABS` macro copied it first, and the vector copied back with
  `VecCopyL` (all three loads first) instead of a struct assignment.

## Group 1: `func_8002B40C`

Matches: a wheel's suspension travel (the front's in the bike's
`m_5D0->m_1C`, the rear's in `m_20`) from the wheel's height, for some
motors limited in speed both ways against last frame's (`m_5CC`), by
`m_294` squared, then kept within the motor's range (`m_BC` to `m_AC -
m_C0` at the front, `m_C4` to `m_B0 - m_C8` at the rear), the wheel moved
back where the travel was clamped. The two wheels are two copies of the
same code with their own fields. `Motor`'s 0xBC to 0xD0 are words now.
The one thing that mattered: the travel's difference is a local
computed before the quotient (`int d = s->m_1C - base; int q =
0x4000000 / t;`). With the difference written inside the `MULSHIFT`,
the constant's `lui` moves into a branch's delay slot and two
instructions are missing.

## Wave 3, group 1

`func_800997A4` (chunk_68's `d = -s`, returning `d`) is declared now:
`func_8002AF8C` called it undeclared. Its count is unchanged (197 off).

## Wave 4, group 1: `func_800297B4`

Matches with the second dot product taken as `t = abs(func_80099C20(...))`.
Written `if (t < 0) t = -t;`, GCC copied the call's result out of `$v0`
before negating it, which moved every instruction after it by one; the
builtin negates it in place, as the original.

`func_8002A7A0`: the permuter put the product `g * a` in an inline
(`a = Mul(g, a)`), which gives the original's `mult` operand order; the
count stays at 13 (the abs value and the lean in each other's registers),
so it isn't kept.

## Wave 4, group 1b: `func_8002A7A0`

13 to 12 off with two permuter finds: the step's quotient into `g` and the
new angle into `a` before the store (`g = a / 127; b->m_43D = 0; a = c +
g; b->m_3B0 = a;`), which puts the sum in the angle's register as in the
original. The input's magnitude and the angle are still in each other's
registers (`$v1`/`$a0`). Tried without effect: the multiply's and the sum's
operand orders, `a *= g`, `g -= c; g /= 32`, and the three temporaries in
the dead `i`, `f` or `steer` in turn; swap, split and do-while sweeps;
6,700 more permuter iterations.
