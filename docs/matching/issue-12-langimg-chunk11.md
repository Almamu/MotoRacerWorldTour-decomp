# The game's chunk_11: the bike's frame flags, drag and drive (#12)

Six large methods of the bike (chunk_09): its per-frame state from the
motion's flags, its drag, the engine's force on the ground, and three
more. One file, `src/langimg/chunk_11.cpp`, 0x80027614-0x800297B4.

6 functions: 3 match, 2 are parked, 1 is still asm.

## The settings

As chunk_10: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks, no small globals (`langimg.chunk_11_*`).

## The functions

| Function | State | Notes |
|---|---|---|
| `CobjetMotoHumain::Gearbox` | matches | the automatic gearbox (wave 4) |
| `CobjetMotoHumain::SpeedTimers` | matched | the time to 100 km/h (60 mph) and over a distance, shown as text (wave 4, group 1b) |
| `CobjetMotoHumain::DriveStep` | parked | the bike's engine and drive for a frame: 27 off, 3 opcode runs (the kind-0 drag's motor fields loaded late, registers) |
| `CobjetMotoHumain::ControlsStep` | matches | the ground and clutch flags from the motion, and `m_2E4` raised and lowered (316 instructions) |
| `CobjetMotoHumain::SimpleDrive` | matched | the engine's force (group 1h) |
| `CobjetMotoHumain::AirDrag` | matches | the drag: the speed squared times the motor's drag (120 instructions) |

- **Read the divisor off the magic number.** `CobjetMotoHumain::ControlsStep` divides by
  0x334: `0x4FEC04FF` with a shift of 8 is `2^40 / 820`. 0x333, the value
  nearby, gave another multiplier.
- **A clamp through a local, stored once.** The last clamp of `m_2E4` is
  one store of `r` (`if (v < lo) r = lo; else if (v <= hi) r = v; else
  r = hi;`); clamping the field in place stored it twice.
- **The motion's flags.** `Motion::m_00` holds the motion's kind in its
  low two bits (`& 3`) and a flag in bit 7 of its first byte, read with
  `lbu` and `srl 7`: `m_bytes[0] >> 7`.

`include/langimg/bike.h` gained the fields these read; its generator now
sizes array fields properly (`u8 m_52C[4]` was one byte and moved
everything after it).

## Sixth pass

`CobjetMotoHumain::Gearbox`, the automatic gearbox, is written and parked 12 off: the
engine speed asked for (from chunk_14's `CobjetMotoHumain::ForwardSpeed`, declared here
with its motion argument) clamped to the top speed, the speed's fraction
for the kind 3 bikes, then gears changed against the motor's upshift points
(`CobjetMotoHumain::ShiftUp`, `CobjetMotoHumain::ShiftDown`) or by the motion's flags 0x10 and 0x20.
What made the difference:
- **The flags word read again.** The second flag test reads `b->m_5CC`
  again rather than the local the first one used (the permuter's find,
  76 off to 12): the original reloads the word for it.
- **One clamp written as a `?:`**, the other with the result set first
  (`r = q;`) and the negative case as the `else`, as the original lays
  them out.
- **An index computed as `gear + (shift - 1)`** in one test and as
  `gear + shift - 1` in the loop, as the original computes them.
Left: the top speed and the clamped speed, and the gear and the shift,
each in swapped registers.

## Near-misses pass

`CobjetMotoHumain::Gearbox` went from 12 to 10 off with the change-down index written
shift first (`b->m_shift + b->m_gear > 0 && sp <
upshift[(b->m_shift - 1) + b->m_gear]`). Left: the kind-3 branch's divisor
and clamped value in other temporaries, and the gear and shift loads in the
change-down test.

`CobjetMotoHumain::SpeedTimers`: the 10-byte texts copied with `memcpy` (the original's
`lw`/`lw`/`lh`, a struct copy gave `lwl`/`lwr`), the speed in km/h as one
division (`sp * 36 / 40960`) and the shown text `gTextWork` declared
small so its address is built at each use. Left: the original stores the
time to 0x5AC twice (the frame's time added, then the excess taken off),
where GCC drops the first, and takes the number buffer's address after
the text's copy (23 off).

## Wave 3, group 1: `CobjetMotoHumain::Gearbox`

From 10 to 2 off: in the kind-3 branch, the clamp's copy of the
quotient (`r = q`) set inside its `>= 0` side rather than before the
test, which gives the divisor and the clamped value the original's
registers. Left: the change-down test's gear and shift loaded into each
other's temporaries (every order of the sum and of the index tried).

## Wave 4, group 1: `CobjetMotoHumain::Gearbox`

From 2 off to matching: the change-down test written gear first in both
the sum and the index, `b->m_gear + b->m_shift > 0 && sp <
upshift[(b->m_gear - 1) + b->m_shift]`. The index has to be grouped as
`(gear - 1) + shift`; `gear + shift - 1` or `gear + (shift - 1)` change the
code, and the sum written shift first leaves one register swapped. Found
by a `tools/sweep.py edits` spec trying both sums against eight index
forms.

## Wave 4, group 1b: `CobjetMotoHumain::SpeedTimers` matches

Three things, from 23 off:
- The value stored to 0x5AC and 0x5A8 is a local `t`, passed on to
  `TimeToStr`: the original keeps it in `$a1` across the inlined
  `memcpy` where `b->m_5A8` read again was a load.
- The first store to 0x5AC (`b->m_5AC += b->m_298`) is dead and GCC's flow
  pass drops it; the original keeps it. The second store through a
  `volatile int *` keeps both (the first store volatile instead moves the
  whole function, 218 off).
- The number buffer is `signed char` (`lb`), read through `n`.

With those it was 20 off, all at the two `memcpy`s: the original loads the
text's address as `lui $v0, %hi` and `addiu $t5, $v0, %lo`, a split
address. chunk_11 is now built without `-mno-split-addresses`
(`langimg.chunk_11_CFLAGS :=`); its other functions are unchanged by it and
`CobjetMotoHumain::SpeedTimers` matches.

## Wave 7, group 1e: `CobjetMotoHumain::DriveStep` written (parked)

The bike's engine and drive for a frame (926 instructions, untouched
before; called from chunk_38 with the stick and an analog flag; kind 3
goes to `CobjetMotoHumain::SimpleDrive`). The timers stepped, the wheelie flag (0x2E2)
and its ramp (0x3F8, which scales how fast the throttle opens), the
throttle (0x428) towards its target (the stick's when analog), the engine
speed raised on the ground, the gearbox (`CobjetMotoHumain::EngineSpeedStep`); then, on the
ground or in a jump, the speed asked for (0xE4, clamped to the top speed)
and the engine's drag added to 0x308 by the motor's kind (kind 0 from the
speed, the jump's length and the slope across the bike), or, with the
throttle open, the drive force into 0x2F4 and a drag by the speed; last
0x28C eased towards the gearbox's ratio. Written from m2c, it came to 225
off and 24 runs at the right size, then:

- **The clamp of 0xE4 reads it back** after storing the speed (23 runs
  to 20).
- **`int kind = b->m_58`** (an `s8` local had GCC copy it, filling a delay
  slot the original fills with the next block's `lui`).
- **The kind-0 block's motor loads**: `lo` read first, the speed limit's
  test `<=` first (`r = 0` in the branch's delay slot).
- **One variable through the slope's factor** (`g = b->m_3AC >> 4; g =
  MULSHIFT(g, ...)`, the asm's output then copied into it as the
  original's) and the products split (`f = MULSHIFT(...); f += lo;`).
- **`g >= 0 ? g : -g`** for both absolute values: the original tests the
  call's result in `$v0` with the copy in the delay slot (size right, no
  runs out of place).
- **`VecSet(&z, 0, 0x1000, 0)`** for the up vector the flag 0x40F picks,
  copied with `VecCopyL` (the original reloads the first word only).
- **A `volatile int` for the frame's last 8 bytes** (0x80).
- **The drive's drag in its own variable** (`d`), not `f`: the original
  has it in `$a1`.

Left (27 off, 3 runs): in kind 0's branch the original loads both of the
motor's ends (0x154, 0x158) before the speed's test; read into two
locals, the structure matches (no runs) but every register from there to
the branch's end moves one along (103 off); with `lo` alone, 27 off.
Declaration orders didn't change that; the permuter found nothing in
2000 iterations.

### `CobjetMotoHumain::DriveStep` matches (group 1g)

Both of the motor's ends in locals (`int hi = mo->m_154; int lo =
mo->m_158;`) plus the speed's ratio in the function's `t` rather than the
block's `r`: `r` (9 references over 14 insns) came before `lo` in global
alloc and took `$a1`; `t`, used across the whole function, is a long,
low-priority value, so `lo` takes `$a1`, the ratio `$a0` and `hi` `$t0`,
and the registers that moved one along with the two locals come back.
With `r` kept, no declaration order helped (above); with `t`, every
position of `hi`'s declaration matches. Found by a sweep over which
existing variable holds the ratio and which holds `hi`
(docs/matching_techniques.md, "One variable doing two jobs is one long,
low-priority value").

## Group 1h: `CobjetMotoHumain::SimpleDrive` matches (202 of 227 off before)

- The first test inverted, with the m_18 test in the `then` arm
  (`if (!b->m_14A && b->m_149) { if (b->m_5CC->m_18) f = 1; } else f =
  1;`): the original lays the m_18 test out first, its `f = 1` jumping
  over the other one. Written that way GCC's jump pass turns the inner
  `if (x) f = 1;` (with `f` 0 from the start) into `f = (x != 0)`, an
  `sltu`; a then-arm of one constant store is what it looks for. `f++`,
  `f |= 1`, `f = 1; f = 1;`, `f++; f = 1;`, a `goto` or a `do { } while
  (0)` around it all still gave the `sltu`; `f--; f += 2;` (or `f += 2;
  f--;`) keeps the branch (202 to 139).
- `v = MULSHIFT(v - lo, k, 12); v += lo;` (the original copies the
  product before adding `lo`; 139 to 34), with the quotient `k` computed
  before `lo` is read (7 to matched), and the force's last product in a
  variable of its own (`g`) rather than back in `f`, which lives in a
  saved register (34 to 7).
