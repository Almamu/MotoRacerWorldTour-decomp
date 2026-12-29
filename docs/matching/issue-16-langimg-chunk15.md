# The game's chunk_15: more of the bike (#16)

More methods of the bike (`Bike`, `include/langimg/bike.h`, chunk_09
on):
- a state at 0x48C (its last value at 0x48D, the frames spent in it at
  0x48E) stepped by the time at 0x490, the angle at 0x39C and the speed,
  easing the channel at 0x49C to set targets (`CobjetMotoHumain::LeanStep`);
- the angle at 0x394 brought back within ±0x3243F, the value at 0x400
  integrated from the x of the vectors at 0x30C and 0x318 and clamped,
  the one at 0x3B0 limited by the motor's kind (flags at 0x52C and 0x52D
  set when it hits the limit) (`CobjetMotoHumain::PitchStep`);
- the motion's newest position kept within a distance of the previous
  one (`CobjetMotoHumain::LimitStep`);
- the kind of ground (`MotoBase::RearSurface`, `MotoBase::FrontSurface`) turned into the
  flags at 0x14F, 0x528-0x52A and 0x40F and the drive at 0x2C4
  (`CobjetMotoHumain::SurfaceGrip`);
- the bike placed at a position: its motion, its position and its
  model's translation, the change of speed written to 0x5D (0 to 255)
  (`CobjetMotoHumain::SetHitVelocity`);
- the speed's fractions at 0x290 and 0x294 from the value at 0x298;
  the vector at 0x45C and the values from 0x468 to 0x488 reset;
- the channel at 0x378 set or eased to a value, and the value at 0x46C
  from it (`CobjetMotoHumain::SteerAnalog`); the value at 0x46C eased by the motion's
  flags 4 and 8 (`CobjetMotoHumain::SteerDigital`); a value from the channel at 0x4E0,
  by the motor's kind and state (`CobjetMotoHumain::Wobble`).

One file, `src/langimg/chunk_15.cpp`, 0x8002F4E4-0x80031500. The
fields it reads are now named in `bike.h` and `motor.h` (by offset;
`AnimChan` got its four values).

14 functions: 11 match, 3 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **`MULSHIFT`'s `mult` after a `mfhi`.** `CobjetMotoHumain::SteerDigital` divides by 6
  (a multiply, `mfhi`) and passes the result to `MULSHIFT`, whose `mult`
  follows the `mfhi` one instruction later: the original has a `nop`
  there (the HI/LO hazard). maspsx inserts it only before a `mult` it
  recognises, `mult` followed by a tab; the macro had a space. With
  `"mult\t%2, %3"` in `include/mulshift.h` it matched, and every other
  function using the macro still does (and none of the 50 parked ones in
  those files matches now either).
- **Read the stored field back.** `CobjetMotoHumain::SetFrameTime` stores a short, then
  computes from it: `b->m_298 = v; b->m_290 = (b->m_298 << 12) / 1000;`
  gave the original's copy of the value; computing from `v` didn't.
- **An empty case shapes the switch.** `CobjetMotoHumain::SurfaceGrip` tests a kind for 4
  (`beq`), then below 5, then 5: a balanced tree. With `case 4:` and
  `case 5:` alone GCC compared twice; an empty `case 3: break;` gave the
  tree.
- **The default before the switch.** The same function sets its factor
  to 0x1000 after the call and before the `switch` (in the range test's
  delay slot), the default case leaving it: `int g = 0x1000; switch (r)
  {...}`, with `r` read into a local first.
- **A field read again inside its test.** `CobjetMotoHumain::Wobble` tests the
  value at 0x510, then works on a copy: `if (b->m_510) { int t =
  b->m_510; ...}`; with the local read before the test, GCC kept one
  register.
- **The result set late.** The same function's result is 0 unless set,
  and the original zeroes it after the first call: `int r; ...; r = 0;`
  (chunk_32's case).
- **A clamped value through its own variable.** `CobjetMotoHumain::SteerDigital` clamps
  a rate and the value at 0x46C with a separate local (`k = d; if (v <
  k) k = v;`), not by assigning to the bound.
- **`abs`.** GCC's `abs` (`bgez`, `negu`) gave `CobjetMotoHumain::SetHitVelocity`'s speed
  difference.
- **Parked.**
  - `CobjetMotoHumain::PitchStep`: the test for a sign change (`(o < 0 && n > 0) ||
    (n < 0 && o > 0)`): the original branches on the new value's sign
    first and tests the old one's last (5 off). Its angle's wrap matched
    with `pi` in a local (`negu` for `-pi`, the `2 * pi` folded), and the
    clamps as `?:`s stored once.
  - `CobjetMotoHumain::LeanStep`: the bike and the state in swapped registers
    throughout, and the time reloaded for the division (172 off). The
    state is tested through its copy at 0x48D (`b->m_48D = b->m_48C;`
    then `b->m_48D` in the tests), which gave the `lbu` and the later
    sign extension.
- **Still asm.** `CobjetMotoHumain::SuspensionPitch` (474 instructions, with `MULSHIFT`s).
- **Fifth pass.** `CobjetMotoHumain::PoseParts` is written and parked, far off (231 of
  283, mostly shifted): three of the motion's and the bike's values clamped by the motor's and
  converted from radians to the game's angles (`(x << 12) / 0x6488`),
  written into the rider's model at the second argument's 0x330 (the
  body's offset at 0xB28 and four parts' angles at 0x94, 0xA94, 0xB94 and
  0xC14) when the third argument is set, and two rates at 0xD8 and 0xE0
  integrated into 0xD4 and 0xDC. The clamps keep their bounds and results
  in other registers, and the original copies the motor pointer between
  two of them. Its fields are now named in `bike.h` (0xD4-0xE0) and
  `motor.h` (0x64, 0x68, 0xAC, 0xB4, 0xB8, 0xD4-0xDC, 0x100).
- **Saved register order.** `CobjetMotoHumain::SetHitVelocity` matched with the speed at
  0x29C read through an inline accessor (`Speed15(b)`, for the starting
  value and the one subtracted after the calls): the accessor's result is
  a fresh value, which changed the order the values are born in, and the
  argument (the new position) and the second vector's address got the
  original's `$s1` and `$s0` (the permuter's find; docs/
  matching_techniques.md, "Saved register order").

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::SuspensionPitch` | parked | the suspension's pitch and springs: a first draft (wave 2) |
| `CobjetMotoHumain::LeanStep` | matches | a state stepped (group 2k) |
| `CobjetMotoHumain::StepBeforePitch` | matches | empty |
| `CobjetMotoHumain::PitchStep` | matches | the angle and its rate integrated |
| `CobjetMotoHumain::LimitStep` | matches | the motion pulled back |
| `CobjetMotoHumain::SurfaceGrip` | matches | the flags from the kind of ground |
| `CobjetMotoHumain::PoseParts` | matches | the rider's model posed (group D3c) |
| `CobjetMotoHumain::SetHitVelocity` | matches | the bike placed |
| `CobjetMotoHumain::SetFrameTime` | matches | the speed's fractions |
| `CobjetMotoHumain::OffRoad` | matches | whether the flag at 0x14F is set |
| `CobjetMotoHumain::TurnReset` | matches | the vector at 0x45C and the values after it reset |
| `CobjetMotoHumain::Wobble` | matches | a value from the channel at 0x4E0 |
| `CobjetMotoHumain::SteerAnalog` | matches | the channel at 0x378 set or eased |
| `CobjetMotoHumain::SteerDigital` | matches | the value at 0x46C eased |

## Near-misses pass

- **`CobjetMotoHumain::LimitStep` matches** (3 off before): one variable holds the bound
  and then the length (`l = f(...) >> 3; if (l + 0x80 < a) { l =
  VecLength64(...); ...`). With two variables the shifted bound stayed in
  `$v0` and the sum reused it; as one variable doing two jobs its value stays
  in `$v0` and the sum goes to `$v1`, as the original.

## Wave 2, group 2: `CobjetMotoHumain::SuspensionPitch`

Written and parked as a first draft (17 opcode runs out of place): the
two wheels' heights' difference over the wheelbase (`m_14C`, kept within
+-0xC00) and a pitch asked for (by the motor's kind at 0x58, the bike's
flags at 0x14A, 0x14F, 0x2DF and 0x4D8, its speed, the race's state 7)
share the motor's weight (`m_148 * 98 / 10`) between the wheels. Each
wheel whose motion (`m_5D0`) is on the ground pushes its spring (the
motor's stiffness and damping at 0xE0 to 0xEC, raised by its tuning
entry's second byte) into 0x318, and the share into 0x30C, through
`MULSHIFT`s. The motion is read through `b->m_5D0` each time (the
permuter's find: with a local, the layout was further off).

## Wave 3, group 1: `CobjetMotoHumain::PitchStep`

From 5 to 3 off: the second sum added to `m_400` in place (`b->m_400
+= ...`) and the test written on the field, which gives the new value
the original's register (`$v0`). Left: the test's layout. The original
branches on the new value's sign first (`bltz`, to the second clause's
last test), then on the old one's (`bgez` to the end), then `bgtz` on
the new one to the store, and falls into the second clause's last test
(`blez` on the old one), which is false on that path. Every order of
the two clauses, the clauses as nested `if`s (both ways round, which
gives the order but not the fall-through: GCC keeps a `j` and a second
store), and a ternary were tried; a 15-minute permuter run found
nothing.

## Group 2c, wave 4: `CobjetMotoHumain::PitchStep` matches

The sign test written as "one of them is negative and one is positive",
`(n < 0 || o < 0) && (n > 0 || o > 0)`, gives the original's branches:
`bltz` on the new value to the second group's test on the old one,
`bgez` on the old one to the end, `bgtz` on the new one to the store,
and the fall into `blez` on the old one. The equivalent
`(o < 0 || n < 0) && (n > 0 || o > 0)` is 2 off; written the other way
round inside the second group, 3. Found with a `tools/sweep.py edits`
spec of fourteen equivalent conditions.

## Group 2i, wave 4

A greedy `tools/sweep.py` pass (keep the best variant, sweep again):
`CobjetMotoHumain::PoseParts` from 231 to 68 off (`SetSV15(&s, 0, 0, a)` in a
`do { } while (0)`, the 0xA94 store after the motor's read, `e`'s shift
split off) and `CobjetMotoHumain::LeanStep` from 172 to 143 (three stores in
`do { } while (0)`s). Both still parked.


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `CobjetMotoHumain::SuspensionPitch`: 413/236 -> 416/134. Four statements in `do { } while
  (0)` (`f = g * (t + 0x1000) / 4096 << 12`, `f += x`, `kd += 100`, the
  clamp of `c`) and two splits (`w = m->m_14E * 1000; w /= b->m_298;`,
  `f = -(...); f <<= 12;`).
- `CobjetMotoHumain::LeanStep`: 143/106 -> 100/48, one split: `h = b->m_498; h /= 2;`.
- `CobjetMotoHumain::PoseParts`: a swap and a `do { } while (0)` took it from 54 to 51
  aligned but 68 to 227 by position (one instruction more); not kept.

### Second batch

- `CobjetMotoHumain::PoseParts`: 68/54 -> 68/44, the turn's angle computed before the
  `ANG15` macro, in a statement of its own (`a = (mo->m_D4 - g) * mo->m_DC
  / 4096 >> 5; a = ANG15(a);`, as the second one already was).

## Group 2k

`CobjetMotoHumain::LeanStep` matches (100/34 -> 0). Read against the asm, the parked C
had a wrong field: the lean's share divides `m_29C` (the speed loaded into
`$v1` for the `> 0x1E000` test just above, and still there at the `div`),
not `m_490` (34 -> 27 aligned). Then, in the original's order:

- the lean's sign picks the quarter in an `if`/`else`, each side with its
  own `/ 4` (the two `sra`s cross-jumped into one), into a local stored
  once; `go = 1` before the division (it fills the `bgez` delay slot of the
  divisor's rounding): 27 -> 19 aligned, 136 -> 73 by position;
- the four `do { } while (0)`s and the split `h = b->m_498; h /= 2;` an
  earlier greedy sweep had kept dropped: they had only been making up for
  the wrong field (73 -> 3);
- the clamp written `if (h < -q) c = -q; else if (h <= q) c = h; else c =
  q;` (the original branches on `q < h` to the join with `q` in the delay
  slot and falls through to `c = h`), and the run counter `if ((s8)m_48C !=
  m_48D) m_48E = 0; else m_48E++;`: 0.

`CobjetMotoHumain::PoseParts`: its one `do { } while (0)` (around the third `SetSV15`)
dropped too, 68/35 -> 61/33. Left: its three clamps put the negated bound
in a scratch register and copy it, where the original negates straight
into the result's register; the clamp forms that matched
`CobjetMotoHumain::LeanStep` don't help here (44 aligned), and the motor's copy into
`$a1` for the `m_D8` read is the open problem (matching_techniques.md).

### Second batch

- `CobjetMotoHumain::PoseParts`: 61/33 -> 63/20. The first and last clamps written
  lower bound first, `a = -lim; if (x >= a) { a = lim; if (x <= a) a =
  x; }` (the original negates the bound straight into the result's
  register, then branches to the join with `lim` in the delay slot and
  falls through to `x`; the ternary and the `if`/`else if` chain negate
  into a scratch register and copy it); the half bound read again,
  `b->m_motor->m_B8 / 2` (the original reloads `m_B8` there: found by
  comparing the loads' offsets of the two builds). The second clamp
  doesn't take that form (28 aligned).

## Group 2l, wave 4

`tools/try_func.py --fields` on both parked functions: no wrong
members. `CobjetMotoHumain::SuspensionPitch` reads `m_4D8` with `lb` where ours had `lbu`
(`!(s8)b->m_4D8` tests the zero-extended byte; `!*(s8 *)&b->m_4D8` reads
it signed: 120 -> 119 aligned), and keeps `m_14E` in `$s0` (as `lhu`)
for the first spring's product where the original reloads it after the
inner `MULSHIFT`.

- `CobjetMotoHumain::PoseParts`: 63/20 -> 246/15 (position / aligned). The second clamp
  (`m_B8`) written lower bound first like the other two, `c = -lim; if (g
  >= c) { c = lim; if (g <= c) c = g; } g = c;`, now takes the original's
  shape (it didn't before because the 0xA94 store sat after the motor's
  read, which sweep had kept: back in source order, the store first). The
  roll's `t = b->m_3FC; t = -t;` (negated after its load) puts the
  `m_3FC` load before `m_100`'s in the join, as the original, filling the
  load delay. What's left is the motor's copy (`addu $a1, $a2` before
  the `m_D8` read, the open problem): the one missing instruction shifts
  everything after it, hence the position count.

## Group 2n, wave 4

`CobjetMotoHumain::PoseParts` (15 aligned): the motor's copy for the `m_D8` read. The
copy is in the first clamp branch's delay slot, so it comes before the
clamp. Inlines whose parameters copy the motor were tried: the lean's
`(a - m->m_D8) >> 9` with the motor first or second, and with the clamp
as an inline argument or not. They give the same code (15) or worse (19,
`f - m_B4` passed straight in). Parameter copies don't survive CSE here
either.

### Second batch

- `CobjetMotoHumain::SuspensionPitch` (119 aligned):
  - The pitch's clamp as an `if`/`else if` chain: 117 aligned, but 434
    built (the original's 432). In the original the division's result
    stays in `$a2` and is copied into `$a3` in the last arm's delay slot.
  - The difference written in two or three steps (`d = ...; d >>= 5; d =
    (d << 12) / m->m_14C;`) changes nothing.
  - The first spring's `m_14E` read through `b->m_motor`, or `w` taken
    from `b->m_motor`, so that it is read again as in the original, is
    worse (170 aligned). So is `w`'s division in one statement (141).

## Group 2o, wave 4

- `CobjetMotoHumain::SuspensionPitch`: 119 -> 107 aligned. The three clamps (the pitch's
  difference, the asked pitch within 0x999 and within 0x1000) written as
  `x < -X ? -X : x > X ? X : x`: the original tests the lower bound,
  then sets the upper bound in the second test's delay slot and copies
  the value in the jump's, which is this form's layout. With `<=` (the
  old form) or as `if`/`else if` chains it is 107 to 182.
- Without any of the three `do { } while (0)`s it is worse (111 to 145).
- Left: GCC keeps `m_14E` from `w`'s read (`lhu` into `$s0`); the
  original reads it again (`lh`) after the first spring's inner
  `MULSHIFT`, and reads `b->m_motor` again in the second spring. A
  `MULSHIFT` with a `"memory"` clobber on the inner product gives
  exactly those reads, but the registers are renamed through the whole
  function (159 aligned), so it isn't kept.

## Group D3

`CobjetMotoHumain::PoseParts` (15 aligned, unchanged). The original's `addu $a1, $a2`
before the first clamp is a second pseudo for the motor read after the
clamp's join (`lw 0xD8($a1)`), allocated before `mo` (so it gets `$a1`
and `mo` `$a2`). Every spelling tried folds it back into `mo`: the read
as `b->m_motor->m_D8`, a block-local copy `Motor *m2 = mo;` used for
`m_D8`, the clamp and the `m_D8` read in an inline taking the motor
(with or without the subtraction), and `m`/`mo` reloaded after the draw
block in four orders (17 aligned at best). The permuter's best merges
`a` into `g` (one variable for all the angles), 15 aligned, not kept.

## Group D3b

`CobjetMotoHumain::PoseParts` (15 aligned, unchanged). The copy the original reads
`m_D8` through can't be in the first clamp's join block: CSE would fold
it there. So it has to be made before the clamp. A copy made there
(`Motor *m2 = mo;` or `m2 = b->m_motor;`, before or after the `m_B4`
reads, in a `do`, with the clamp also through `m2`) survives the first
CSE but not the rerun after loop: its dump shows `m2` replaced by `mo`
in the `m_D8` load (it follows the clamp's path to the join). Built
with `-fno-rerun-cse-after-loop`, the whole function is far off (85
aligned), so that flag isn't the answer either.

## Group D3c

**`CobjetMotoHumain::PoseParts` matches** (15 aligned to 0, 246 off by position).
1. The motor is never kept in a local: every read is `b->m_motor->...`,
   and the draw blocks no longer reload `m` and `mo`. CSE folds the
   reads before the clamp's join into one load. The 0xD8 read after the
   join is one CSE doesn't reach, and GCSE finds it fully redundant: it
   copies the first load into a register of its own right after it (the
   original's `addu $a1, $a2` in the first branch's delay slot) and reads
   0xD8 through that copy. The reads after the draw block's stores are
   partially redundant, so PRE reloads them at the end of the draw block,
   in the order the expressions came: `m_nextState`, `m_58`, `m_motor`.
   That is the original's `lw $t0`, `lbu $t1`, `lw $a2` there, and the
   non-draw path keeps the first load. With `mo` as a local, CSE uses
   `mo` for 0xD8 and there is no copy. Group D3b found a copy made in
   the source folded back, and this is why.
2. The first and last clamps' upper bound is compared as itself,
   `if (f <= b->m_motor->m_B4) a = f; else a = b->m_motor->m_B4;` inside
   the `f >= -bound` test (12 aligned, 15 off by position). The original's
   `slt` compares the bound's register and sets the result in the delay
   slot. With `a = bound; if (f <= a) a = f;` the compare reads `a`'s
   copy.
3. The pitch angle (0xA94) and the roll (0x94) are each computed in a
   block-local variable of their own (`p`, `ro`), with their `ANG15` and
   their draw block inside the block. With the function's `a` reused
   for both, the registers of `a` and the roll's bound were swapped
   (9 to 0).

## Group D8

`CobjetMotoHumain::SuspensionPitch` (107 aligned) is the same case as `CobjetMotoHumain::PoseParts`:
the original loads the motor (`lw $t2, 0x5A0`, read once for `m_14C`),
copies it in the clamp's delay slot (`addu $t5, $t2`), reads the first
spring through the copy, and reads the join's `m_14E` and the second
spring through the load (reloaded into it after the `m_pitchDamping`
store). The parked C (`m` for the whole function) has the same two
registers with the roles swapped: the spring through the load, the
copy for the join. With no `m` (every read `b->m_motor->...`) the roles
come out as the original's, the `lhu` of `m_14E` kept from `w`'s read
goes (read again with `lh`, as the original), but the allocation moves
one along (the bike in `$t2` for `$t1`: the next state's copy for the
second spring takes `$t0` first), and the count is 156. Block-local `m`s
in either spring fold to the same; a greedy sweep from it gets 154.
What is left besides the registers: both inner `MULSHIFT`s' results
copied out of `$s0` (`addu $v0, $s0`) before the outer one's shift
constant takes `$s0`, i.e. the original is one register short there.
Kept as it was (107).

## Group D11b

`CobjetMotoHumain::SuspensionPitch` (107 aligned): `CobjetMotoHumain *const b` (the
`TrackPlaceBike` fix: `b` isn't spilled here) changes nothing. Not taken
further.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `CobjetMotoHumain::SuspensionPitch`: six `sub`s, all `MULSHIFT`'s (0x8002F958,
  0x8002F988, 0x8002F9CC, 0x8002FAF0, 0x8002FB24, 0x8002FB6C). It saves
  `$s1` at 4 and `$s0` at 0, in that order: GCC's.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D48 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, 433 built). By opcodes (registers
ignored) it is 11 off. One is the extra `lhu $s0, 0x14E` at the top:
`-fno-gcse` removes it, so it is PRE keeping the first spring's
`(int)m->m_14E` from `w`'s read (the original reads it again with `lh`
after the inner `MULSHIFT`). Group D8's form (no `m`, every read
`b->m_motor->...`) has no such load and is 10 off by opcodes (430
built, 156 aligned): what is left there is the prologue saving `$s1`
too, the `f += x` after the spring's `mult`, the inner `MULSHIFT`s'
results copied out of `$s0` (`addu $v0, $s0`) before the outer's shift
takes `$s0`, and the second half's motor reload. The inner product in
a block-local, a `do`-set local, or in `x` or `kd` (each spring, or
both): 156 to 181 in D8's form, 107 to 116 in the parked one.

## Group D56

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged): read against the
original only (the difference's two loads swapped, `d` in `$a2` where
ours is `$a0`, the motor's copy `$t5` where ours is `$t9`); no new form
tried within the time.

## Group D58 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). Read from the `-dG`
dump: the motor's copy (`$t9`, the original's `$t5`) and the next
state's (`$t5`, the original's `$t7`) are GCSE's PRE reaching registers
for `b->m_motor` and `b->m_nextState`, copied right after their first
loads as in the original; the original uses the copy for the plain
reads (mass, `m_14E`, `m_E4`/`m_EC`/`m_A8`/`m_16C`, the next state's
flags) and the first load for `m_14C` and the setups (`m_170`), ours
the other way round. The extra `lhu $s0, 0x14E` is PRE too: expression
`(mem:HI (plus m 334))` of `w`'s read, redundant with the inner
`MULSHIFT`'s `(int)m->m_14E`, the reaching register a halfword (hence
`lhu` and the `sll`/`sra` before the outer `mult`).

- The difference: `c = (front - rear) >> 5; d = (c << 12) / m->m_14C;`
  gives the original's two loads (`$v1` first, 105 aligned) but the
  shift in `c`'s `$a3`; `d` set twice in any split (`d = ...; d >>= 5;
  ...`), its loads read first in a block, or `fy`/`ry` locals: 107.
  `d` pinned to `$a2` (and `c` to `$a3`): 105 to 119 (the pin makes the
  shift `sll $a2, $a2` where the original shifts into `$v0`).
- Plain `b->m_motor->` reads for any of the first half's fields (the
  setups, `m_14C`, the inner `m_14E`, `w`, the mass, the springs': 32
  mixes), a `MotoState *n` local for the travels or the flags: 107 to
  178; the inner `m_14E` plain removes the `lhu` (430 built), but CSE
  merges the reads into one pseudo again and `$s1` is no longer saved,
  which renames `b` (`$t2`) throughout (158).
- The inner `m_14E` through a `volatile short *`: no PRE, but a `lhu`
  and its `sll`/`sra` (volatile, combine leaves them) where the original
  has `lh`: 117; `w`'s too: 130 to 170.

## Group D66 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). #1100's form (the
values read from the loaded value written before its copy is made):

- The original's first load of `b->m_motor` (`$t2`) serves `m_14C`, the
  setups' `m_170` and base in both springs, the torque's `m_14E` and the
  whole front spring; its copy (`$t5`, made in the clamp test's delay
  slot) serves the mass, `w`'s `m_14E`, the back spring's
  `m_E4`/`m_EC`/`m_A8`/`m_16C` and the inner `MULSHIFT`'s `m_14E`.
- `Motor *m0 = b->m_motor;` with `d` computed from `m0->m_14C` and then
  `m = m0;` (or `d` from `b->m_motor->m_14C` and then `m =
  b->m_motor;`), after `d`, after `c` or after the next-state test: the
  copy is then made where the original's is and the mass and `w` read it
  (`$t3` here), but `b` moves to `$t2`, the load to `$t9` and the rest of
  the function a register: 150 to 167. With `d` split through `c`, `x`,
  `g` or `d` itself (D58's two-load form): 150 to 153.
- On top of that, the back spring's setups through `b->m_motor` and the
  front spring through `b->m_motor` (or a block-local `Motor *n`): 150,
  the front spring then reads a third register (`$t1`), not the first
  load's.

## Group D68 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). Why `b` moves in
#1100's form (`Motor *m0 = b->m_motor;`, `d` from `m0->m_14C`, then `m =
m0;`), from `tools/regprio.py`: GCSE's copy propagation replaces `m` by
`m0` in the later blocks, so `m` keeps 8 references over 41 insns
(priority 5854) and is allocated before `b` (41 over 590, 3475). It
takes `$t1`, `b` `$t2`, and every later pseudo moves. The original's copy
(`$t5`) serves reads as far as the back spring, a long life and so a
low priority, allocated after `b` and the first load.

- The copy kept from copy propagation: `Motor *mc = m; OPAQUE(mc);`
  (match.h), with `m` the first load, before or after `c`'s clamp or
  after the next-state test, and the mass, `w`, the back spring's
  `m_E4`/`m_EC`/`m_A8`/`m_16C` and the inner `MULSHIFT`'s `m_14E` read
  through `mc` (the setups' through `m` or `mc`): the copy is then
  `$t5`, as the original's, but PRE adds a second copy of the first
  load (`addu $s0, $t2`, for the torque's and the front spring's
  `b->m_motor`), `$s2` is saved, and the clamp's branches come out
  differently: 125 to 128 aligned (434-436 built). Without the `OPAQUE`
  every placement compiles to the current code (107).

## Group D74 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). D68's lead, `m`'s
priority under `b`'s in #1100's form (`Motor *m0 = b->m_motor;`, `d`
from `m0->m_14C`, then `m = m0;`: 150 aligned, 433 built), with
`KEEP_LIVE(m)` (match.h) to lengthen `m`'s life (copy propagation leaves
it 8 references over 41 insns, 5854, over `b`'s 3475):

- After `w`: 156 (432 built). After the back spring's damping add: 150
  (437). At the end of the back spring's block, after it, or at the
  function's end: 148 (435). There `m` has 10 references over 261 insns
  (1149) and `b` takes `$t1`, the original's, but `m0` (1613) falls
  behind a PRE temporary (1714) and takes `$s0` (so `$s2` is saved), `m`
  `$t6`, and PRE still makes a second copy of `m0` (`$t3`) for the plain
  `b->m_motor` reads: the original has one copy (`$t5`) and the first
  load in `$t2`, which serves `m_14C`, the setups and (reloaded after
  the damping store) the torque and the front spring.
- Not tried within the time: `KEEP_LIVE` on `b` (it needs some 23 more
  references, at loop depth 0, to pass 5854).


## Group D78 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). D74's lead: on its
`kback` form (#1100's `m0`/`m`, `KEEP_LIVE(m)` at the end of the back
spring's block: 148 aligned, 435 built, `b` in `$t1`), give `m0` more
references so it ranks over the PRE temporary.

- `KEEP_LIVE(m0)` once, twice or three times right after `d` (before `m =
  m0;`, so its life doesn't grow): `m0` rises to 13 references, 2053,
  over the PRE temporary's 1714, and takes `$t2`, the original's first
  load register. But the load itself is a third pseudo (`lw $s0,
  0x5A0($t1)`, 6 references over 218 insns, 550, last but one in global
  alloc, so `$s0` and `$s2` is saved), and `m0` and `m` are both copies of
  it (`addu $t2, $s0`, `addu $t6, $s0`): 142 aligned, the same for one to
  three. So the load's own pseudo is what has to rank first; in the
  original it is `$t2` with a single copy (`$t5`).
- The back spring's setups read through `m0` (`m0->m_config.m_setups[
  m0->m_setup]`, with `m_16C` through `m` or `m0`): no change (148). Copy
  propagation has already made them the same pseudo.

## Group D82 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). #1158's lever (an
`OPAQUE` on the PRE source, so copy propagation can't fold PRE's copy
back into it): `Motor *m = b->m_motor;`, `d` from `m->m_14C`, then
`OPAQUE(m);` (match.h; chunk_15 doesn't include it yet), and the reads
the original makes through the copy (the mass, `w`'s `m_14E`, the back
spring's `m_E4`/`m_EC`/`m_A8`/`m_16C`, the inner `MULSHIFT`'s `m_14E`)
written as `b->m_motor->`. With the asm after the clamp (before the
next-state test) and all four groups, the top is the original's: the
load in one register, PRE's copy made in the clamp test's delay slot
(`addu $t5, $t0, $zero`), and the mass and `w` read through the copy.
But the load is `$t0` (the original's `$t2`), `b` is `$t2` (the
original's `$t1`), only `$s0` is saved (the original also saves `$s1`),
and the function is 430 built for 432: 159 aligned. A grid of the
asm's place (after `d`, after the clamp) by which of the four groups
go through `b->m_motor` (16 variants) ranged from 112 to 180. The
torque's `m_14E` through `m` as well: 175-180. None got back to 107.


## Group D83 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). #1163's lever (an
`OPAQUE` that makes CSE forget a register's equivalence with a load, so
a later read of the same memory stays a load). The original reads
`m_14E` again in the back spring's outer `MULSHIFT` (`lh $v1,
0x14E($t5)`). Ours keeps it from the top in `$s0` (`lhu $s0`, sign
extended at the use). Tried with match.h included: the read for `w`
in a block-local behind `OPAQUE` (`int s = m->m_14E; OPAQUE(s); w = s *
1000;`) 119; `OPAQUE(w)` after `w`'s first set 110, after the division
109 (432 built, the original's count, and 164 off by position for 401,
but the `lhu $s0` is still there, so it isn't CSE's); `OPAQUE(m)` before
the back spring, before its outer `MULSHIFT` or after `x`, with or
without `OPAQUE(w)`: 114-163.

## Group D85 (tries, nothing kept)

`CobjetMotoHumain::SuspensionPitch` (107 aligned, unchanged). Read the original's
motor and next-state registers against D83's `OPAQUE(w)` form (109
aligned, 432 built), with an opcode-only count (registers masked,
aligned): that form is 32 opcodes off; the forms below get to 17, but
their registers come out further from the original's, so the aligned
count goes up (155-171). They are written down as the likely source
shape, not kept.

- **Where the original reads the motor.** The first load (`$t2`) serves
  `m_14C` and both springs' setups (`m_170`); PRE's copy (`$t5`) serves
  the mass, `w`'s `m_14E`, the back spring's `m_E4`/`m_EC`/`m_A8`/`m_16C`
  and its inner `MULSHIFT`'s `m_14E`. After the back spring the motor is
  loaded again into the same `$t2` (hoisted over the damping store by
  sched2) and that serves the first torque's `m_14E` and the whole front
  spring; the front spring's inner `MULSHIFT` and the last torque load it
  once more. That is one `Motor *m` set twice (`m = b->m_motor;` at the
  top and again just before the first torque, `MULSHIFT(f, m->m_14E,
  24)`, the front spring through it), with the reads PRE's copy serves
  written `b->m_motor->...`. A set-twice `m` isn't PRE's reaching
  register, so PRE makes its own copy, as the original's `$t5`, and the
  `lhu $s0` of `m_14E` goes. 430 built, 21 opcodes off (171 aligned).
- **`ka *= x;`** (the back spring) and **`ka = -ka * x;`** (the front),
  with `f + ka`/`f += ka` after: the product goes in `ka`'s register (the
  original's `mflo $a1` with `x` in `$a3`), 21 opcodes off, 165 aligned.
- **`f += ka;` without its `do { } while (0)`**: sched1 puts the add
  after the damping's `mult`, as the original's: 17 opcodes off (429
  built, 160 aligned). Moved after the damping statement instead, `$s1`
  is saved as in the original (431 built, 171 aligned), but the add
  comes at the end of the block.
- **What is left by opcodes**: the original's `$s1` save and restore, and
  a copy after each spring's inner `MULSHIFT` (`addu $v0, $s0, $zero`,
  `addu $v1, $s0, $zero`). The original's inner result is in `$s0` and
  the product it multiplies is in `$v0`: the asm's `"=&r"` output was
  given the register of the input that dies there (`$v0`), and reload
  then puts the output in a spill register (`$s0`) and copies it back.
  That is also why it has two spill registers: the shift 13 goes in
  `$s1` while `$s0` holds the output, 29 in `$s0`, the torques' 24 in
  `$s1`. Ours never gives the output the input's register:
  `tools/localalloc_trace.py` shows the inner result (`r_`, block-local)
  tried over a widened life (sched2's `fake_birth`/`fake_death`) that
  overlaps the product's, so `$v0` is skipped and it takes `$a1`. In the
  original the result, or the product, is probably a global-alloc pseudo
  (global alloc doesn't see the earlyclobber conflict either, and doesn't
  widen lives).
- Tried for that, on the 17-opcode form, none giving the copy: the
  product in a variable (`kd = -kd * (...)`), with `f += ka` before,
  after or in a `do` (159-181); the inner result in a block-local, `kd`,
  `x`, `ka` (152-192); the result set in a `do`, or `KEEP_LIVE`/`OPAQUE`
  on it after (match.h; 148-164).

## Group D86 (107 to 15 aligned, kept)

`CobjetMotoHumain::SuspensionPitch`: D85's missing copy after each spring's inner
`MULSHIFT` (`or $s0, ...; addu $v0, $s0, $zero`) is the asm's output
given the same pseudo as its input: `MULSHIFT_TO15(p, p, w, 13)`, a
chunk-local form of the macro that writes its result into `p` (the same
instructions and constraints). With one pseudo for the product and the
`"=&r"` output, both get one register, and reload has to move the output
through a spill register and copy it back, which is the original's code;
it is also why the original saves `$s1` (the shift 13 takes the second
spill register). Measured against the alternatives:

- **The constraints aren't it.** `r_` as plain `"=r"` (it may share `a`
  or `b`, which `mult` has read before `mfhi` writes it; not `s`, which
  `srlv` reads after), both outputs `"=r"`, `t_` alone `"=r"`, the
  outputs or inputs in another order: the same code for this function
  (107), so ours never wanted to give `r_` the product's register.
  `s` tied to a third output (`"=r"(s_)` with `"2"(s)`, the only way to
  keep the outputs off `s` without `&`, and correct for every use) is
  worse everywhere (an extra copy of each shift). The table is in
  issue-65's Group D86.
- **`p = MULSHIFT(p, w, 13)`** (the header's macro): with `p` global
  (`kd`, `x`) it gives the copy (133 from the 160 of D85's 17-opcode
  form), but `r_` is still a pseudo of its own, and with `p` block-local
  local alloc keeps `r_` off `p`'s register (160, no copy). The output
  written straight into `p`: 68, block-local.
- Then `x = ...; x >>= 5;` for both springs and `f = ...; f <<= 12;` for
  the front force (42, 432 built), and `tools/sweep.py greedy`: the clamp
  of `d` in a `do { } while (0)`, the front spring's `kd` read after `x`,
  the back spring's setup read through `b->m_motor` (the motor, PRE's
  copy and `t` take the original's `$t2`, `$t5`, `$t3`): 15.
- Left: `d` in `$v1` (the original's `$a2`; `d = ... >> 5; d = (d << 12)
  / ...` and the other splits change nothing), and the back spring's
  `f += ka` scheduled before the damping's loads where the original has
  it after the product's `mult` (after the product, the inner `MULSHIFT`
  or the damping: 15, 80, 163).

## Group D86b (15 to 0 aligned, matched)

`CobjetMotoHumain::SuspensionPitch` matches. The two things D86 left:

- **The back spring's `f += ka` after the damping's `mult`.** Not
  sched1's order (it puts the add at the block's top in every form,
  priority 1) but sched2's: in the original the add sinks into the
  `mult`'s latency because none of the three loads before it is in
  `ka`'s `$a1`. Ours gave the third load `$a1`: the product, tied to the
  `negu`'s result, takes `$v0` first over its stretched life
  (`tools/localalloc_trace.py`: `tried=[9,25)`), and the state pointer,
  which died right before the `negu`, overlapped it there and took
  `$v1`, leaving the travel `$a1`. With the change of travel read into a
  variable before the add (`int v = ns - st; f += ka; int p = -kd * v;`)
  sched1 reads the state pointer first and puts the other load between
  its death and the `negu`; the pointer gets `$v0`, the travel `$v1`, and
  sched2 does the rest (15 to 9). A `DELAY_SLOT_BARRIER()` before the add
  gave the same, written plainly it isn't needed.
- **`d` in `$a2`.** The quotient of a division is always a new pseudo
  (expand_divmod), and CSE keeps it as the head of `d`'s class because
  `d` dies within the CSE block; the subtraction and shifts before it
  are then block-locals tied to the loads' `$v1`. The original's
  subtraction, shift and quotient share `$a2`, so they are one global
  pseudo: a variable that lives on. `t` (the pitch asked for, set to 0
  further down) computed as `t = a - b; t >>= 5; t = (t << 12) / n;` (9
  to 4; `kd` reused the same way gives the same, `ka`, `x`, `k`, `w`, `g`
  are worse, 16 to 72), and the clamp's `do { } while (0)` (a greedy find
  for the old shape) removed: in the loop the compare's references count
  twice, and local alloc gave it `$v0` before the shift's temporary,
  which then took `$v1` (4 to 0).

Tried on the way, not kept: `d` pinned to `$a2` (`register int d
asm("$6")`, 6 to 8: local alloc's copy suggestions put the loads in it),
the shift's temporary pinned to `$v0` as well (6), `OPAQUE(d)` after any
of the steps (9 to 15), the computation inside the clamp's `do` or with
the `do` around part of it (9 to 13), the damping's product in a
function-wide `p` (62 to 85).
