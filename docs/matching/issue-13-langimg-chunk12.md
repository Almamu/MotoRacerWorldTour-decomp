# The game's chunk_12: more of the bike (#13)

Bike methods (chunk_09): running into the back of another bike, a push
sideways, the motion's two limits from the motor, and larger ones.
0x800297B4-0x8002B800, in three files since wave 6: `chunk_12.cpp`
(`CobjetMotoHumain::Slipstream`), `chunk_12b.cpp` (`CobjetMotoHumain::GroundDrag`, built with
`-fno-gcse`) and `chunk_12c.cpp` (the rest).

11 functions: 7 match, 4 are parked.

## The settings

As chunk_11: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks, no small globals (`langimg.chunk_12_*`). chunk_12b adds
`-fno-gcse`; chunk_12c is as chunk_12.

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::Slipstream` | matches | slowing behind another bike (recursive, once, the other way round): the second dot product through `abs()` (wave 4) |
| `CobjetMotoHumain::GroundDrag` | matches | the bike's drag on the ground (rolling, slip, grip by the motor's kind) (chunk_12b, wave 4 group 1f) |
| `CobjetMotoHumain::StepAfterHeading` | matches | empty |
| `CobjetMotoHumain::TurnMove` | matches | a push sideways, scaled by `m_3AC` |
| `CobjetMotoHumain::Steer` | matches | one of two setups by the motor's flags, then a third call |
| `CobjetMotoHumain::Move` | matches | the speed's vector scaled and passed to the motions |
| `CobjetMotoHumain::AirPitch` | matches | the lean from the steering, wrapped within the motor's limit: the step's product and quotient in `g`, added as it is stored (group 1t) |
| `CobjetMotoHumain::Springs` | matches | the springs: the bike's kind read again before each test, gcse's partial redundancy keeping one load (group 1ag) |
| `CobjetMotoHumain::SuspensionTravel` | matches | a wheel's suspension travel: its speed limited, then its range (group 1) |
| `CobjetMotoHumain::GroundForce` | matches | the slope's pull (group 1n) |
| `CobjetMotoHumain::ResetSuspension` | matches | the motions' limits from the motor |

The bike's header gained its position (0x64), its velocity (0x11C) and
the fields these read; `m_59` is signed (`lb`).

Fourth pass: `CobjetMotoHumain::Move` and `CobjetMotoHumain::AirPitch` written and parked. For
`CobjetMotoHumain::AirPitch` the shapes that mattered were the builtin `abs` (a copy,
then `negu`), the target picked with `g = 0; if (steer > 0) ... else if
(steer < 0) ...` (a ternary became `sra`/`andi`), the clamp into a
temporary laid out with its `else` first, and the two wrap loops written as
`while (limit < x && i < 100)` and `while (x < -limit && i < 200)`. The
header gained the bike's 0x3A4, 0x40D, 0x411 and 0x43D and the motor's
`short` at 0x14C and `int` at 0x15C.

Fifth pass: `CobjetMotoHumain::Move` matches, found by the permuter: it calls
chunk_68's `VecSubTo` (a - b) through a declaration returning nothing.
The definition returns its first argument, and declared so (as in
`cobjet.h`) the last copy's registers came out swapped. The call goes
through `VecSubToV`, a `void` declaration of the same symbol
(`__asm__("VecSubTo")`), so the header and the definition stay as
they are. The same for `VecPerpY`, which only this file calls,
declared `void` here: `CobjetMotoHumain::TurnMove` went from 31 off to 24.

## Sixth pass

`CobjetMotoHumain::Springs`, the springs, is written as a first draft and parked (197
of 288 off, mostly the same code shifted by register moves): each wheel's
stiffness and damping (the motor's values at 0xE0/0xE4 and 0xE8/0xEC,
raised by its tuning entry at 0x185), two thirds of it for a slow bike
whose owner's value at 0x4FA is under 0x1000, push the force's y; then the
value at 0x554's change, and for kind 3 bikes in the air a push along the
heading. `motor.h` names the four spring values and `bike.h` the owner's
short at 0x4FA.

## Near-misses pass

- `CobjetMotoHumain::TurnMove` matches, from 24 off: the length's absolute value through
  `abs()` (it branches on the variable itself, as the original), where the
  `IABS` macro copied it first, and the vector copied back with
  `VecCopyL` (all three loads first) instead of a struct assignment.

## Group 1: `CobjetMotoHumain::SuspensionTravel`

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

`VecNegTo` (chunk_68's `d = -s`, returning `d`) is declared now:
`CobjetMotoHumain::Springs` called it undeclared. Its count is unchanged (197 off).

## Wave 4, group 1: `CobjetMotoHumain::Slipstream`

Matches with the second dot product taken as `t = abs(VecDotShift(...))`.
Written `if (t < 0) t = -t;`, GCC copied the call's result out of `$v0`
before negating it, which moved every instruction after it by one; the
builtin negates it in place, as the original.

`CobjetMotoHumain::AirPitch`: the permuter put the product `g * a` in an inline
(`a = Mul(g, a)`), which gives the original's `mult` operand order; the
count stays at 13 (the abs value and the lean in each other's registers),
so it isn't kept.

## Wave 4, group 1b: `CobjetMotoHumain::AirPitch`

13 to 12 off with two permuter finds: the step's quotient into `g` and the
new angle into `a` before the store (`g = a / 127; b->m_43D = 0; a = c +
g; b->m_3B0 = a;`), which puts the sum in the angle's register as in the
original. The input's magnitude and the angle are still in each other's
registers (`$v1`/`$a0`). Tried without effect: the multiply's and the sum's
operand orders, `a *= g`, `g -= c; g /= 32`, and the three temporaries in
the dead `i`, `f` or `steer` in turn; swap, split and do-while sweeps;
6,700 more permuter iterations.

## Wave 6, group 1d: `CobjetMotoHumain::GroundDrag` written, chunk_12 cut

`CobjetMotoHumain::GroundDrag` (585 instructions, untouched before) is the bike's drag on
the ground: the rolling resistance (the motor's 0x15A, three times off the
ground) and the slip's share added to 0x308, then the grip's to 0x300 by
the motor's kind: interpolated between the motor's ends at 0x104 and 0x10C
by the slip (kind 1), by a ramp at 0x29A that a flag at 0x14F drives
(kind 0 with the motor's flag 1 clear), cut off by speed when 0x108 is
set. A wheelie held too long (0x4DC past 150 or 300 frames) makes the
owner fall (`m_187 = -4`). Written from m2c, it came to 216 off, then:
- **`-fno-gcse`**: with GCSE the motor's flags (`mo->m_20`) stay in a
  register from the first test to the second, which the original loads
  again (with `xori`/`andi` for `~m_20 & 1`). 290 to 130 off, and the
  function's size right. Of chunk_12's other functions only
  `CobjetMotoHumain::Move` changes with the flag (compiled both ways and compared),
  so the chunk is cut on both sides of the function: chunk_12b with the
  flag, chunk_12c from `CobjetMotoHumain::StepAfterHeading` on without it.
- **The ramp's two arms with a `goto` to the shared tail**: `if (flag) +=;
  else if (0x29A > 0) -=; else goto still;` then the clamp, as the
  original's block order; `if (flag || 0x29A > 0)` with the `+=`/`-=`
  inside tested the flag twice.
- **`m_29C` read where it's used** in kind 1's branch: a local copy moved
  the load before the volatile `MULSHIFT` (which flushes memory for CSE;
  the original reads it again after).
- The bike's `m_48C` is `s8` (`lb`, also where other files cast it); the
  motor's 0x104 to 0x110 are four `int`s.

Left (2 opcode runs): `lb 0x14A` is scheduled after the first of the two
pointers' setups (`&b->m_330`, `&b->m_2A0` in `$s3`/`$s2`) where the
original has it before, and in kind 1's third branch the motor and the
speed take `$a3`/`$t0` the other way round.

## Wave 7, group 1e: `CobjetMotoHumain::GroundDrag` (2 runs to none)

The load out of place was the other way round from wave 6's note (the
comparison's left column is the build's): GCC set `&b->m_330` before
`lb 0x14A` and left a `nop`, the original loads first. `int a =
b->m_14A;` before the two pointers fixes it, and the size (585): 32 off,
registers only. Moving `f = 0` into the branches, the pointers to the
function's top, or `s8 a` didn't help. Left: the two pointers' saved
registers swapped (`$s2`/`$s3`) and kind 1's motor pointer in `$a3`
where the original has `$a1` (and the registers after it). The permuter
found nothing in 6000 iterations.

## Wave 4, group 1f: `CobjetMotoHumain::GroundDrag` matches

From 32 off (registers only) in two steps:
- **The two pointers declared bare and set after the declarations**
  (`Vector3 *h; Vector3 *v; int dot; h = &b->m_330; v = &b->m_2A0;`):
  their saved registers come out as the original's (32 to 27).
- **A motor pointer of its own in each branch.** The function-wide `mo`
  was one pseudo, in `$a3` in every branch; the original has `$a1` in
  kind 1's first branch, `$t0` in the second, `$a0` in the other kinds',
  `$v0` in the ramp's blend. Block-local pointers in each (27 to 0).

## Wave 9, group 1m: `CobjetMotoHumain::AirPitch` (still 12)

`tools/regprio.py` shows why the input's magnitude (`a`, abs) and the
angle (`c`) are swapped: `a` (9 refs, live 25) outranks `c` (3 refs, live
15) for `$v1`, and even where `c` ranks first (`c += g; b->m_3B0 = c;`,
6250 against 6087) a local of the division's block (the `a >> 31` or the
quotient) already holds `$v1` there, which global alloc then avoids for
`c`. Tried: the sum into `c`, the angle read straight from `b->m_3B0`, `a`
at the function's top reused in the other branch or for the tail's `d`,
`abs` of a copy (12 to 22).

## Group 1n: `CobjetMotoHumain::GroundForce` matches (from 167 off, 50 aligned)

From the first draft, five plain changes:
- **`on = 1` in each arm** of the mode's normal copies (`if (m->m_18) {
  on = 1; VecCopyF(&n, &b->m_FC); } else { on = 1; ... }`, not once
  before the inner test). The three copies then get the same registers,
  and cross-jumping merges the first two into the third's tail, as in
  the original (167 to 84 off). Each arm keeps only its first load
  (folded onto `b`) and the address in its delay slot.
- **The clamp as chunk_10's**: `int s = r; return r < 0 ? 0 : s <= 0x1000
  ? r : 0x1000;`, the inner test on a copy, so that all three arms go into
  one temporary.
- **The slope's product negated in place** (`b->m_32C = -s * k * ...`,
  not `s = -s;` first). With one reference less, `s` loses `$a0` to the
  clamp's temporary and takes the original's `$v1` (40 to 23).
- **The slope shifted in place** (`s += 0x1000; s <<= 2;` before the
  clamp, in both arms): the original's `addiu`/`sll` on `$v1` (23 to 3).
- **The speed's factor in a local of its own** (`int g;` in its block,
  not the `f` reused later for the force): it takes the original's
  `$v0`, and the function matches.

## Group 1n: `CobjetMotoHumain::Springs` (still 197 off, 42 aligned)

What the original shows after the first wheel: `kind` is reloaded
(`lbu $t0`) and sign-extended once into `$t1` (`sll`/`sra`), and that
copy is what the outer `if` and the `== 2` test read. The `== 3` tests
(the inner one and the last one) sign-extend `$t0` again each time, and
the copies in the `beqz` delay slots (`sll $v0, $t0, 24`) are the last
test's first insn, stolen from its block. A signed copy `sk = (s8)kind;`
after the reload, used in some of the four tests and not others (all 16
choices), was 29 to 55 aligned. With `sk` in the outer `if` and the
`== 2` test, as the original, it was 53: GCC keeps `kind << 24` in a
register across the blocks, where the original redoes the shift. `m`'s
copies (`addu $t1, $a3` at the top) differ as well. Not tried: `kind`
as an `int`, and `m` not reassigned in the middle.

## Group 1o: `CobjetMotoHumain::Springs` (197 to 58 off, 42 to 23 aligned)

Without the reload of `kind` in the `m_10` branch (`kind = b->m_58;` after
the push; `m = b->m_5CC;` stays) it drops to 58 off: the rest of the
function then lines up. The original does reload it there (`lbu $t0` after
the store), so something else in that branch is different. `kind` as an
`int` (52 aligned) or as `(u8)` in an `int`/`unsigned` (42), the first
reload moved into the `m_14` block (40), and the later code through a
second `Motion *` instead of reassigning `m` (41) were all worse. Left: the
first wheel's block (the original copies `m` into `$t1` in the branch's
delay slot and gives the damping `$a3`; here the copy is `$a1` and the
damping `$t0`), and the sign extension of `kind` (`sll`/`sra` into `$t1`,
read by the outer `if` and the `== 2` test), which GCC folds into a test of
the byte itself. A signed copy `sk` in those two tests: 29 aligned.

## Group 1p: `CobjetMotoHumain::Springs` (still 58 off, 23 aligned, rotated off)

With the reload of `kind` after the push (`kind = b->m_58;` after the
`+=`; before it CSE drops it), 42 aligned: GCC then loads the first
`kind` and `m` of the second half into `$t1`/`$a1` and copies them into
`$a2`/`$t0`, where the original loads them straight into `$t0`/`$a3`.
On top of that, a signed copy `sk` in the outer `if` and the `== 2` test
(57), in all three tests (44), as an `s8` (54), `kind` as an `int` (52)
and `m` loaded before `kind` (42) were no better.

## Group 1r: `CobjetMotoHumain::AirPitch` (still 12)

The product into a new variable (`p = g * a; g = p / 127;`), the angle
read first, through an inline accessor, `g -= c; g /= 32;`, and a grid of
the product's (`g * a`, `a * g`, `a *= g`), the sum's (`a = c + g`, `c +=
g`, stored straight, `g + c`) and the quotient's (`g = a / 127`, `a /=
127`) forms: 12 to 15. An input-only empty asm on `a` right after the
quotient (`__asm__("" : : "r"(a));`) puts `|steer|` and the product in
the original's `$a0` (8 aligned, 3 runs out of place), so `a` wants a
longer life, past the division; the angle then takes `$a1` for `$v1`,
with the quotient's sign in `$v1`. Not kept (a workaround that doesn't
match).

## Group 1s: `CobjetMotoHumain::AirPitch` (still 12)

Why the angle can't have `$v1` (dumps from `tools/regprio.py --keep`):
the quotient's sign (`sra 31` of the product) is a pseudo local to the
division's block, and local alloc gives it `$v1` before global alloc
runs, so `c`, live across that block, must avoid `$v1` even when it
outranks `a`. That's what happens with the angle's load in a `do { }
while (0)` (`c` 7 weighted references, 8750, over `a` 6087): `c` takes
`$a0` and `a` `$v1`, 12. In the original the sign is in `$a0`, the
product's own register, which local alloc only does by tying the sign to
a dying input that is local too: so the product is probably a block-local
value, not `a` reassigned. With `{ int p = g * a; g = p / 127; }` the
product is local and the `mult` has the original's operand order (`g`,
`a`), but `p` takes `$v1` (13). Also tried: `c += a / 127`, `g += c`,
`b->m_3B0 += g * a / 127` with no `c` (one `lw` as well, 13 to 20), the
dead-zone test and the product on `abs(steer)` twice, the tail's clamp
`e` sharing `a`'s variable (22), and single flags.

## Group 1t: `CobjetMotoHumain::AirPitch` matches

The product, its quotient and the difference are one variable, the sum
not stored in a variable at all:

```c
g = (g - c) / 32;
g = g * a / 127;
b->m_43D = 0;
b->m_3B0 = c + g;
```

The ways there, from 12 off: `a = a * g / 127; b->m_3B0 = c + a;` 3 (the
`mult`'s operands the other way round and the quotient in `a`'s
register); `g = a * g / 127` and `b->m_3B0 = g + c` 1 each. The earlier
tries all kept a separate statement for the product (`a = g * a;`) or
for the sum (`a = c + g;`), which ties the product's or the sum's
register to `a`.

## Group 1u: `CobjetMotoHumain::Springs` (still 58 off, 23 aligned)

The first wheel's `m` copy (`addu $t1, $a3` in the `m_14` test's delay
slot): with the wheel's block reading `b->m_5CC` again (`if
(b->m_5CC->m_14)` and `b->m_5CC->m_1C` in the force, #657's form) the
copy comes out, CSE making the second read a copy of the first, but one
register along (`$a1` into `$t0`, `kind` in `$a3`) and the rest of the
function shifted: 41 aligned. With the signed copy `sk` on top, 40 (286
built); `m` set in the block, before or after `mo`, 41.


## Group 1x: greedy sweeps (aligned ranking)

`tools/sweep.py greedy NAME --keep DIR` on every parked function, each
kept rewrite read against the original (all swaps here are of adjacent
stores or loads with no call between them).

- `CobjetMotoHumain::Springs` (chunk_12c): 23 to 20 aligned (58 to 167 by
  position): `r = s * c` in a `do`.

## Group 1y: hand edits on the swept source

- `CobjetMotoHumain::Springs` (20 aligned, 167 by position): the original tests the
  sign-extended kind (`sll`/`sra` into `$t1`, kept for the `== 2` test
  inside) and reloads `b->m_58` after the first push's store; ours tests
  the byte itself (`do_jump` drops a widening cast's extension).
  `(s8)kind` in an int of its own for the first two tests gives the kept
  copy (153 by position, 27 aligned), and with `kind = b->m_58` again
  after the store 106 by position (288 instructions, as the original) but
  54 aligned: the shifted value is then CSE'd into the `== 3` tests,
  which the original recomputes. Not kept.

## Group 1af: chunk_12c's `CobjetMotoHumain::Springs` (20 to 9 aligned, the permuter)

The permuter (`-j1`, 850 to 705 in twelve minutes) dropped the
`m = b->m_5CC;` after the kind 3 push and read `b->m_5CC` in the rear
wheel's block instead. Written plainly, the motion re-read just before
the rear wheel (`m = b->m_5CC; if (m->m_18) ...`, as the front wheel's
is before its own) and not at the end of the push: 167 to 41 off, 20 to
9 aligned. A second run (380 from 705) did the same to the re-read after
the damping's `+= r / 4096`: moved to just before the kind 3 test (`m =
b->m_5CC; if ((s8)kind == 3 && !m->m_10 ...`), 6 aligned and 3 runs out
of place for 5, though one instruction short (287 built, 159 off by
position). Dropping that re-read without moving it is 16 aligned. Its other find, `kind == 2`
without the `(s8)`, is 19 aligned but 285 built.
A third run (20 min, 380 to 310) found `kind == 2` without the `(s8)`
again (5 aligned, but 285 built: the original's sign extension goes) and
the rear wheel's stiffness term in a variable of its own (9 aligned);
neither kept.

## Group 1ag: chunk_12c's `CobjetMotoHumain::Springs` matched

The missing instruction was the original's second `lbu` of the kind
(0x58), after the damping's `+= r / 4096` and only on that path: gcse's
partial redundancy elimination (on at `-O2` in this file) reloading a
memory read where a store killed it and reusing the earlier load on the
other paths. So the C reads `b->m_58` again just before the kind 3 push
(`kind = b->m_58; m = b->m_5CC;`, both re-read: the `lw 0x5CC` is in the
same path), and the damping's own kind 3 test reads `(s8)b->m_58`
itself: the original's length (288), 72 off by position, 19 aligned.

The permuter from there (`-j1`, two runs of six and four minutes, 800 to
425, then 425 to 205): `kind` an `int` (8 off, 4 aligned: the
original's registers but for a sign-extending first load), then the
first tests (`(u32)(kind - 1) < 2`, the front wheel's `!kind`) on
`b->m_58` itself, with `kind` set only after the front wheel. That
sign-extended the first test; written `(u8)(b->m_58 - 1) < 2` (kind 1
or 2) it matches: the load is the zero-extended one gcse shares with the
later reads.
