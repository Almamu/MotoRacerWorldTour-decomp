# The game's chunk_09: the motor's gearing, the bike (#10)

The motor's gearing (wheel speed from engine speed, per gear) and the
bike's object: its constructor and destructor, its frame helpers, its
heading. One file, `src/langimg/chunk_09.cpp`, 0x800236F0-0x80025614.

19 functions: 17 match, 2 are parked, none is still asm.
near-misses pass and the pass over the large functions). Two of chunk_08's
parked functions match now too (#9).

## The settings

As chunk_08: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks, no small globals (`langimg.chunk_09_*`).

## `MULSHIFT` is volatile

`Motor::SpeedToRpm` multiplies twice by 12-bit fractions, and the original
loads the shift, 12, into a register for each: GCC would keep one copy
of the constant for both. It loads it again only when the `asm` is
`volatile` (CSE forgets what it knew at a volatile `asm`). chunk_08's
functions match either way, and its `Vector3::PlaneY26` matched once the
macro was volatile.

## Two nops between a division and a multiply

`Motor::RpmToSpeed` divides and passes the quotient straight to `MULSHIFT`:
`mflo` then `mult`, with two `nop`s between them in the original (the
R3000 needs two instructions between a move from LO and the next
multiply or divide; ASPSX adds them). `--div-no-checks` in
`tools/maspsx_plus.py` gave its `mflo` one `nop`, as a load's delay; it
now gives two when the next instruction is a multiply or a divide. With
that, chunk_08's `Motor::WheelForce` matched as well, written as nested
`MULSHIFT`s.

## The bike

The bike (0x5D4 bytes) is a C++ object: its constructor calls a base
constructor (`MotoBase::MotoBase`), stores its vtable (`_vt.16CobjetMotoHumain`) at 0x50,
constructs five animation channels and two frames, and allocates three
`Motion`s with `new`; the destructor deletes them and passes its flags to
the base destructor (`MotoBase::~MotoBase`). As in chunk_03 these are plain
functions on a struct (`Bike`, `include` nothing yet), so no vtable is
emitted here. `Motor` moved to `include/langimg/motor.h`, shared with
chunk_08.

## Second pass

- `Motor::SimAccel`: chunk_09 built with `-fmove-all-movables` (/1000's multiplier hoisted into `$fp`), the outputs and the upshift points indexed (`out[i]`, `m->m_upshift[g]`, strength-reduced as the original's pointers), and the last gear's case first.

## Fourth pass

- `Motor::RunStats` (a run's measures: the times to two speeds, the time in a
  range of speeds, the times to two distances, the top speed), written from
  the asm: with the chunk's `-fmove-all-movables` its four divisors' magic
  numbers stay in `$t1`-`$t3` and `$fp` across the loop as the original's
  (the `$t` ones saved around the call). It matched with the four running
  values set to 0 in the original's order (the previous speed first) and
  the units flag `gSpeedUnits` read once per sample right after the call,
  into a local both conversions use.

## Fifth pass

- `CobjetMotoHumain::Reset` (the bike reset: about 150 fields cleared or set, its
  vectors zeroed, its four channels reset through `Ease::Reset`, its
  three motions through `CobjetMotoHumain::StateClear`) is written and parked, 18 off.
  Its fields are now named in `include/langimg/bike.h`. What's left is
  scheduling: the original stores the speed (50) and its fractions 0xCC
  and 0x199 (as chunk_15's `CobjetMotoHumain::SetFrameTime` computes them) after the
  vector at 0x3E8 is zeroed, in source order; GCC loads the constants
  earlier and interleaves the stores. The fractions written as the
  computation (or through an inline copy of `CobjetMotoHumain::SetFrameTime`) gave the
  same code.

## Inline-helpers pass

`CobjetMotoHumain::MatrixFromAngles` from 151 to 2 off:
- the matrix from the three angles as an inline function (`BikeMatrix09`),
  its matrices and angle vectors its locals, so their addresses are
  computed anew for each call; `m`'s translation, kept in `$s1` by the
  original, through an inline accessor (`MatTrans09`);
- the turns through inline helpers taking the angle as an `int` (the
  original's `lh`; written in place GCC used `lhu`);
- the heading's transform through an inline taking `&w`
  (`Transform09(&b->m_mat, &u, &w)`), which keeps `&w` in `$s2` from the
  first call as the original does, `u` set through an inline (`SetVec09`);
- the heading's three copies all loads first (`VecCopy`): the original
  reloads each copy's first word only;
- `VecCrossShiftCall` and `VecPerpY` called through `void` declarations of
  the same symbols (`__asm__("VecCrossShiftCall")`), as this caller saw them
  (the permuter found the first).

Left: 0x4000000 built in `$v0` where the original uses `$v1`. The
permuter can't parse the `__asm__` declarations, so it can't run on it.

## The functions

| Function | State | Notes |
|---|---|---|
| `Motor::SpeedToRpm`, `Motor::RpmToSpeed`, `Motor::GearTopSpeeds` | match | wheel speed in a gear; a gear's ratio; all six |
| `Motor::SetUpshifts` | matches | the upshift points: the gears' pointer set after the loop's first test (wave 3) |
| `Motor::RunStats` | matches | a run's measures |
| `Motor::SimAccel` | matches | the speed over time through the gears |
| `__16CobjetMotoHumain` | matches | the constructor; it matched once `Ease::Ease`, the animation channel's constructor, was declared to return its object (the permuter's finding) |
| `CobjetMotoHumain::SetMotor` | matches | the top engine speed and the gearing from the motor |
| `_._16CobjetMotoHumain` | matches | the destructor |
| `CobjetMotoHumain::MatrixFromAngles` | matches | the bike's matrix from its angles (wave 2: `VecRotate` returns its output) |
| `CobjetMotoHumain::Place` | matches | placing the bike: the matrix copy with a variable per word (wave 4) |
| `CobjetMotoHumain::Reset` | matches | the bike reset: two stores before the speed's (wave 4) |
| `CobjetMotoHumain::StateClear`, `CobjetMotoHumain::SaveWheelColl` | match | a motion cleared; the frames copied from their sources |
| `CobjetMotoHumain::UpdateAngles` | matches | the bike's angles and heading: inlines for the matrix columns and the angles (wave 8) |
| `CobjetMotoHumain::YawFromHeading` | matches | the heading: the wrap's limit in a local, the shift after the `MULSHIFT` its own statement (wave 4) |
| `CobjetMotoHumain::FrameStart` | matches | the frame's flags (lean, tricks), forces cleared, the frame's steps |
| `CobjetMotoHumain::FrameEnd` | matches | the frame's end: the motions rotated |
| `CobjetMotoHumain::Gravity` | matched | -196 in a local for the `mult`; the two state tests nested (group 1i) |

- **The motor read again.** `CobjetMotoHumain::SetMotor` matched once every use read
  `b->m_motor` again rather than a local: GCC keeps the reloads where the
  stores in between might alias.
- **A struct copy through an inline.** `CobjetMotoHumain::SaveWheelColl` copies two frames;
  written in place GCC reused the source pointer's register, and the
  original's registers came from a `FrameCopy` inline (the fields, then a
  vector read into locals).
- **`delete` on a POD.** `if (p) { delete p; p = 0; }` gives the
  original's single test and `__builtin_delete` call.

## Wave 2, group 2: `CobjetMotoHumain::MatrixFromAngles`

Matches, from 2 off: `VecRotate` (`MATRIX *` times a vector) returns
its output, as chunk_67 defines it, and declared so in `cobjet.h` the
constant `0x4000000` built before the call goes into `$v1` as the
original's. `cobjet.h` declares `VecRotateGte` returning its output too
(the same `addu $v0, $a1`); every matched function still matches.

## Wave 2, group 4: `Motor::SetUpshifts`

From 11 to 3 off, the permuter's find again: the found case's "the
previous speed, held under 0xFF0" wrapped in `do { } while (0)`, which
gives the top and the previous speed the original's saved registers
(docs/matching_techniques.md, "A `do { } while (0)` moves registers").
Left: the top is spilled to the stack before the loop's first test,
where the original spills it after.

## Wave 3, group 1: `Motor::SetUpshifts`

Matches. The last store was the spill of the gears' pointer (`p`, the
next upshift point to write, held at 0x10 on the stack): GCC stores a
spilled pseudo where it's set, so the original sets `p` after the
loop's first test (`x < top`, the `blez` before it). The loop written
`x = 0; if (x >= top) return; p = m->m_upshift; for (; x < top; ...)`
puts the store after the branch, as the original. See
docs/matching_techniques.md, "A spill's store shows where the variable
is set".

## Wave 4, group 1: `CobjetMotoHumain::Place`

From 26 off to matching with no change to the function: the `MatCopy`
inline, which reused three variables for the matrix's eight words, now has
one per word, as chunk_43's `MatCopy43`. With the reused ones GCC gave the
source and destination pointers and the words each other's registers.

## Wave 4, group 1: `CobjetMotoHumain::YawFromHeading`

From 47 off to matching:
- **The wrap's limit in a local, set just before the test** (`lim =
  0x3243; if (IABS(d) > lim)`): the original compares with the constant in
  a register (`li`, `slt`), which a literal never gives (47 to 20; set at
  the top, the `li` was scheduled early).
- **The shift after the `MULSHIFT` as its own statement** (`a =
  MULSHIFT(...); a <<= 4;`, the permuter's find, in its first minute):
  the registers of the vector copy and the multiply then come out as the
  original's.

## Wave 4, group 1: `CobjetMotoHumain::Reset`

From 18 off to matching with two `tools/sweep.py swap` steps: `b->m_250 = 0;`
and `b->m_24C = 0;` moved before `SetSpeed09(b, 50);`. With them after
it, GCC loads the speed's constants early and interleaves the stores.

## Group 1i: `CobjetMotoHumain::Gravity` matches

From 68 off: the -196 in a local of its block (`int k = -196; ... m_148 *
k / 10`), which makes the original's `li` and `mult` (as a literal GCC
multiplies with shifts and adds), and the two state tests nested (`if (st
!= 6) { if (st != 5) ...`), which keeps the original's two `beq`; with
`&&`, or `else if`s, GCC made one unsigned range test of them.

## Wave 8, group 1j: `CobjetMotoHumain::UpdateAngles` matches

From 146 off:
- **The matrix's z column through an inline** taking `Vector3 *` and
  `MATRIX *` and reading the three values into locals first
  (`MatColZ09`), for the heading and the local matrix's column: the
  original reads through a pointer to `b->m_mat` and stores the first
  field by its name. The angles through `SVecSet09(v, int, int, int)`
  (`lh`, not `lhu`). Together, the bike in `$s2`: 146 to 66 by an aligned
  count.
- **`abs()` for the first absolute value too**: the difference in `$t0`
  and its absolute value copied to `$s3`, as the original.
- **The turn's subtraction through a local** (`int k = 0x6487E; d -= k;`):
  `subu` with the constant in a register; the literal became `addu` of
  `-0x6487E`. 8 off.
- **`-b->m_39C + b->m_3A0`** for the argument, loading `m_39C` first.
- **`VecCrossShiftCall` called through its `void` alias**, as
  `CobjetMotoHumain::MatrixFromAngles` above does (a `tools/sweep.py ret` find): 0.
