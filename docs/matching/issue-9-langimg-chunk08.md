# The game's chunk_08: rider poses, fixed-point vectors (#9)

A rider's pose (reset, held while the input stays small, blended towards
the side it leans to) and vector helpers in fixed point with a variable
number of fraction bits: plane solves, a cross product, scaling to a
length, clamped turns. One file, `src/langimg/chunk_08.cpp`,
0x80021154-0x800236F0.

17 functions: 14 match, 1 is parked, 2 are still asm (two more matched
during chunk_09, #10, one in group 1).

## The settings

As chunk_07: GCC 2.91.66, `-G8`, unsplit addresses, divisions without
checks, and no small globals (`langimg.chunk_08_*`).

## The fixed-point multiply

splat marks six of these functions "handwritten": they hold a sequence
GCC doesn't emit, `(a * b) >> s` on the 64-bit product:

```
mult  a, b
ori   t, $0, 32
sub   t, t, s       # sub, not subu
mfhi  r
sllv  r, r, t
mflo  t
srlv  t, t, s
or    r, r, t
```

It's the game's own `asm` macro, `MULSHIFT(a, b, s)` in
`include/mulshift.h`: an `asm` with the result and the temporary as
early-clobber outputs and the three operands as plain `"r"` inputs. The
`nop` before each `mult` (a load's delay) comes from the assembler.
`Vector3::CrossYShift` matched with it as first written; copying the operands
into locals inside the macro made others worse. The macro is `volatile`
(found in chunk_09), and with that `Vector3::PlaneY26` matches too.

## The functions

| Function | State | Notes |
|---|---|---|
| `RiderState::AnimRide` | matched | the rider's animation: 1216 instructions (groups 1f to 1h) |
| `RiderState::AnimFromInput` | matches | the rider's pose from the input: the angles' z in `zz`, reused later (group 1l) |
| `RiderState::AnimHold` | matches | the pose held or blended (wave 4) |
| `RiderState::Reset` | matches | the pose's reset |
| `RiderState::SetNeighbourTurn`, `MatRotationSV_08`, `PosFromVec_08` | match | empty; an `SVECTOR`'s values passed to a matrix function; a vector to an `SVECTOR` |
| `VecPerpY`, `Vector3::TurnSide`, `Vector3::TurnLimited` | match | a vector turned a quarter about y; turns about y and about the side |
| `Vector3::CrossYShift` | matches | the cross product's y |
| `Vector3::PlaneY` | matches | a point's y on a plane through 0 (the normal passed by value) |
| `Vector3::PlaneY26` | matches | as `Vector3::PlaneY` with 26 bits (once `MULSHIFT` was volatile) |
| `Vector3::ScaleToLength` | matches | a vector scaled to a length |
| `Motor::Init` | matches | the motor's derived constants (group 1) |
| `Motor::WheelForce` | matches | a motor's curve: nested `MULSHIFT`s, and two `nop`s after the division (chunk_09) |
| `Motor::Torque` | matches (group D29) | a motor's curve: four `MULSHIFT`s, four register pins |

- **A sum into one variable.** `Vector3::PlaneY` matched only with the sum
  built in the result: `y = a + MULSHIFT(...); y = -((y << 12) / n.vy);`.
  Two products in two locals, or one expression, put the results in
  other registers.
- **Field-by-field vector inlines.** `RiderState::Reset` zeroes a local
  vector and copies it into the pose, twice; the original's stores (the
  first field off the struct's base, the others off a pointer to the
  vector) came from `VecZero` and `VecCopy` inlines that assign field by
  field. A chained `vx = vy = vz = 0` stores the last field first, and a
  struct copy loads all three fields.
- **A parameter kept as a copy.** `Vector3::TurnLimited` clamps its 5th argument
  into a local and then tests a copy of it in the argument's own register
  (`addu $t1, $s1` in a delay slot): `b = cb; if (b)`, with `cb` used in
  the shift.
- **Which way the clamp's branches go.** `if (x < lo) r = lo; else if (x
  <= hi) r = x; else r = hi;` branches on `hi < x` to the last case, as
  the original does; `else if (hi < x) r = hi; else r = x;` branches the
  other way.
- **A flag's sense.** The turn's flag starts at 1 and is cleared by each
  turn; the original renormalizes when it's 0 (`bnez` past the call). The
  first draft had the sense backwards, which only the last branch showed.
- **A conditional that GCC threads.** `RiderState::AnimHold` reads `m_0C` once,
  but its layout (the holding case first, the blend last) came from
  `if (p->m_0C || (...)) { if (!p->m_0C) ... }`, the second test
  removed by jump threading.

## Group 1: `Motor::Init`

Matches: the motor's derived constants from its definition (two
moments from the lengths at 0xF8 and 0xFC by the mass at 0x148, halves
and tenths of a few fields, the wheel's circumference from its radius
m_62 and the curve's two lines at 0x10 to 0x1C), then the gears
(`Motor::SetUpshifts`). `Motor` has its words at 0x08, 0x0C, 0x2C to 0x44,
0x54 to 0x5C, 0x9C, 0xB0 and 0xF0 to 0xFC now. Two details made it:
the moments divide by 12 (`0x2AAAAAAB` and a shift of 1: not 6), and
`MULSHIFT` of a `short` field by itself needs `(int)` casts to load it
with `lh`. The second line's slope is stored twice, as the original
does: `m->m_1C = (m->m_38 - m->m_40) << 12; m->m_1C /= m->m_34 -
m->m_3C;`.

## Wave 4, group 1: `RiderState::AnimHold`

From 52 off to matching in three steps:
- **The frame's time read into a local** for the hold's end (`int now =
  gTimerGameTime; p->m_14 = now + p->m_140;`): the original loads it before
  the hold time (52 to 25).
- **The lean's absolute value with `abs()`**, not the `IABS` macro: the
  builtin copies, then negates, as the original (25 to 3). The input's two
  absolute values compile the same either way.
- **The last store, `o->m_3C4 = &o->m_3A8;`, in a `do { } while (0)`**
  (`tools/sweep.py dowhile`): it then comes before the epilogue's loads and
  goes into the first branch's jump delay slot, as the original.

## Wave 5, group 1c: `RiderState::AnimFromInput` written (parked)

The rider's pose from the input (never tried before): the lean and the
speed blend the channel at 0x68, the input's angles make a matrix that
turns m_18 and m_24, the steering (m_74) follows m_5C, which picks the
left or right animation for `Pose::Blend4`, the joint's 10-bit angles at
m_3A8 are set (bitfields: the `sll 22; sra 22` read and the masked stores
are a signed bitfield's), its position moved and clamped to
m_126..m_130, and the channel at 0xD8 blends m_134 in. `Pose`,
`PoseInput`, `PoseAnims` and `AnimChan` have the fields it reads now.
383 of 389 instructions, 40 opcode runs out of place. What helped:

- The speed's absolute value computed in a temporary and copied
  (`k = in->m_110; if (k < 0) k = -k; speed = k; k /= 24;`): the original
  spills `speed` once, after the negation.
- The spilled locals declared in the order of their slots (0xC8 the
  lean, 0xCC the speed, 0xD0 the blend).
- The angles set through an inline function's pointer and arguments
  (`SVecSet08(&ang, x, y, z)`): the original copies the third into `$a3`
  and stores through `$v0 = &ang`.
- The first `VecAdd` adds the copy's translation (`m2.t`, 0x5C),
  the second the matrix's own (`m.t`, 0x3C).

Left: the original keeps `&m2`, `&b`, `&d`, `&e`, `&m` and the two
`Pose` vectors in saved registers but computes `&a` again at each of its
three calls (here `&a` gets one too), and the order of the steering's
`m_5C * 3 / 4 + st * 12 / 4`, its clamp and the angle stores.

## Wave 5, group 1c: `Motor::Torque`, 48 to 45 off

The original loads the shift 12 into `$t0` once, in the delay slot of the
branch on `b < m->m_3C`, for the last three `MULSHIFT`s; the first has its
own (`$t1`). A local `s = 12` set after `b = a` and passed to the last
three gives that load (`$t0`, in the slot) but adds copies of the results
(65 instructions for 62). With all four through `s`, 45 off (63 built),
which is the parked C now.
Splitting the outer product's divisor into a local (`d = 0x80000000u /
MULSHIFT(a << 12, 0x1AC, s)`) puts `y << 12` after it, as the original
has it, but doesn't remove the copies. Declaration orders and `b = a =
...` changed nothing.

## Wave 4, group 1f: `RiderState::AnimRide` written (parked)

The last asm function of the chunk: the rider's animation while riding
(the lean's channel at 0xA0 from the steering, the turning blend, the
jump states in m_64/m_50 or the bumps in m_38/m_44, the joint's angles and
position, the look back in m_10E/m_142). `PoseInput` (the bike) has its
fields to 0x554 now, `PoseObj` m_01 and m_44, and `Joint08` the 10-bit
field at bits 20 to 29 of 0xC. 1209 of 1216 instructions, about 47 out of
place (first draft: 1164 differing, 102 runs). What it took:

- **Split addresses for the chunk.** The sine table's address comes as
  `lui %hi` and `addiu %lo` apart, so chunk_08 is built without
  `-mno-split-addresses`, as chunk_11. Every matched function of the chunk
  still matches (209 to 133 in the op-level count).
- **Two inline helpers taking the caller's locals by address.** The
  matrices' code (`Place08`, `Look08`) recomputes every local's address
  (`addiu $a0, $sp, 0x80`) but keeps `&in->m_64` and `&m2` in saved
  registers: the locals are declared in the caller's blocks (so the two
  blocks share the frame from 0x40, as the original's) and passed in;
  the two kept pointers are the inline's own locals. Copies that load all
  three fields before storing (`VecLoad08`) and zeroing field by field in
  `Look08` (the chained `vx = vy = vz = 0` stores the other way).
- **One call per branch** for the closing `Pose::Blend`: the original
  sets `$a0` in each arm (cross-jumped calls).
- **A fresh variable for each clamp and temporary.** One `x` reused through
  the function was one long-lived pseudo in `$t0`; ten separate ones took
  the original's `$a0`/`$v1` (1021 to 853 differing).
- **`x = 0x800; x -= c ? a : b;`**: `0x800 - (c ? a : b)` is folded into
  both arms, and a ternary in its own statement merges the two identical
  arms (the original keeps both `sll`s).
- Smaller: the m_50 sum in one variable before the branch (`x = p->m_50 +
  0x1000; if (...) p->m_50 = x - in->m_534; else ...`), `o->m_30` in a
  block pointer before the m_58 test, `abs(speed)` once, the jump state's
  copy kept (`st0 = st`), the RotY's zeros before its sine and cosines.

Left: the original spills the steering (0xDC) and keeps `&an[2]` in `$fp`;
here it is the other way, which costs the reloads around the steering's
tests. `in` and `lim` are in `$s3`/`$s4` swapped. Declaration order
doesn't change either (a sweep moving each declaration). The m_5C clamp
puts its `-0x555` in a delay slot (ternaries, if chains and inline clamps
all the same).

### `RiderState::AnimRide` again: the anims' pointer in `$fp`

The original keeps `&an[2]` in `$fp` and spills the steering; the draft
had it the other way round. Each branch of the lean's side setting all
three of its pointers (`a0 = &an[5]; an2 = &an[2]; a2 = an2; a1 = an2;`,
the same in the other branch, rather than `a2`/`a1` once after the `if`)
gives `an2` the uses that win it `$fp`: the function comes to 1216
instructions, 11 out of place and 399 differing (853 before). The idea came
from the permuter (the two copies under a dummy `if`). Left: `in` and `lim`
in `$s3`/`$s4` swapped, the copy of the m_60 sum, the m_5C clamp.

### `RiderState::AnimRide`: the saved registers

- **The `m_F4` clamp as an `if` chain on `lim`** (`if (x < -lim) y =
  -lim; else if (x <= lim) y = x; else y = lim;`): `lim` used in both
  tests (not through the result variable) gets `$s3` and `in` `$s4`, as
  the original; every saved register now matches (11 runs to 7).
- **A result variable apart from its input** for the m_104 clamp (`y7 =
  x7 < 0 ? ...`), and the m_50 quarter step through a variable (`x2 =
  p->m_50; if (x2) p->m_50 = x2 + -x2 / 4;`), which shares `x2` with the
  m_60 sum and gives that sum the original's copy (`addu $a0, $v0`).
  5 runs out of place, 483 instructions differing, all temporaries.

### `RiderState::AnimRide`: 483 to 34 off

- **One variable for `m_50`'s reads in the jump states.** The original
  reads `p->m_50` into `$a0` everywhere in the jump's states; `x2 =
  p->m_50;` before each test (the m_64 == 1 limit, the m_64 == 2 clamp,
  the landing's quarter steps, with `p->m_50 = x2 + -x2 / 4; x2 =
  p->m_50;` reading it back) gives `$a0` throughout. The m_84 setup's
  0x555 through `x2` as well (`x2 = 0x555; p->m_84.m_0C = x2;`) puts it
  in `$a0` and 0x5C2 in `$v0`, as the original.
- **The m_50 sum: `x2 = p->m_50; if (in->m_59) p->m_50 = x2 + (0x1000 -
  in->m_534); else ...`** (docs/matching_techniques.md, "A sum in both
  arms, its load hoisted"): the `lb` of m_59 first, the load hoisted into
  `$a0` and the sum in the branch's delay slot.
- **The m_5C clamp: `if (x10 < -0x555) y10 = -0x555; else { y10 = x10; if
  (x10 > 0x555) y10 = 0x555; }`**, the lower bound's block of its own
  (techniques, "A clamp's copy in the middle arm"). 1216 instructions now,
  as the original.
- The steering's difference in `x10` (the clamp's variable) rather than
  `d`: `$v1` as the original. That changes the m_5C clamp's layout back;
  no form of the clamp found brings it back with
  `x10` there, so this version keeps the registers (34 off) over the
  clamp's layout (41 off with `d`).
- Left: the m_50 clamp's two values one register up, `dy`'s sum (the
  original adds into `$t1` from `$a2`: a second variable, but `k`, `y3`
  or a fresh one each move something else), the joint's x/y clamps'
  `$a1`/`$a2` swapped, and two loads near the end swapped.

### `RiderState::AnimRide`: 34 to 22 off (group 1g, again)

The permuter (8000 iterations from the 34-off version) found a `do { }
while (0)` around the joint's x limit (`if (px < p->m_12C) do { px =
p->m_12C; } while (0);`): the joint's x and y clamps take the original's
`$a1`/`$a2`. `p->m_30 += gTimerFrameMs` or `p->m_110 + gTimerFrameMs` (for the
two loads swapped near the end) were worse.

### `RiderState::AnimRide`: 22 off to matching (group 1h)

Four changes, each tried against the 22-off version in a scratch copy:

- The two frame-time loads near the end: the original loads
  `gTimerFrameMs` first and adds it to the field (`addu $v0, $v0, $v1`,
  field + time). `p->m_30 += gTimerFrameMs` loads the field first; the
  time read into a local first (`int t = gTimerFrameMs; p->m_30 += t;`)
  loads it as the original. The same for `p->m_110` (22 to 18).
- The m_50 clamp as one `?:` chain (`y3 = x3b < -0x1000 ? -0x1000 :
  x3b > 0 ? 0 : x3b;`): the two values one register down, as the
  original (18 to 11). `y3 = -0x1000` before the test kept `y3` live
  across the compare, so it couldn't share `$v0` with the `slti`.
- The m_5C clamp the same way (`x10 < -0x555 ? -0x555 : x10 > 0x555 ?
  0x555 : x10`): the -0x555 in a block of its own, as the original
  (11 to 4). Both if/else chains with the same order were 459 off (a
  different layout).
- `dy`'s sum into a second variable (`dy2 = dy + (x9 >> 4)`, used in the
  joint's y): `$t1` from `$a2` (4 to 3). The `st5 = 0` after it was then
  scheduled one slot early; `do { st5 = 0; } while (0)` keeps it in the
  branch's delay slot as the original (matched). `st5 = flag ? 0 : ...`
  and the if/else forms changed the layout.

## Wave 8, group 1j: `Motor::Torque` (still 45 off)

The original's shape, read off its delay slots: the first multiply's 12
loaded before the clamp's join (its own literal), the other three's
after `b = a` (a local set before the second test: `s = 12;`), and the
last multiply's left operand (`y << 12`) shifted after the division. A
literal 12 first and `s = 12` after `b = a` is 56; the division into a
local first (`k = 0x80000000u / MULSHIFT(...)`) moves `y << 12` after
it but adds copies of the products (aligned, 31 instructions differ
against 39 now). The permuter's best reuses `b` for the shift inside the
macro's operands (`MULSHIFT(b, k, b = s)`), which isn't kept.

## Group 1l: `RiderState::AnimFromInput`, 351 off (189 aligned) to 12 (11 aligned)

Each step below, measured on its own against the others kept:

- **`abs()` for the speed** (`k = abs(in->m_110);`), and `v = abs(v)`
  for the steering. MIPS has an `abssi2` pattern: one insn whose
  template holds the `bgez`/`negu`, so it isn't a basic-block boundary
  and the scheduler moves the `/ 24`'s constant (`lui`/`ori` 0x2AAAAAAB)
  above it, as the original. `if (k < 0) k = -k;` is a real branch
  (17 aligned without it, 11 with).
- **The translation read whole before it's stored** (`VecCopy08`: the
  three loads into locals, then the three stores): the original's
  `lw`, `lw`, `lw`, `sw`, `sw`, `sw` (VecCopy interleaves them).
  `*(Vector3 *)m.t = in->m_64` is a block move and much worse.
- **The animations' two addresses taken before the steering's test**
  (`r1 = an->m_1C; r2 = an->m_1C + 0x1C;` right after `dt =
  gTimerFrameMs`): the original computes `an + 0x1C` and `an + 0x38` there,
  in `$t0`/`$t1`, before the branch (117 to 58 aligned).
- **`st * 12` in a local first** (`{ int u = st * 12; p->m_5C =
  p->m_5C * 3 / 4 + u / 4; }`): the original computes `st * 12` before
  the `m_5C * 3 / 4`'s rounding branch. The permuter found the same.
- **The steering's clamp on a copy** (`int u = p->m_5C; int t = u; v =
  u < -0x1000 ? -0x1000 : t <= 0x1000 ? u : 0x1000;`), with `p->m_58 =
  st` before the load: the arms write `$a1` and the tests read `$v1`, as
  the original; the same variable in the test and the kept arm takes
  GCC's "A op B ? A : C" shortcut (the kept value stored before the
  test), which the original doesn't have (chunk_10's `CobjetMotoHumain::EngineTorque`
  has the same clamp).
- **The joint's position read before the offsets are added** (`x =
  q->m_18; y = q->m_1A; zz = q->m_1C;` then the three `+=`): the
  original's three `lh` first.
- **`&d` through a pointer declared at a block's top** (`Vector3 *pd =
  &d;` with the block starting at the second `VecNegTo`): 189 to
  117 aligned with the above, by the technique from chunk_13.
- **`pa = &a.vx;` before `m2 = m`**, passed to the first
  `VecRotate` (the permuter's): 39 to 12.
- `p->m_30 += gTimerFrameMs` with the time in a local (`int t`): loaded
  first, as the original (10 to 9 aligned before `pa`).

Left (12 off): the original passes `&m` to `MatRotationSV_08` with no
register (`addiu $a0, $sp, 0x28`) and has `&m` in `$s5` only from
`MatInvert`'s delay slot on (for the second `VecRotate`), and
computes `&a` again for each of its three calls; here CSE makes the
first `&m` the pseudo the later call uses, and `pa` keeps `&a` in
`$s0`. A pointer for `&m` set at the same place (`pm = &m`) is merged
with the first `&m` by CSE (39). The original also copies `st` into
`$a3` for the angles' z (`SVecSet08`), here stored from `$s7`.

## Group 1l, second pass: `RiderState::AnimFromInput`, 12 to 8 off

- **The calls through inlines.** `MatRotationSV_08(&m, &ang)` through a
  one-call inline (`Mat08`) passes `&m` straight (`addiu $a0, $sp,
  0x28`), and the later `&m` gets a pseudo of its own (`$s5`, set in
  `MatInvert`'s delay slot), as the original; the first
  `VecRotate`/`VecAdd` pair through `Xform08(MATRIX *, Vector3
  *, Vector3 *)` (the shape of `Look08`'s) loads `&a` into the argument
  registers at each call instead of keeping it in `$s0`, and `&m2` gets
  `$s0`. `pa` is no longer needed. The second pair goes through
  `Xform08` too (no change). 11 to 3 aligned, one instruction short (the
  angles' z copy).
- **The angles' z as a `short`** (`SVecSet08(&ang, in->m_70, in->m_72,
  (short)st)`): the copy of `st` the original stores (`addu $a3, $s7`);
  the inline's parameters as `short` do the same. Right length, 8 off.
- `VecCopy08` dropped for the file's `VecLoad08` (the same inline).

Left: the angles' four registers. Local alloc takes z's copy first (2
references over 2 insns, sched1 having moved the copy next to its
store), so it gets `$v0`, the angles' pointer `$v1` and x and y `$a2`
and `$a3`; the original has the pointer in `$v0`, x, y and z in `$v1`,
`$a2`, `$a3`, which wants the copy's life longer than x's and y's.
Tried: the parameters in every order and of every type (`int`, `short`,
`u16`, `u32`), the stores in other orders, `st` loaded after the call
(the registers right, but `st` loaded again after the stores), `st` as
a `short`, the copy in a block's local, and a five-parameter inline that
sets the angles and makes the matrix.

**It matches** with the angles' z in a variable the function uses again
later: `zz = (short)st; SVecSet08(&ang, in->m_70, in->m_72, zz);`, `zz`
being the joint's z further down. `zz` is then live in more than one
block, so it isn't one of the block's locals: local alloc gives the
pointer, x and y `$v0`, `$v1` and `$a2` by their priorities, and global
alloc puts `zz` in `$a3` after them. `k`, `v` and `x` reused the same
way were 5, 6 and 2 off; `zz = st` without the `short` is 101 off.

## Group 1r: `Motor::Torque` (still 45 off, 37 aligned)

Two locals for the shift, one for the first `MULSHIFT` and one set after
`b = a` for the other three (the volatile asm keeps CSE from merging
them): the original's two loads of 12 come out (`$t1` in the clamp's
delay slot, `$t0` in the second test's), but each `MULSHIFT`'s result is
then copied into its variable (`addu $a2, $t1` for `a`, and for the
second product), 65 instructions for 62 (39 aligned). One local set twice
is the parked 45.

## Group 1u: `Motor::Torque` (still 45 off, 37 aligned)

Why the two-local form (`t = 12;` after `b = a`, used by the last three
`MULSHIFT`s) has a copy more (`tools/regprio.py`): global alloc gives the
first `MULSHIFT`'s result (`a`, tied to the macro's `r_`) and the first
shift `s` the same register (`$a2`), since `s` dies at the `asm`; but
`r_` is an early-clobber output, so reload moves it to `$t1` and copies
it into `a`. In the original `s` is `$t1` and `a` `$a3`: `s` ranks below
`a`, `b` and `t` there (here `s` 3000 is above `b` 2727). `t` set before
or after `b = a`, `b = MULSHIFT(...); a = b;`, `a = b = ...`, a literal
12 for the first, and every choice of `a`/`b` in the test, the second
product and the divisor's `a << 12` (CSE merges them): 64 or 65 built,
38 to 40 aligned.

Group 1v: the first shift as a block-local (`{ int s = 12; a =
MULSHIFT(x, m->m_34, s); }`) and `t = 12;` after `b = a;` give the
original's two constants (`$t1` for the first multiply, `$t0` set in the
branch's delay slot), but 64 built and 38 aligned: `a` (the first
product, 4 references over 15 insns, 5333) now ranks above `b` (2727)
and takes `$a2`, the original's `b` register, and the second product is
moved into `$v1` by reload (its early-clobber output). The two branches
each computing `y` (to have cross-jumping share the product) aren't
merged: 74 built.

## Group 1ae: `Motor::Torque` (still 45 off, 37 aligned)

The last line in #722's forms, the reciprocal's operand one variable set
again (`a = MULSHIFT(a << 12, 0x1AC, s); a = 0x80000000u / a; y <<= 12;`)
36 aligned but 57 off; `int h = a << 12; h = MULSHIFT(h, ...); h =
0x80000000u / h;` or the quotient in a block local before `y <<= 12` 37
(47 off); with group 1v's block-local first shift and `t = 12`, 37 to 45.
The original's quotient is in its dividend's register, so the #722 tie
isn't what's missing; the registers of `a` and `b` are.

## Group 1aj: the chunk's flags again (unchanged)

The chunk builds with split addresses (its `_CFLAGS` empty, against
langimg's `-mno-split-addresses`). `Motor::Torque` with
`-mno-split-addresses`, `-fmove-all-movables`, `-fno-gcse` and the other
flags tried for chunk_05 and chunk_07: 37 aligned in each, as now
(`RiderState::AnimRide`, matched, needs the split).

## Group 1am: `Motor::Torque` (37 to 34 aligned)

75 minutes at `-j4`, 92k iterations (base 950). The finds under 600 all
change what the code computes (`b` set to the shift, the 0x1AC in `b`
before `b` is read); the second gave the idea kept: the 0x1AC in a local
set right before y's multiply (`c = 0x1AC; y += MULSHIFT(b, k, s);` and
`MULSHIFT(a << 12, c, s)`), 43 off and 34 aligned (from 45 and 37). The
same local set at its declaration 38, after y's multiply 37, in a block
of its own 37. A second shift local for the last three multiplies (set
before or after `b = a`, or after the first multiply) 39-40; the first
multiply's 12 a constant 38-39.

60 minutes more at `-j4` from the kept form (81k iterations; base 2485,
the permuter's score is worse for it although try_func's counts are
better). Below 500 only invalid finds (`b = a` dropped, `b` overwritten
before y's multiply) and one valid: the reciprocal's operand put in `b`
(`b = MULSHIFT(a << 12, c, s); ... 0x80000000u / b`), 43 off and 61
built but 37 aligned.

## Group D2 (tries, nothing kept)

- `Motor::Torque` (34 aligned). The second shift's 12 is loaded in the
  delay slot of the `peakRpm` branch, so it is a second variable set
  before that `if` (`t = 12;` after `b = a;`): that gives the original's
  `$t0` load in the slot, but 38 aligned overall. Spec sweeps over the
  result's variable, the 0x1AC's place and the tail's split (456
  variants): 28 aligned, more off by position. A 40-minute `-j4` permuter
  run (stopped for the machine's load) suggested the second product into
  the shift's variable (`s = MULSHIFT(b, k, t); y += s;`), not better by
  `try_func`. Nothing kept.

## Group D2b (tries, nothing kept)

- `Motor::Torque` (34 aligned): the second shift `t = 12` after `b = a`
  (the original's delay-slot load), the declarations in three orders, the
  product into `b` or `a` first (`b = MULSHIFT(...); a = b;`, `a = b =`,
  ...), and the 0x1AC before or after `y`'s product (36 variants), plus 72
  variants of the tail's form: 38 at best. With `t`, `s` moves from `$t1`
  to `$a2` and the asm's result goes through two copies.

## Group D9

`Motor::Torque` (34 aligned, unchanged). #920's lead, `b` as a `u16`
(30), isn't the original's type: the original copies `a` to `b` with a
plain `addu` and compares it with `slt` against the int at 0x3C, with no
mask. The shift's registers: the first `MULSHIFT` with a literal 12 or
its own local and the other three through `s` set before, after or
around `b = a`, with or without `c` as an initialised local: 34 to 39,
none better.

## Group D16 (tries, nothing kept)

`Motor::Torque` (34 aligned). The second shift as its own variable (`t =
12`) before the first multiply, between it and `b = a`, after `b = a`
(the original's delay-slot load) or at the top, each with the 0x1AC as a
literal, as `c` where it is now, after `y`'s product, or put in `s`
(the first shift's variable, whose `$t1` the original reuses for it):
34 to 40, never better. After `b = a` the first product is copied twice
(`addu $a2, $t1; addu $v1, $a2`) where the original's goes straight into
`a`. The multiplies through an inline (`Ms08(a, b, s)`) compile the same.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `Motor::Torque`: four `sub`s, all `MULSHIFT`'s (0x80023620, 0x8002366C,
  0x80023698, 0x800236D0); a leaf without a frame.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D25b: `Motor::Torque` (still 34 aligned)

The original holds its first shift's 12 in `$t1` and sets a second 12 in
`$t0`, in the delay slot of the arms' test, for the last three
multiplies. The function is one instruction longer than the original's
and has 6 runs out of place, so it isn't a case for pins. Tried:
- a second shift local set before the test (`t = 12`, or `t = s`, or
  behind `OPAQUE`): 35-38. The two constants come out in separate
  registers, but the build gets one more instruction;
- that local with the 0x1AC set after `y`'s sum or used directly, and
  the quotient or `a << 12` in a local of its own: 39-43;
- `*const` on `m`: no change.

## Group D29: `Motor::Torque` matches (34 aligned before)

Each step measured with `tools/try_func.py --aligned`:

- **The sum in a variable of its own.** `z = y + MULSHIFT(b, k, s);` for
  `y += ...`: the original's sum is in the second product's register
  (`addu $a0, $a1, $a0`), and with `y` one variable the product went
  through a copy. With the first multiply's 12 a literal and `s = 12`
  set after it, 62 instructions built for the first time (33 aligned).
- **The divisor before the last multiply.** `u32 d = 0x80000000u /
  MULSHIFT(a << 12, 0x1AC, s);` in a block, then `MULSHIFT(z << 12, d,
  s)`: `z << 12` then comes after the `lui`, as the original's. With `b`
  pinned to `$a2` (below), 0 runs out of place (25 aligned).
- **`b` pinned to `$a2`** (`register int b asm("$6")`). Without it `b`
  takes `$v1` and `a` `$a2`, and the copy is scheduled above the
  `peakRpm` load, which then needs a `nop` (35 aligned, 63 built).
- **The redline in a pinned local** (`register int rl asm("$8") =
  m->m_redline;`): combine folds the load into the asm as a `(mem)`
  operand, and reload loads it into `$t1` and the 12 into `$t2` (the
  original: `$t0` and `$t1`). 22 aligned.
- **The third product pinned to `$a2`** (`register u32 q asm("$6") =
  MULSHIFT(a << 12, 0x1AC, s);`): its result and scratch were swapped
  (9 aligned, but the copy of `a` back above the load: 63 built).
- **`s = 12;` in both arms of the segment's test, `peakRpm` pinned to
  `$v0`.** With `s = 12` before the test, sched2 (backwards) takes it
  first among the insns ready after the `slt`, as the independent one,
  and the copy then lands above the load; reorg moves the 12 into the
  branch's delay slot and leaves the load next to the `slt`. Set in both
  arms, the 12 isn't in that block: reorg fills the slot from the
  fall-through arm (the other arm's copy makes it safe), the load and the
  copy are scheduled as the original's. With the pin on the load, a
  match.

All four pins are needed: without `rl` 5 aligned, without `q` 14,
without `b` 15, without `pk` 21.
