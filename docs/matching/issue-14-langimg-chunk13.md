# The game's chunk_13: more of the bike (#14)

More functions on the bike (`Bike`, `include/langimg/bike.h`), the first
three called from chunk_14's `CobjetMotoHumain::Landing`:
- a point checked against the ground (chunk_04's `CollPos::Move`): if it's
  found there, the point is put back with the given height (0 below 0) and
  the normal is straight up (0x4000000), returning 0; else the height and
  normal from `CollFace::Height` (or the point and normal from
  `CollFace::PushOut`), returning 1 (`CobjetMotoHumain::GroundAt`);
- a vector's height brought towards a plane given by a normal passed by
  value (its x and z through `MULSHIFT`, then `MathShlDiv` with the
  normal's y), by an amount eased by the height's distance (a sixteenth
  on the flag at 0x14F; else in steps by size), then scaled back to its
  old length through `Vector3::ScaleToLength` when the new one is over 0x20000; 1
  if it moved (`CobjetMotoHumain::FollowGround1`);
- the same with the dot product's sign, the race state 6, the motor's
  gear table at 0x185 and a scale passed in (`CobjetMotoHumain::FollowGround`, parked);
- the channel at 0x534 stepped through the states at 0x550 (0 to 3) with
  `Ease::Step`, its rate of change kept at 0x554 and 0x55C
  (`CobjetMotoHumain::CrouchStep`, parked).

One file, `src/langimg/chunk_13.cpp`, 0x8002B800-0x8002D700. Named in
`bike.h`: 0x550, 0x558, 0x55C; in `motor.h`: the `short` at 0x168.

5 functions: 4 match, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **One exit for a result in a saved register** (chunk_34's note):
  `CobjetMotoHumain::FollowGround1` returns its result's register from the early exit too;
  `if (!dot) return r;` became a constant 0, the body inside
  `if (dot) {...}` matched.
- **The result set after the first call** (chunk_32's note):
  `CobjetMotoHumain::FollowGround` zeroes its result in the call's delay slot: `int r; int
  dot = f(...); r = 0;`.
- **`if`/`else` laid out by the delay slots.** The same function's scale
  is 0x200, 0x1000 or 0x200 by two tests whose branches jump to the join
  with the value in their delay slot: `if (b->m_434 >= 200) { if (n.vy >=
  0xFC1) k = 0x200; else k = 0x1000; } else k = 0x200;`, each `else`'s one
  store moved into the branch above it.
- **Hand-written by splat, `MULSHIFT` in C** (chunk_15's note):
  `CobjetMotoHumain::FollowGround1` and `CobjetMotoHumain::FollowGround` are marked hand-written for the
  macro's `sub`.
- **Parked.**
  - `CobjetMotoHumain::CrouchStep`: GCC loads the channel's value once, before the
    state's test, for both the 0xFE0 test and the rate after it; the
    original loads it after the test and again for the rate (76 off).
- **`CobjetMotoHumain::GroundContacts`** (1390 instructions): written and parked in wave 7, below.

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::GroundAt` | matches | a point checked against the ground |
| `CobjetMotoHumain::GroundContacts` | matched | the wheels on the ground: the wheelie's tilt, kind 3's steps and walls, the suspension's travel, the pitch (group D24) |
| `CobjetMotoHumain::FollowGround` | matches | a vector's height eased |
| `CobjetMotoHumain::FollowGround1` | matches | a vector's height eased towards a plane |
| `CobjetMotoHumain::CrouchStep` | matches | the channel at 0x534's states (wave 4) |

## Near-misses pass

- **`CobjetMotoHumain::FollowGround` matches** (6 off before): the limit's flag written as a
  conditional expression, `big = l ? (f || l > len + 0x2000) : 0;`. As
  `l && (...)`, or set in `if`s, the length and the flag took each other's
  temporaries.

## Wave 4, group 1: `CobjetMotoHumain::CrouchStep`

From 76 off to matching:
- **The old rate saved first.** `b->m_55C = b->m_554;` written before
  the new rate is computed, not after: with that store in between, GCC no
  longer carries the channel's value from its `> 0xFE0` test (and the 0x1000
  stored on the other side) into the rate, and reads it again after the
  test, as the original (76 to 2).
- **The flag as a test:** `on = (b->m_5CC->m_00 & 0x200) != 0;`, not
  `((u32)m_00 >> 9) & 1`, which shifted in place (2 to 0).

## Wave 7, group 1e: `CobjetMotoHumain::GroundContacts` written (parked)

The bike's wheels on the ground (1390 instructions, untouched before;
called from chunk_38 with the front and back contacts' points and
normals). Each normal pointing up is taken, with its point's height
(0x24C, 0x250). On a bike (kinds 1 and 2) moving or on the ground with
the front down, the slope across the bike makes a wheelie or stoppie
(0x424, cut by the ramp flag 0x40D from `MotoBase::FrontSurface`) that tilts the
front point, which `CobjetMotoHumain::GroundAt` puts back on the ground. Kind 3 (the
quad?) finds a step too high for a wheel (0x114 front, 0x118 back, by the
speed `st`) and bounces the velocity off it, and holds a wheel at a wall
(0x52E, 0x52F). Then both wheels are kept within the suspension's travel
(`m_B4` to `m_C8` of the motor; pushing one up moves the other unless the
bike is rising), the middle (`m_5D0`) set between them, a fall flagged
when a wheel lands with 0x52C/0x52D set, the pitch (0x154), the ground's
normal under the higher wheel (0x3B8) and the lean's limit (0x3B0).

Written from m2c and the asm, it came to 1384 instructions and 27 runs:

- **No pointer locals.** The original's pointer registers and spill
  slots (`&b->m_254` in `$s7` and at 0x120, `&b->m_260` at 0x110 and
  0x124, `&b->m_240` at 0x11C, `&b->m_234` set in several delay slots)
  are global CSE's: plain `&b->m_254` everywhere gives the same copies.
  Named pointers were worse.
- **0x52C as a halfword** (`*(u16 *)b->m_52C`, the two fall flags tested
  at once); the flags are `s8`, as `m_2DE`.
- **The pitch's negation after the division**, and the lean's clamp
  through a local.

Left (1385 of 1390, 22 runs): the bike's pointer is in `$s3` where the
original has `$s4` (`&nf` the other way round), so most instructions
differ by a register; the spill slot of `&b->m_260` is after the two
step flags' (0x118 for 0x110); `|s|` is copied once more in the
original (`$a3`) in the wheelie's ramp; and `f118 = d > 0x1000` gives
`xori` where the original has `sltiu` (`!`, `== 0` and `>=` forms
the same).

## Wave 8, group 1k: the bike in `$s4`

The bike's pointer took `$s3` because nothing local held `$s3` where the
bike is live: global alloc skips only the hard registers local alloc has
used (`;; 80 conflicts: ... 16 17 18` in the `.greg`, `$s0` to `$s2`). In
the original, the wall's rebound (`dd > 0`'s else) keeps four addresses in
`$s0` to `$s3` across its calls, `&t` the fourth (set before
`VecMulToK`, passed to `VecSubTo`), where GCC passes `sp + 0xA8`
straight. `Vector3 *pt = &t;` declared at the block's top, used for the
call and the copy after it, is a local pseudo in `$s3`; the bike then
conflicts with `$s3` and gets `$s4`, `&b->m_2A0` `$s5`, and most of the
function follows: 482 to 183 off aligned (1386 instructions for 1390).
Set just before `VecMulToK` instead (not at the declaration) it did
nothing (475).

Left: `|s|` copied into `$a3` in the wheelie (a declaration of `a` in the
block and reordering the declarations didn't do it), the step flags'
spill slots (0x118 for 0x110), and register runs in the middle.

### Group 1k, second pass: 183 to 92 off aligned

The same pattern four more times, and two more changes:

- **Addresses in registers before a block's calls.** The original holds
  the block's `&local` arguments in saved registers set before the
  second call: the rebound's `&t`/`&i` (and the back wheel's `&i`/`&j`)
  assigned after `VecMulFix` (`pt = &t; pi = &i;`, 174 and 151), the
  wheelie's `&i`/`&t` before `VecMulToK` (138), `&m` after `y` is
  read (112), and the front step's `&t`/`&h` (`Vector3 *pt = &t, *ph =
  &h` at the block's top, 92). Which of declaring at the top or assigning
  later works differs by block: try both.
- **The step flags declared late.** Spill slots go in pseudo order, and a
  variable declared at the function's top is numbered before the
  addresses CSE makes up; f114 and f118 in a block opened where they're
  first set (`{ int f114; int f118; f114 = 0; ...` to the function's end)
  put them after `&b->m_260`'s slot as the original's (138 to 120).
- **`st` computed in two statements** (`st = ... / 4096; st <<= 5;`):
  GCC kept the quotient and made `st * 4` from it (`<< 7`), where the
  original shifts `st` (112 to 95).

Left: `|s|`'s copy into `$a3` (`if (|s| > lim) { a = |s|; ...` gives a
different 100), the rebound's `/ 3` and vector copy in other registers,
`VecCopyL(&b->m_5D0->m_04, &m)` loading the pointer second, and the
suspension's tail (0x10A8 on) in other scratch registers.

## Group 1r: `CobjetMotoHumain::GroundContacts` (81 to 78 aligned)

Measured at 81 aligned (10 runs) before this pass. The back step's flag
`f118 = d > 0x1000` (`slti`, then `xori`) is the original's `slti`,
`sltiu` written as a store-flag, `f118 = 0; if (d > 0x1000) f118 = 1;`
(as chunk_02d's `vis`): 78 aligned, 9 runs; setting it to 1 and clearing
it, or `!` of a flag in a local, give the same. `f118 = d <= 0x1000;
f118 = !f118;` is worse (153).

The `|s|` copy into `$a3` is still open: the original tests `|s| > lim`
on `$a0`, copies it in the `beqz`'s delay slot, and uses the copy for the
kind-1 arm's compare and the other arm's `a - lim` but `$a0` for the
kind-1 arm's own `a - lim`. `abs()`, the assignment in the test, a copy
of `a` in the block (for all three uses or only the compare) all leave
it at 78; the kind-1 product in two statements (`s = a - lim; s = s *
(lim + 0x4CC) / 1228;`) gives the original's 1390 instructions but other
registers (87).


## Group 1x: greedy sweeps (aligned ranking)

`tools/sweep.py greedy NAME --keep DIR` on every parked function, each
kept rewrite read against the original (all swaps here are of adjacent
stores or loads with no call between them).

- `CobjetMotoHumain::GroundContacts`: 78 to 42 aligned (1189 to 961 by position):
  `VecDivTo` and `VecNegTo` declared `void` (no call in this file
  uses what they return; chunk_10 declares the first so too), 13 of it;
  `int top = mo->m_C4; top += y; top -= mo->m_B8;`; and `b->m_240.vy =
  mid - (b->m_234.vy - mid)` in a `do` (most of the 228 by position).

## Group 1aj: flags (unchanged)

`CobjetMotoHumain::GroundContacts` (42 aligned) with `-mno-split-addresses`,
`-fmove-all-movables` or `-msplit-addresses`: the same; `-fno-gcse` 269.
The chunk's default flags stay.

## Group X1: today's techniques, swept over the parked functions

`CobjetMotoHumain::GroundContacts`: 67 to 56 aligned with the next state's local (`mm = b->m_nextState`) dropped and each use written `b->m_nextState->...` (chunk_15's `CobjetMotoHumain::PoseParts` finding, matching_techniques.md "Pointers and locals"). 1391 instructions built for the original's 1390. The other transformations of the sweep (the `do`s, local types, store order, globals as tables) didn't help.

## Group D11b

`CobjetMotoHumain::GroundContacts` (56 aligned): `const` on each parameter, 56 to 58.
The differences are spread over the function (53 hunks, scheduling and
registers); not taken further.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`CobjetMotoHumain::GroundContacts`: 56 to 23 aligned. `VecNegTo`, `VecDivTo`, `VecSubTo` and `VecAddTo` are called through `void` aliases (`VecSubToV(...) __asm__("VecSubTo")`). Each alias alone gives 43 to 52. Then the greedy pass, with X1's transformations as well, found nothing more.

## Group D20b

`CobjetMotoHumain::GroundContacts`: 23 to 19 aligned. The original copies `a` (`|s|`)
into `$a3` in the delay slot of `a > lim`'s branch. It compares the copy
with `lim + 0x4CC` and subtracts `lim` from the copy in the other arm, but
from `a` itself for the multiply. Written so (`int aa = a; OPAQUE(aa);`
inside the `if`, `aa` in the test and the other arm's `aa - lim`), CSE
can't merge the copy with `a`. `sign = 0` in a `do { } while (0)` after
the copy keeps sched1 from scheduling it first. Otherwise the copy lands
between it and the `bgez`, whose slot then gets a `nop`. Without the
`OPAQUE`, CSE folds the copy (23). With `aa` pinned to `$a3`, the copy is
placed right but the other arm's difference is computed in place, no
longer hoisted into the `bne`'s slot (39). Left: the store to `0x424` and
the vectors' addresses (`$s0` for `0xB8`, where the original sets `$a2`
to `0x98`) around `VecMulToK`, and two `nop`s near the end.

## Group D24

`CobjetMotoHumain::GroundContacts` matches (19 aligned before), from four source
changes, each fixing one block:

- **Comparisons written with the original's first load on the left.**
  The walls' tests `gy >= wy` load the ground's `y` first; the original
  loads the wheel's first, with the same registers. `wy <= gy` swaps the
  loads (both walls), and the rear step's `rear < front` written `front
  > rear` the same way.
- **The rebound's front read first** (`int fy = b->m_frontWheel.vy;`
  before `mid` and `o`, `b->m_rearWheel.vy = mid - (fy - mid);`): the
  original loads it first and subtracts in the order of that statement;
  the `do { } while (0)` of group 1x is no longer needed (with it, 14).
  This also gave the original's 1390 instructions (two `nop`s fewer).
- **The tilt's product in a local after the `0x424` store** (`b->m_424
  = s; { int q = |dt| * |s| / 4096; pi = &i; ... VecMulToK(pi, q, &h);
  }`): the store is then scheduled after the `mflo` and lands in the
  quotient's `bgez` slot, and `&i` after the division, as the
  original's. The product before the store, with or without a
  `DELAY_SLOT_BARRIER()`, leaves them as before (4).
