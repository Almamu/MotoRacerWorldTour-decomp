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
`func_80022FA4` matched with it as first written; copying the operands
into locals inside the macro made others worse. The macro is `volatile`
(found in chunk_09), and with that `func_8002309C` matches too.

## The functions

| Function | State | Notes |
|---|---|---|
| `func_80021154` | asm | the rider's animation (1216 instructions) |
| `func_80022454` | parked | the rider's pose from the input: 383 of 389 instructions, 40 opcode runs out of place |
| `func_80022A68` | matches | the pose held or blended (wave 4) |
| `func_80022BA8` | matches | the pose's reset |
| `func_80022CCC`, `func_80022CD4`, `func_80022D04` | match | empty; an `SVECTOR`'s values passed to a matrix function; a vector to an `SVECTOR` |
| `func_80022D20`, `func_80022D44`, `func_80022DE4` | match | a vector turned a quarter about y; turns about y and about the side |
| `func_80022FA4` | matches | the cross product's y |
| `func_80023004` | matches | a point's y on a plane through 0 (the normal passed by value) |
| `func_8002309C` | matches | as `func_80023004` with 26 bits (once `MULSHIFT` was volatile) |
| `func_80023140` | matches | a vector scaled to a length |
| `func_8002320C` | matches | the motor's derived constants (group 1) |
| `func_8002357C` | matches | a motor's curve: nested `MULSHIFT`s, and two `nop`s after the division (chunk_09) |
| `func_800235F8` | parked | a motor's curve: the original holds the shift in one register for three multiplies |

- **A sum into one variable.** `func_80023004` matched only with the sum
  built in the result: `y = a + MULSHIFT(...); y = -((y << 12) / n.vy);`.
  Two products in two locals, or one expression, put the results in
  other registers.
- **Field-by-field vector inlines.** `func_80022BA8` zeroes a local
  vector and copies it into the pose, twice; the original's stores (the
  first field off the struct's base, the others off a pointer to the
  vector) came from `VecZero` and `VecCopy` inlines that assign field by
  field. A chained `vx = vy = vz = 0` stores the last field first, and a
  struct copy loads all three fields.
- **A parameter kept as a copy.** `func_80022DE4` clamps its 5th argument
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
- **A conditional that GCC threads.** `func_80022A68` reads `m_0C` once,
  but its layout (the holding case first, the blend last) came from
  `if (p->m_0C || (...)) { if (!p->m_0C) ... }`, the second test
  removed by jump threading.

## Group 1: `func_8002320C`

Matches: the motor's derived constants from its definition (two
moments from the lengths at 0xF8 and 0xFC by the mass at 0x148, halves
and tenths of a few fields, the wheel's circumference from its radius
m_62 and the curve's two lines at 0x10 to 0x1C), then the gears
(`func_8002385C`). `Motor` has its words at 0x08, 0x0C, 0x2C to 0x44,
0x54 to 0x5C, 0x9C, 0xB0 and 0xF0 to 0xFC now. Two details made it:
the moments divide by 12 (`0x2AAAAAAB` and a shift of 1: not 6), and
`MULSHIFT` of a `short` field by itself needs `(int)` casts to load it
with `lh`. The second line's slope is stored twice, as the original
does: `m->m_1C = (m->m_38 - m->m_40) << 12; m->m_1C /= m->m_34 -
m->m_3C;`.

## Wave 4, group 1: `func_80022A68`

From 52 off to matching in three steps:
- **The frame's time read into a local** for the hold's end (`int now =
  D_800D60FC; p->m_14 = now + p->m_140;`): the original loads it before
  the hold time (52 to 25).
- **The lean's absolute value with `abs()`**, not the `IABS` macro: the
  builtin copies, then negates, as the original (25 to 3). The input's two
  absolute values compile the same either way.
- **The last store, `o->m_3C4 = &o->m_3A8;`, in a `do { } while (0)`**
  (`tools/sweep.py dowhile`): it then comes before the epilogue's loads and
  goes into the first branch's jump delay slot, as the original.

## Wave 5, group 1c: `func_80022454` written (parked)

The rider's pose from the input (never tried before): the lean and the
speed blend the channel at 0x68, the input's angles make a matrix that
turns m_18 and m_24, the steering (m_74) follows m_5C, which picks the
left or right animation for `func_800916B0`, the joint's 10-bit angles at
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
- The first `func_800997D0` adds the copy's translation (`m2.t`, 0x5C),
  the second the matrix's own (`m.t`, 0x3C).

Left: the original keeps `&m2`, `&b`, `&d`, `&e`, `&m` and the two
`Pose` vectors in saved registers but computes `&a` again at each of its
three calls (here `&a` gets one too), and the order of the steering's
`m_5C * 3 / 4 + st * 12 / 4`, its clamp and the angle stores.

## Wave 5, group 1c: `func_800235F8`, 48 to 45 off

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
