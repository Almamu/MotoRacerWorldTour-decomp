# The game's chunk_10: the bike's gearbox (#11)

More of the bike's methods (chunk_09): changing gear up and down, the
gearbox's states, the engine speed from the speed asked for, its
position's two ends, a reset. One file, `src/langimg/chunk_10.cpp`,
0x80025614-0x80027614.

20 functions: 15 match, 4 are parked, 1 is still asm (after wave 3,
group 1).

## The settings

As chunk_09: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks, no small globals (`langimg.chunk_10_*`).

## The bike's header

The bike's struct moved from chunk_09 to `include/langimg/bike.h`, with
`Motion`, `Frame`, `AnimChan`, what owns the bike (`BikeOwner`, its
`m_54`) and the race state chunk_09 reads. It's generated from a list of
the fields the code reads, with padding between them; three got names
here: `m_gear` (0x3FA), `m_shift` (0x2C8, the gears still to change by)
and `m_clutch` (0x2CC, the gearbox's state, as far as these functions show: 1
engaging, 2 neutral, 3 and 4 shifting up and down).

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::HitWall` | matches | the bike on its contacts: the landing, the speed along the ground, the wheels' points |
| `CobjetMotoHumain::ImpactSpin` | matches | a turn's start: its side and size, at least 400 |
| `CobjetMotoHumain::SpinStep` | matched | the timers and the impulse at m_F2 (group 1h) |
| `CobjetMotoHumain::Crash` | matches | an `SVECTOR` copied unaligned (`lwl`/`lwr`) into the owner |
| `CobjetMotoHumain::CrashedStep` | matches | values decaying towards their floors |
| `CobjetMotoHumain::PutBack` | matches | the bike's reset |
| `CobjetMotoHumain::PlaceWheels` | matches | once `VecShr` was declared to return its vector, as it does |
| `CobjetMotoHumain::DriveForce`, `CobjetMotoHumain::EngineSpeedAt`, `CobjetMotoHumain::WheelSpeedAt` | match | the motor's functions in the current gear |
| `CobjetMotoHumain::EngineTorque` | matches | the torque at an engine speed, scaled by the clutch and the bike's state: the clamp's copy kept by taking the minimum into the clamp's variable (group 1n; `OPAQUE` before) |
| `CobjetMotoHumain::EngineSpeedStep` | matches | the engine speed's step (wave 9: the ratio's byte offset in `d`) |
| `CobjetMotoHumain::LimitDrive` | matches | the drive cut by the clutch and the limit, and the engine speed asked for (group 1) |
| `CobjetMotoHumain::ClutchStep` | matches | the clutch's engagement: its unsigned copy taken in the first test (wave 4) |
| `CobjetMotoHumain::GearboxStep` | matched | the clutch's states (group 1h) |
| `CobjetMotoHumain::ShiftUp` | matches | up a gear |
| `CobjetMotoHumain::ShiftDown` | matches | down a gear: the gear below in its own variable (`int g = cur - 1`) |
| `CobjetMotoHumain::InNeutral`, `CobjetMotoHumain::EngageClutch` | match | in neutral; engaging |
| `CobjetMotoHumain::MatchEngineSpeed` | matches | the engine speed clamped; `m_2BE` follows it down, the field on the right of the test (wave 3) |

- **Compare in the original's order.** `CobjetMotoHumain::CrashedStep` loads `m_130`
  before `m_12E` only when the test is written `b->m_130 > b->m_12E`; GCC
  loads the operands of `<` and `>` in the order they're written.
- **A new local for a result.** `v = w - w / 16` rather than `v -= v /
  16` puts the result in another register, as the original has it
  (`CobjetMotoHumain::CrashedStep`).
- **A store moved up.** `CobjetMotoHumain::PutBack` matched with the motor's lowest
  speed stored right after the first two calls; written where it seemed
  to belong (before a third call), the load came too late.

## Group 1: `CobjetMotoHumain::EngineTorque`, `CobjetMotoHumain::EngineSpeedStep`, `CobjetMotoHumain::LimitDrive`

- `CobjetMotoHumain::LimitDrive` matches. The clutch's factor reuses one variable
  through the three cases; `m_2C0 > m_2C4` (not `m_2C4 < m_2C0`) loads
  the two in the original's order. The engine speed asked for is
  clamped to plus or minus the top speed twice, through an inline
  (`Clamp10`) whose arms are `x < -l`, `x <= l` (keep), else `l`: with
  `l < x` as the second test, or a ternary, the branches come out in
  the other order. `m_2DC` is an `s8` (`lb`).
- `CobjetMotoHumain::EngineSpeedStep` is 9 off. What it took: the clamp bounds as `short`
  locals, `hi` kept in `$s3` like the original's (a constant GCC can't
  put back into `slt hi, x`); the last clamp a ternary whose kept arm
  is a `u16` copy of the field read first (the original loads it with
  both `lh` and `lhu`); the step's clamp written `in <= 0x1000` as the
  middle arm, after `in /= 4096` on its own line; the second inertia
  term in steps (`q` first, then the product into a local, then added).
  Left: that term's gear ratio is read through `m + 0x6C` formed first;
  GCC folds the 0x6C into the load in every form tried. `m_2E2` is an
  `s8`.
- `CobjetMotoHumain::EngineTorque` is 127 off (one instruction short): the clutch's two
  cases each end with their own `MULSHIFT`, which cross-jumping merges
  as the original's; the clamp to 0..1 is a ternary. Left: the original
  copies the clamped ratio into another register before its `min`, and
  `m_2F0` is in another register, which moves everything after it.

## Wave 2, group 3: `CobjetMotoHumain::ClutchStep`

From 11 to 7 off, the permuter's find: the clutch's middle `if`/`else`
chain wrapped in `do { } while (0)`, which puts the call's result in
`$a0` as the original. Left: the two loads of 0x28E (`lh`, `lhu`) in
each other's registers.

## Wave 3, group 1: `CobjetMotoHumain::MatchEngineSpeed`

Matches. The original reads `m_2BC` after its clamp twice before the
branch, `lh` for the test and `lhu` for the copy, and sets the copy's
register to 0x1000 on the clamp's side: that's GCC's global CSE
(egcs's `-fgcse`, on at `-O2`) making the field's later read available
on both paths, not a local. Written all through the field, `if (b->m_2BE
> b->m_2BC) b->m_2BE = b->m_2BC;`, it matches; with the operands the
other way round (`b->m_2BC < b->m_2BE`) the shape is the same but GCC
reads 0x2BE after the sign extension and fills the clamp's branch slot
from the target (15 off). See docs/matching_techniques.md, "A field
read twice, `lh` and `lhu`, by GCSE".

## Wave 4, group 1: `CobjetMotoHumain::EngineSpeedStep`

From 9 to 3 off: the second ratio is read through a pointer that is
assigned inside the test, after `m_28C`'s: `... && b->m_28C > 0 &&
(rp = m->m_ratio, c > 0)`, then `rp[b->m_gear]`. That gives `m + 0x6C` as
its own instruction, in the last test's delay slot, the way the original has
it. Taken before the `if` or at the top, GCC folds it into the load or
schedules it elsewhere. Left: the address and the gear in each other's
registers (`$v1` and `$v0`).

## Wave 4, group 1: `CobjetMotoHumain::ClutchStep`

From 7 off to matching. The original loads 0x28E twice before the first
test: signed (`lh`) for the compares and unsigned (`lhu`) for the sums. The
unsigned copy is taken in the test, `(u = b->m_28E, b->m_28E < 0x1000)`,
and the first sum is `u + b->m_290 * 5` (7 to 2). Then the `do { } while
(0)` around the middle chain, which an earlier permuter run had found, is
no longer needed and costs 2. Same idea as `CobjetMotoHumain::EngineSpeedStep`'s ratio
pointer: the original computes something in a test that is only used
after it.

## Wave 5, group 1c: `CobjetMotoHumain::EngineSpeedStep` (still 3 off)

The two registers are swapped because of their allocation order. `rp`
(set in the `if`'s test) lives across the test's last branch, so global
alloc assigns it after local alloc has already given the gear's `<< 2`
`$v0`. The original's `addu $v0, $v0, $v1` ties the sum to `rp`. Indexing
by a byte offset (`*(int *)((u8 *)rp + off)`) puts `rp` first in the
`addu`, but the gear still takes `$v0`. `rp[g]` with `g` a local,
`*(b->m_gear + rp)`, a copy of `rp`, and a cast index made no change. The
permuter found nothing in 20 minutes either.

## Wave 7, group 1e: `CobjetMotoHumain::HitWall` written (parked)

The bike on its contacts (724 instructions, untouched before), called
from chunk_38 with the front and back contacts' normals and points by
value (`Vector3 n0, n1, p0, p1`) and a bounce. With both contacts, the one
whose point is nearer the wheel's in time is kept (and 1 returned). Its
normal (`n`) takes the speed along it off the velocity; a hard landing
makes the owner fall (`m_187 = -3`, bounce 0xCCC). The speed is clamped
(0x2000 to the top speed, cut by a third on a long jump), the wheel's
point pushed out by the gap to its last place, the other wheel's set from
it and the middle into `m_5D0`, then the turn (`CobjetMotoHumain::ImpactSpin`) and the
landing's strength in `m_5C`. Written from m2c, it came to 515 off and
24 runs, then:

- **Vector copies through `VecCopyL`** where the original loads all three
  words before the stores, the first field folded (`VecCopyL(&a,
  &b->m_3C4)`, `VecCopyL(&b->m_2A0, &v)`); struct assignment where every
  offset is folded through `$t` registers (`a = b->m_360`, `d = n`).
- **The speed and its kind read once** before the bounce's choice (`int
  sp = b->m_29C;`, `b->m_58` tested twice, which CSE loads with `lbu`).
- **The call first** in `-VecDotShift(vel, &n, 17) > b->m_118 / 3`.
- **A pointer local to the stack vector** in the steep landing's branch
  (`Vector3 *pf = &f;`): its address in `$s0` as the original's, 435 off
  and 4 runs to 23 and none.
- **The flag declared before the velocity's pointer**: their spill slots
  (0xB4, 0xB8) the original's way round.

Left (16 off): the registers of two vector copies (`d = e`'s words in
`$v1`/`$v0` for `$v0`/`$v1`, and `m_5D0`'s pointer and first word swapped
in the shared tail of the four wheel cases). Other copy inlines (other
load or store orders, a temporary struct, a `Motion` pointer local) didn't
change them.

## Wave 7, group 1e: `CobjetMotoHumain::HitWall` matches

The permuter's first find (score 100 to 80) was `VecSubTo` declared
`void`; `tools/sweep.py ret` then found `VecDivTo` the same (16 off
to 4), and the last vector copy (`d = e`'s registers) went with
`VecSubTo` called as `void` (an asm-labelled alias,
`VecSubToV`, as chunk_12b's). Both return their destination
(chunk_68); this file's original saw them returning nothing.

## Group 1h: `CobjetMotoHumain::SpinStep` and `CobjetMotoHumain::GearboxStep` match

`CobjetMotoHumain::SpinStep` (59 of 59 off): the original reads m_F0 and m_F2 twice,
`lh` for the tests and `lhu` for the values kept (`sll 16` and a `blez`
where one is tested later). With `f0` and `f2` as `unsigned short`
locals (and `(short)f0 > 0` for the late test) GCC does the same; as
`short` the two loads were one `lh` (51 off). Each arm of the inner
clamps with its own `b->m_394 += d;` gives the original's layout (the
`else` arms merged by cross-jumping, the `then` arms jumping to the
shared add); one `+=` after the `if`/`else` kept another order.

`CobjetMotoHumain::GearboxStep` (56 off): the block order (state 1, states 3-4 falling
into the steering's call, then the call to `CobjetMotoHumain::MatchEngineSpeed`, state 2
last) comes from a `goto other;` in the last `else`, with state 2 after
the `return`. The call's arguments are set in each predecessor (`$a1` 0
in a delay slot on state 1's path, `$a0`/`$a1` at the top of 3-4's):
the steering (call and clamp to m_118) is an inline called at the end
of both arms, its two copies merged by cross-jumping from the `jal` on.
The 0x28E read into a local stored back to 0x28C (one `lh`), and the
clamp as `r = ...` in three arms.

## Wave 8, group 1k: `CobjetMotoHumain::EngineTorque`, 127 to 10 off

The one instruction short was the clamp's copy: the original clamps the
ratio into a temporary (`$a0`) and copies it back into the division's
register (`addu $v1, $a0`), and the minimum after it reads `$v1`. With
the clamp in a variable of its own (`k`) GCC wrote the arms straight into
`k` and had nothing to copy. Clamping into `r` itself, `r = r < 0 ? 0 :
r <= 0x1000 ? r : 0x1000;`, gives the copy and the original's registers
from there on: 154 instructions, 10 off (9 aligned), the clutch at 0x2F0
now in `$a3` and the shift constants in `$t0` as the original's. Written
`r > 0x1000 ? 0x1000 : r` it's the same; as an if/else or with a second
variable assigned back it is one or two instructions short again.

Left: the clamp itself. GCC puts the division's result in `$v0` and the
arms in `$v1`; the original's result is in `$v1` and the arms in `$a0`.
An inline returning the clamp gave the same 10.

## Group 1l: `CobjetMotoHumain::EngineTorque`, 10 off to 6 (8 to 2 aligned)

- **The clamp on a copy** (`int s = r;` and `r = s < 0 ? 0 : r <=
  0x1000 ? s : 0x1000;`). With the same variable in a test and the arm
  that keeps it (`r <= 0x1000 ? r : 0x1000`) GCC's expand takes its
  "A op B ? A : C" shortcut: the kept value is stored into the result
  before the test (`addu $v1, $v0` in the `bltz`'s delay slot) and the
  test jumps past the other arm. Every spelling folds to that form
  (`0x1001 > r`, `!(r > 0x1000)`, `r < 0x1001`); a copy in the test or
  in the arm doesn't, and then the arms are the original's (`beqz` with
  0x1000 in its slot, `j` with the copy in its slot) and the quotient
  is in `$v1` (9 to 6 off, 7 to 2 aligned).
- **The square of `m_428` read from the field twice** (`k = b->m_428 *
  b->m_428 / 4096;` and `k = b->m_428;` in the `else`): the original
  squares the field's register, not the copy in `$v0` (10 to 9 off).

Left: the 0 arm writes `r` (`$v1`) while the other two write a temporary
(`$a0`) copied into `r` after; the original has all three in `$a0`.
That's the outer `?:` writing its target straight (its test doesn't
mention `r`). With `r` in the outer test (`r < 0 ? 0 : s <= 0x1000 ? r
: 0x1000`) all three arms are in `$a0` as the original, but the copy
back into `r` goes (GCSE propagates it into the min's arm and CSE then
the slt), one instruction short (127).

## Group 1l, second pass: `CobjetMotoHumain::EngineTorque` matches

The outer test on `r` and the inner one on the copy, `r = r < 0 ? 0 : s
<= 0x1000 ? r : 0x1000;`, put all three arms into one temporary (`$a0`)
as the original, and the copy back into `r` is the one GCSE then removes
(127 off, one instruction short): with `r = T` available in the
minimum's arm, it replaces `r` there by `T`, and CSE does the same for
the `slt` once `T` lives longer than `r`. `OPAQUE(r)` (match.h's empty
asm) after the clamp makes `r` a new value neither pass can see through,
and the function matches. Nothing in plain C kept the copy: the clamp
in an inline's return value, as an if/else into a second variable
copied back, and the minimum through an inline were all 127.

## Wave 9, group 1m: `CobjetMotoHumain::EngineSpeedStep` matches

The last 3 off were the ratios' address (`rp`) and the gear's `<< 2` in
each other's registers: the offset, local to its block, took `$v0` in local
alloc before global alloc placed `rp`. Putting the byte offset in a
variable that lives into a later block makes it a global pseudo too, and
then `rp` comes first: `d = b->m_gear << 2; r = *(int *)((u8 *)rp + d);`
with `d`, the clamp's result further down, matches. The same with the gear
itself (`d = b->m_gear; r = rp[d];`) or with `a`, `e` or `lo` was still 3,
and the offset in `a` or `e` 2.

## Group 1n: `CobjetMotoHumain::EngineTorque` without `OPAQUE`

The minimum taken into the clamp's own variable, `r = r < x ? r : x;`
with `r` used in the `MULSHIFT`, keeps the copy back from the clamp's
temporary the `OPAQUE(r)` kept: the minimum's arm redefines `r`, so the
copy `r = T` doesn't reach the later use for GCSE to propagate. It
matches, and chunk_10 no longer includes match.h. `if (r > x) r = x;`,
`m = x < r ? x : r`, `m = x; if (r < x) m = r;` and the minimum on a copy
(`s = r; m = s < x ? s : x;`, 4 aligned) were all short or off.
