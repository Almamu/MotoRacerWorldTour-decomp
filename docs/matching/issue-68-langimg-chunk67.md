# The game's chunk_67: matrices and vectors (#68)

The game's maths library.
- **Matrices:** transposed; inverted; built from a direction, from two
  points (look-at) and from a quaternion; turned into angles two ways.
- **Vectors:** normalised to 4096 or to `1 << s`; per-component minima
  and maxima; scaled by a sine from the 4096-entry table.
- **Numbers:** a fixed-point division through a 64-bit long division; a
  square root through the GTE's leading-zero count; a seeded random
  number generator (Park and Miller's minimal standard, ×16807, by
  Schrage's method, per slot).
- **GTE functions:** matrix products, a vector through a matrix, a
  rotation from three angles.

One file, `src/langimg/chunk_67.cpp`, 0x80097128-0x800990E8.

30 functions: 29 match, 1 is parked, none is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **Vectors read whole before they're written.** `MatLookAt` and
  `MatLookAlong` copy vectors between locals with all three loads first;
  struct assignment gave a block move. The `VecCopyL67` inline (chunk_47's
  `VecCopyL`) matched. `MatLookAlong` also keeps a vector's address in a
  pointer variable set before the call that fills it (`pu = &u;`), as
  the original keeps it in `$s0`.
- **A callee returns its output.** `VecRotate` (a vector through a
  matrix) ends with `addu $v0, $a2`, so it returns its output vector.
  Declared that way, `MatInverse` (an inverse) matched; the permuter
  found it.
- **A table indexed twice.** `QuatFromAxis` reads the sine and cosine
  pair with the index expression written out twice. A local index, or a
  pointer to the entry, put the table's address in another register (the
  permuter).
- **`MIN`, `MAX` and `abs` as macros.** The per-component minimum and
  maximum matched as `a->x = MIN67(a->x, b->x)`; the explicit `if` gave
  the third component's registers the other way round.
- **A chained assignment.** The random number generator's seed is
  `s = *p = (i << 16) + i;`; two statements put it in another register.
- **The second argument first.** `MatAnglesXYZ` computes each `ratan2`'s
  second argument before its first; it matched with the second in a local
  beforehand.
- **The GTE functions stay asm.** Six functions drive the GTE with
  integer work between the operations and an operation's results read
  while the next one's inputs load: `MatRotation`, `MatRotationV`,
  `MatMulGte`, `MatMul`, `VecRotate`, `VecRotateGte`.
  That could be hand-scheduled asm or C with GTE macros that omit the
  nops; I haven't settled which.

## The functions

| Function | State | Notes |
|---|---|---|
| `ScriptEval` | matches | a script's expression evaluated on a value stack |
| `GameInitHook` | matches | empty |
| `MathDiv64` | matches | a 64-bit by 32-bit division |
| `MathShlDiv` | matches | `(a << s) / b` through it (group 5, wave 6) |
| `MathSqrt` | matches | a square root (the GTE's leading zeros) |
| `MathSqrt64` | matches | a 64-bit square root |
| `MatLookAt` | matches | a look-at matrix from two points |
| `MatRotation`, `MatRotationV` | match | GTE: a rotation from angles (group 5, wave 2) |
| `MatTranspose` | matches | a transpose |
| `MatInvert` | matches | an inverse in place |
| `MatInverse` | matches | an inverse |
| `MatLookAlong` | matches | a look-at matrix from a direction |
| `Matrix::RotationY` | matches | a rotation about y from a direction |
| `MatAngles`, `MatAnglesXYZ` | match | angles from a matrix |
| `MatMulGte`, `VecRotate`, `VecRotateGte` | match | GTE: a matrix product, a vector through a matrix (group 5, wave 2) |
| `MatMul` | matches | GTE: a matrix product (group 5, wave 3) |
| `QuatFromAxis` | matches | a vector scaled by a sine |
| `QuatRotate` | matches | a vector turned by a quaternion |
| `QuatMatrix` | matches | a matrix from a quaternion |
| `Random::TimeSeed`, `Random::Seed` | match | the time, a seed set |
| `Random::Next` | matches | a random number |
| `VecMin`, `VecMax` | match | minima and maxima |
| `VecNormalize` | matches | a normalisation to 4096 |
| `VecSetLength` | matches | a scaling to `1 << s` |

## Second pass

- `MatInvert`: the negated translation is three loads, three
  negations, three stores (`x = v.x; ...; x = -x; ...; m->t.x = x;`);
  negating in the loads' statements interleaved them.

## Group C, continued

`QuatRotate` (a vector turned by a quaternion, in 4.12) matches with
each output's two cross terms grouped as one difference:
`(s * v->x + 2 * (q->x * d) + ((q->w * q->y >> 11) * v->z - ...)) >> 12`;
added one by one, the products came out in other registers.

## Group C large functions

`ScriptEval` (the scripts' expression evaluator) matches. It keeps a
stack of 256 values and of 256 `Ent67` entries; `Ent67` has a
constructor and an empty destructor, which gives the original's
constructor loop (255 down to -1) and the destructor countdowns before
each return. What it took, from 507 off:

- the counter `n` declared before the constructed array;
- the unset-slot error as one `goto` to a label after the final return;
- every element reached as `s->m_00[i]`, never through a pointer local;
- case 0's kinds as a switch (`case 2:` / `case 3: case 4:`);
- the call's fields re-read for each use;
- the binary operators as `vals[n - 2] = vals[n - 2] OP vals[n - 1];
  n--;` (decrement after);
- the assignment's kind read into an `int` and tested through a `u16`
  copy (the original's `andi`);
- logical not as an explicit if/else;
- the call's argument address hand-scaled, `(int *)((n << 2) + (int)vals)`
  (the operand order of the `addu`).

## Group 5

- `MathSqrt` (a square root, rounded, two bits a pass from the GTE's
  leading zeros) matches, with `GTE_LZC` from `include/gte.h` (the file now
  includes it). The value shifted up is a copy of the argument set after
  the early return for 0 and 1 (`if ((u32)x < 2) return x; v = x; r = 0;
  ...`); copied at its declaration, it and the pass count swapped `$a3` and
  `$t0`.
- `MathDiv64` (a 64-bit value, as `lo, hi`, divided by a 32-bit one,
  16 bits at a time, the divisor rounded up to its top half for the
  estimates) is written and parked. The control flow is the original's: a
  `while` shifting the value up while its top half is 0, then `while (n ||
  hi >= d)` with the estimate's branch. What's left is the product `(t <<
  16) * d`, which has to be 64-bit (`multu`, `mflo`, `mfhi`): as a `long
  long`, GCC keeps it in a register pair, copies all three parameters out of
  their registers and reads the high word through a 64-bit shift (`srl
  0`); the original reads both halves straight from the multiply into
  `$a0` and `$v0`. Without the 64-bit product the registers are the
  original's, so it is only that; the high word as an expression of its own
  gave a second multiply. A permuter run found nothing.
- `MathSqrt64` (the same square root on 64 bits, with 64-bit adds and
  compares written in 32-bit halves) is still asm.

## Group 5, second pass

- **HI and LO by hand.** `MathDiv64` matches, and `MathSqrt64` (the
  64-bit square root) with it: their divides and multiplies are `asm`
  statements of their own (`DIVU67`, `MULTU67`), each result moved out by
  another (`MFLO67`, `MFHI67`), all `volatile`. That's what the original
  shows: between a `divu` and its `mfhi`, or a `multu` and its `mflo`, GCC
  scheduled other work (`mflo $v0; addu $t1, $t1, $v0; mfhi $a1`), which it
  can't do with a C division (one insn, quotient and remainder moved out
  together) or a `long long` product (a register pair, with the parameters
  copied out of the argument registers for it and the high word read
  through a 64-bit shift). The square's multiply in `MathSqrt64` is one
  statement with its two `nop`s (`MULTU67_LH`, as chunk_68's `SQR64`).
- `MathSqrt64` also wanted: the 64-bit compare as `rh != th ? rh >= th :
  rl >= tl` (the `beq` on the high halves first), the square reusing the
  value's two variables (`xl`, `xh`, where the original's registers show
  it), the high half's difference in two steps (`xh = hi - xh; xh -= lo <
  xl;`) and `r - 1` in a local set before the multiply.

## Group 5, third pass

- `Matrix::RotationY` matches: the scale `0x1000000 / ((ax + az + 2 * max) /
  3)` goes into the variable that held the maximum (`mx = 0x1000000 / ...;`
  then `x * mx`, `z * mx`). With a variable of its own, every register from
  the components' loads on was one off (30 instructions). The permuter found
  it (a copy `mx = k;` for the last product); written plainly it's the
  variable reused.
- `VecNormalize` matches: each component's test and both divisions read
  the field again (`if (0x3FFFF >= ABS67(v->x)) r = (v->x << 12) / len; else
  r = v->x / l; v->x = r;`), the result stored once after the branches.
  Through a local `t = v->x`, GCC filled the first load's delay slot with
  the constant's `ori`, where the original loads it before; with the stores
  in the branches, the join's store came out twice.
- `VecSetLength` (the same scaling to `1 << s`) didn't follow: the original
  copies each loaded component to another register (`lw $a0; addu $a1, $a0,
  $zero`) and stores after a `j` with an empty slot. The same shapes, an
  inline helper taking the component and two variables for it gave 62 to
  63 off; a 10-minute permuter run found nothing.

## Group 5, wave 2

Four of the six GTE functions are C: GCC's code around `asm` statements of
one GTE instruction each (`GTE_MTC2`, `GTE_MFC2`, `GTE_LWC2`, `GTE_SWC2`,
and the operations as `.word`s without `nop`s, as chunk_60's).

- `VecRotateGte` and `VecRotate` (a vector through the rotation matrix,
  and through a matrix set first) match through one inline, `MulRot67`: each
  component split into its top bits (`x >> 15`, the sign kept apart: `if (x <
  0) { x = -x; hx = -(x >> 15); x = -(x & 0x7FFF); } else { hx = x >> 15; x
  &= 0x7FFF; }`), those through IR with `mvmva 0, 0, 3, 3, 0` (unshifted),
  the low bits through V0 with `mvmva 1, 0, 0, 3, 0`, then `(hi << 3) + lo`.
  The `bgez`'s delay slot (`sra $t1, $a2, 15`) is reorg's. The matrix is set
  two words at a time through two scratch operands of one `asm`
  (`GTE_SET_ROT_R`; GCC picks `$v0` and `$v1`, with the second operand listed
  first).
- `MatMulGte` (the rotation matrix times n) matches through `MulRotM67`:
  n's columns go through IR, V0 and V1 in turn (`mvmva 1, 0, 3, 3, 0`, `1,
  0, 0, 3, 0`, `1, 0, 1, 3, 0`), each product's column packed back into rows
  while the next runs. What gave the registers: six variables reused the way
  the original's registers are (a word of n, its half shifted down, the
  packed vector, then a column read back all in one variable), and the two
  rows stored straight from their expressions (`d[0] = ...; d[3] = ...;`).
  GCC 2.91 doesn't split a variable's live ranges, so a variable reused is a
  register reused.
- `MatMul` (m times n) is parked, 18 off: the same two inlines, but the
  matrix's second scratch register is `$a3` where the original has `$a2`, and
  two of n's words swap `$t0` and `$t1`. The variables' declaration order
  (60 orders) changed nothing; the fixed registers `$v1`/`$a2` for the matrix
  left the swap (14 off).
- `MatRotation` and `MatRotationV` (rotations from three angles, or from
  an `SVec67` of them) match, though they looked hand-written: the columns
  read back from the GTE go through two locals (`r4`, `r5`; register
  variables in `$t4`/`$t5` until group 2ac's wave 4, not needed), and each multiply is an `asm` of its
  own (`MULT67`) with its `mflo` (`MFLO67`) several moves later, as the
  chunk's 64-bit maths does; `gpf 1` and `op 1` are `.word`s with their two
  `nop`s. The sine table is read through an entry pointer reused for the
  three angles, and each product's low word is moved into one `u32` and
  shifted into another (`MFLO67(p); v = p >> 12;`, the original's `srl`).

## Group 5, wave 3

- `MatMul` (m times n) matches, from 18 off. Two changes: the matrix
  set through fixed `$v1` and `$a2` (`GTE_SET_ROT_VA2`, local to the chunk;
  `GTE_SET_ROT_R`'s scratch operands got `$v1` and `$a3`), which left 14 off,
  and the last `swc2`'s base a copy of the output pointer taken after the
  first two rows' stores (`e = d; ... GTE_SWC2(11, 16, e);`), which a
  15-minute permuter run found and which gave n's second and third words the
  original's `$t0` and `$t1`. The copy in `MulRotM67` breaks `MatMulGte`,
  so `MatMul` has the inline's steps written out.

## Group 5, wave 4

- Tried and failed: wave 3 went back to `MathShlDiv` (`(a << s) / b`,
  registers) and got it no closer. It is left for a fresh idea.

## Group 5, wave 5

- `MathShlDiv`: 25 to 16 off with the magnitude in its own `u32`
  (`u = a; if (na) u = -a;`, both words shifted from `u`): the shift is no
  longer copied to `$v1` and the negation is on one register. Left: the
  dividend is copied to `$v0` (the original keeps it in `$a0`), and GCC
  computes the low word first where the original computes the high word
  first and puts the low one's `sllv` in the call's delay slot. A
  temporary for the high word, for `32 - s`, or both words, makes no
  difference; a permuter run found only rewrites that change the result.
- `VecSetLength`: with each component's result stored after the
  `if`/`else` (`v->x = r;`, the original's join: a `j` with a `nop` and
  one store) the shape is the original's, but no closer in count (63 off):
  the original copies the loaded component (`addu $a1, $a0, $zero`) and
  computes the limit after the first load. The abs as a ternary, on the
  memory or on a second variable: 61 to 63.
- No `-fno-*` flag helps any of the chunk's parked functions.


## Group 5, wave 6

- `MathShlDiv` matches, from 16 off. The high word is taken into a
  variable first, then the magnitude is shifted in place and passed as it
  is (`hi = (u32)a >> (32 - s); a <<= s; r = MathDiv64(a, hi, b);`).
  With `a << s` written in the call, GCC sets `$a0` before computing the
  second argument, so the magnitude can't stay in `$a0` and is copied out
  at the top. The magnitude is `a` itself, negated in place (no `u32`
  copy).
- `QuatMatrix` (46 off): reading the quaternion in x, y, z, w order,
  the products straight from `q->`, or all the products before the
  stores: 46 to 58. A 6,000-iteration permuter run found only a 925 score
  (from 1420) by declaring it `int` with no return value and computing `wy`
  after `xx`; not taken.
- `VecSetLength` (63 off): the limit computed after the first load, the
  component through a second variable, the abs written out or as a
  ternary: 61 to 63. Built, ours is 82 instructions to the original's 85
  (its copies of each loaded component and the `nop` after each `j`).

## Group 5, wave 7

Counted aligned (difflib over the two instruction lists), as an
instruction missing shifts every later one by position.

- `VecSetLength` from 33 off aligned to 10 (61 by position): each
  component's result stored once after its `if`/`else` (`r`) and the abs
  in a local (`a = ABS67(t); if (a < lim)`); the rest is the copy of each
  loaded component the original makes (`lw $a0`, then `addu $a1, $a0`,
  the abs from `$a1`), which nothing here gives: a second variable, an
  inline taking the value, or reading it twice all compile to one
  register. chunk_68's `VecSetLength64` is the same code.
- `QuatMatrix` from 46 off to 37 aligned (40 by position): a greedy
  `tools/sweep.py` pass, three swaps of independent products and stores
  and a `do { } while (0)` around `m[1][2]`'s.
- `VecSetLength`, the load-then-copy (group 5; still 10 off
  aligned, the source unchanged). What the dumps show is in
  matching_techniques.md's "A loaded value used through a copy". The
  second and third components' shape (`lw $v1, 4($s1)`, the previous
  result's `sw`, `addu $a1, $v1`, everything after from `$a1`) comes from
  loading the next component before storing the previous one into a
  variable of its own and copying it into the working one (`q = v->y;
  v->x = r; t = q;`), the store keeping combine from merging the load
  into the copy, with `t` living past the end of the function's last CSE
  block (a dead `t = 0;` at the end) so that CSE's second pass keeps the
  copy's register for the uses. The first component's copy has no store
  before it, and nothing natural found keeps combine (or CSE's own
  adjacent-copy rewrite) off it: an empty volatile asm between the load
  and the copy gives the copy (17 off by position) but moves the limit's
  computation ahead of the load; group 4's opaque `asm("" : "+r"(x))`
  ties the two into one register. With the copies but not the first, 12
  off aligned, so the parked C stays as it was. A 15-minute permuter run
  from that form found nothing.

## Group 5n

- `VecSetLength`: the second and third components as the
  techniques doc describes (`q2 = v->y; v->x = r; t = q2;`, a dead `t =
  0;` at the end) with the first read through `*(volatile int *)&v->x`:
  the volatile load keeps combine off it, but CSE's adjacent-copy rewrite
  still loads straight into the copy's register, and the limit's `30 -
  s` moves after the load (12 aligned, as without the volatile).

## Group 5o, wave 4

- `QuatMatrix` (37 aligned, unchanged): written in the original's
  order (y, z, x, w loaded; products yy, zz, xy, wz, xz, wy, xx, yz, wx;
  stores m01, m10, m00, m02, m11, m20, m22, m12, m21, which is the order
  of the `subu`/`addu` pairs computed in place in the asm) it is 46
  aligned: the components and products land in other registers (`z` in
  `$v1`, the original's `$v0`, where block-local temporaries of higher
  priority take `$v0`) and the scheduler moves m00 after m02/m20. A greedy
  sweep from there reached 41. Left as it was.

## Group 2x, wave 4

- `QuatMatrix` from 37 to 30 aligned (38 by position): a greedy
  `tools/sweep.py` pass, `m[0][1]`'s store after `m[0][2]`'s and the
  `t.x`, `t.y` zeroes in `do { } while (0)`.

## Group 2ac, wave 4

Workarounds in matched functions:

- `MatRotation`, `MatRotationV`: the `register int r4 asm("$12")` and
  `r5 asm("$13")` pins are gone; plain `int r4, r5;` match.
- `MatMul`: the copy of `out` for the last store's base (`e = d;`
  before the last two reads, from the permuter) is gone; `GTE_SWC2(11, 16,
  d)` matches. `GTE_SET_ROT_VA2` (the matrix through `$v1`/`$a2`) stays:
  `GTE_SET_ROT_R` takes `$a3`, and the five words as C loads and
  `GTE_CTC2`s are scheduled with `nop`s and other registers. As
  `GTE_SET_ROT_VA2(m); return MulRotM67(n, out);` 16 off.
- `VecSetLength` (10 aligned): the abs taken in the load's own variable
  (`a = v->x; t = a; a = ABS67(a);`, the original's abs result in the
  load's `$a0`) or `t` declared `register`: 10 each, combine still merges
  the load into the copy.

## Group 2ad, wave 4

- `VecSetLength` from 10 off aligned to 4 (61 to 25 by position). A
  permuter run (`-j1`) on the committed form found the next component read
  into a variable of its own before the previous store (`a = v->y; v->x =
  r; t = a;`), known from group 5, but it gave the copies of y and z with
  x's still missing. What gave each copy and the original's registers was a
  sweep of which variable each component is read into and which takes its
  abs (243 choices, `tools/sweep.py edits`): x read into `a`, copied into
  `t` and its abs back into `a` (`a = v->x; t = a; a = ABS67(t);`, the
  original's `lw $a0`, `addu $a1, $a0`, abs into `$a0`); y the same in `b`
  (`b = v->y; v->x = r; t = b; b = ABS67(t);`, its own variable: in `a`
  its load and abs take `$a0` where the original has `$v1`); z read into
  `c`, its abs into `a`. Left: z's copy. Reading z into `a` (or `b`)
  keeps z's copy but loses x's (or y's registers); z in its own variable
  for both, 23 aligned. A greedy `tools/sweep.py` pass from there: nothing.
  A 30-minute permuter run from the new form: its best (2 aligned) adds a
  copy of z's abs (`a = ABS67(t); b = a; if (b < lim)`), which gives z's
  registers but not its copy; not committed (a junk temporary).

## Group 2ae, wave 4

- `VecSetLength` matches, from 4 off aligned, as chunk_68's
  `VecSetLength64` (the same code; see that write-up): the halving into the
  function's `r`, `b` and `a`, shifted before the stores (`r = v->x >> 1;`
  ...; shifted at the stores, 4), z's abs back into `c`, and each call's
  result through `a` (`r = a = MathShlDiv(t, s, len);`).

## Group 2af, wave 4

- `QuatMatrix` (30 aligned, unchanged). What the original's registers
  show: each pair's second sum is computed in place in its dying product
  (`xy + wz` into `xy`'s `$t1`, `xx + zz` into `zz`'s, `xz - wy` into
  `xz`'s, `xx + yy` into `xx`'s, `yz + wx` into `yz`'s), and `0x1000` is
  loaded once into `$t2`, the last `0x1000 - ...` written into it. A
  sweep of 1152 variants in the original's order (stores m01, m10, m00,
  m02, m11, m20, m22, m12, m21): each of those five sums in place or not,
  `0x1000` a literal, a variable, or a variable updated for m22, `wx` at
  three places, `yz` before or after the zeroes, each pair's first sum
  through a temporary or not. None reached 30: in this order the products
  come out scheduled in another order altogether. A 35-minute `-j1`
  permuter run from the parked C (18,800 iterations, 2880 to 1160) found
  `w` reused for `xy - wz`, which is 38 aligned.

## Group D2

- `QuatMatrix` matches, from 30 aligned. Its plainest form: the nine
  products as locals straight from `q->` in the order the original's
  `mult`s show (`yy`, `zz`, `xy`, `wz`, `xz`, `wy`, `xx`, `yz`, `wx`),
  then the nine elements stored in the matrix's own order (m00, m01, ...,
  m22) and the translation's three zeroes last (or first, or after the
  first row: the same code). The original's interleaved store order is
  sched2's, not the source's; every earlier pass wrote the stores in that
  order (or let greedy swaps drift from it) and stalled at 30 or worse.
  One spec of 384 variants (the products from `q->` or from x/y/z/w
  locals, the stores in the matrix's order, the original's order, two
  others and 60 random ones, the zeroes at three places) found it: only
  the matrix's order matches, with all six of its variants.

