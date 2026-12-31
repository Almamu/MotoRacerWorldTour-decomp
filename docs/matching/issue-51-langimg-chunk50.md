# The game's chunk_50: chunk_49's object's subclasses (#51)

Subclasses of chunk_49's `Obj49`:
- their constructors (`CanimBase::CanimBase` and the like called first, then
  the vtable and their own fields) and destructors (an array freed);
- a source's position and angles copied in, then a virtual call through
  the vtable's entry at 0x28 (GCC 2's `{delta, index, function}`
  layout: the function called with `this` plus the delta);
- the current position kept as the last one;
- an angle brought within half a turn of another.

One that follows the track (`Trk50`):
- a look-at matrix from one point to another, or along its last
  direction (chunk_67's `MatLookAt`);
- its two directions along the track from four nodes, normalized.

One file, `src/langimg/chunk_50.cpp`, 0x80075440-0x800773E8.

20 functions: 11 match, 2 are parked, 7 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **Two vtable stores.** A constructor two classes down stores the
  middle class's vtable, then its own. Written one after the other, GCC
  dropped the first; with the middle class's field (`m_94 = 0`) between
  them, as an inlined middle constructor would have it, both stay.
- **Stack vectors through pointers, again.** `CanimMove::FacePath` keeps its
  two vectors' addresses in saved registers; with pointer locals
  (chunk_40's technique) for the calls, and the vector itself (not the
  pointer) for the two copies, it matched.
- **An angle in a register.** `CanimMove::AngleNear` keeps the angle in a
  register through its loop; with `*a` in the loop GCC reloads it, and
  with a local, the loop's shape changed. Parked.

## The functions

| Function | State | Notes |
|---|---|---|
| `CanimMove::NewKey` | matches | an object allocated and constructed |
| `CanimMove::FacePath` | matches | a look-at matrix |
| `CanimMove::Line` | matches | its position and angles moved along the step |
| `CanimMove::Tangents` | matches | two directions along the track |
| `CanimMove::AngleTangents` | matches | half the ends' differences |
| `CanimMove::Curve` | asm | 490 instructions |
| `CanimMove::ApplyKey` | matches | a source copied in, a virtual call |
| `CanimMove::KeepState` | matches | the last position kept |
| `__15CanimMoveCamera`, `CanimSideKey::CanimSideKey`, `__9CanimSide` | match | constructors |
| `CanimMoveCamera::Update` | matches | a value passed to a global, then a call |
| `CanimMove::AngleNear` | parked | an angle within half a turn: the angle's register |
| `_._15CanimMoveCamera`, `_._9CanimSide` | match | destructors |
| `CanimSide::Start`, `CanimSide::ApplyKey` | match | a mesh's polygons copied to and from its primitives |
| `CanimSide::KeepState`, `CanimSide::SetPrims`, `CanimSide::BlendPrims` | asm | 131 to 239 instructions (`CanimSide::BlendPrims` matches, group 4p) |

## Fourth pass

- `CanimMove::AngleTangents` (half the differences between a segment's two track
  nodes' neighbours, at 0x84 and 0x8C) is parked: the four short vectors
  copied to the stack (`lwl`/`lwr`) go through `$t4`/`$t5` in the original
  and `$t0`/`$t1` here, and the differences' loads come in another order
  (104 off, the structure the same). The four nodes are read before the
  copies, as the original's.

## $fp pass

- **`CanimSide::Start`** and **`CanimSide::ApplyKey`** (a mesh's polygons copied
  back from, and out to, its model's primitives) match, and chunk_50 now
  builds with `-fmove-all-movables`: both hoist the inner loop's
  constants out of the outer loop, and every other function in the chunk
  stays identical under the flag. The inner loops are `do`/`while`s with
  no entry test; the 24-bit colour words are indexed as
  `((u32 *)poly)[k + 2]`, which gives the original's `k * 4 + 8` address;
  the colour bytes go through one pointer copied and then stepped by 4
  (`cb = &poly->m_00[k]; ca = cb; cb += 4;`); `CanimSide::Start` steps a
  separate pointer to the first colour word, before the polygon; and
  `CanimSide::ApplyKey` takes the destination's address before the source's.
- `CanimSide::BlendPrims` written and parked (236 off, a first draft): the
  model's primitives given colours between two polygon sets (`Lerp50`),
  the sibling of `CanimSide::Start`. Left: the loop optimiser's pointers
  into the two polygons (the original steps `a`, `a + 4`, `a + 0xA` and
  the same for `b`) and its stack slots.

## Group 3

- **`CanimSide::SetPrims`** (the model's primitives given a source's polygons'
  colours and UVs: `CanimSide::Start`'s loop without the blending) matches,
  with the colour word read as `((u32 *)a)[k + 2]` as in `CanimSide::Start`;
  `a->m_08[k]` put the 8 before the index.
- **`CanimSide::KeepState`** (the mesh's polygons given its primitives' colours
  and UVs, the other way round) is parked, 3 off. The loads before the
  loop come in the original's order with the polygon's colour pointer
  computed last, and `cb = &poly->m_04[k]; ca = &poly->m_00[k];` (in that
  order) gives the original's instructions but one: the original computes
  `cb` as `(k + poly) + 4`, apart from `ca`'s `poly + k`. `&poly->m_04[k]`
  gives `poly + (k + 4)`; through an identity inline (the permuter's)
  `(k + poly) + 4`, but in another temporary. Other spellings (`ca + 4`,
  `(u8 *)poly + k + 4`, `k + poly->m_04`) let GCC share `poly + k`.

## Second wave, group 3

- **`CanimMove::Line`** (an object's next position and turn, `m_10` (16.16)
  of the way to the ones given, the flags at 0x94 and 0x98 marked) is
  written and parked. The position half matches, with the object's
  `m_10` read once into a local for the three `MULSHIFT`s. The turn's
  half differs (117 off in all): the original loads the turn's three
  fields before copying the current turn to the stack, keeps the copy's x
  in a register for both subtractions, reads its y and z back with `lhu`
  and a sign extension each time, and adds the three products to the turn
  after all three are computed. Short and `int` locals and the products
  read back from the fields came out further off.

## Third wave, group 3

- **`CanimMove::AngleNear`** (an angle brought within half a turn) matches. The
  loop goes through a copy of the pointer (`short *p = a; while (b < *p)
  *p -= 0x1000;`) and the test after it reads through `a`, against the
  limit in a variable (`int h = 0x800; if (h < b - *a)`). The angle then
  stays in `$a2` through the loop and the test reads that register. With
  one pointer, GCC reloads the angle after the loop. A `short` or `int`
  local for the angle made the loop a strength-reduced induction. The
  variable limit gives the original's `addiu`/`slt` instead of `slti`.
- `CanimSide::KeepState`: none of `(u8 *)poly + k + 4`, `(k + (u8 *)poly) + 4`,
  casts through `int`, identity or adding inline functions, or `(u32)k`
  index gives the original's separate `(k + poly) + 4`; all of them share
  `poly + k` with `ca` (144 built). With `ca` assigned first, all the
  instructions are in place but four registers differ (4 off).

## Fourth wave, group 4

- **`CanimSide::KeepState` matches.** The UV byte's address is `k + poly`, then
  `+ 4`, in a pointer of its own: `cb = &((u8 *)k)[(int)poly]; cb += 4;`.
  Written from `poly` (`poly->m_00 + k; cb += 4`) the add has its operands
  the other way round (`addu $v1, $t3, $a2`, 2 off); every one-expression
  form folds into `poly + k` shared with `ca` or `poly + (k + 4)` (3 off).

## Group 4, wave 4

`CanimMove::AngleTangents` (half the differences between a segment's ends'
neighbours) matches, from 104 off. The original's loads of the copies are
`lh` (and `lhu` with `sll`/`sra`), signed, and all six of the far ends'
coordinates come first: the differences are ints, each read into its
variable first and the near end subtracted after (`int x1 = c.x; ... x1
-= a.x;`). Written `t.x = c.x - a.x`, GCC does the subtraction in
16 bits from `lhu` loads; with the differences in ints but written in one
statement each, the loads come in another order (78 off). The copies'
registers (`$t4`/`$t5`) follow: `$t0` to `$t3` hold the far ends.
`Halve50` reads the three coordinates into ints before it stores any
(the original's three loads, then three stores).

`CanimMove::Line`'s turn half went from 115 off (aligned) to 87, its length
from 201 instructions to 206 of the original's 219: `a`'s subtraction and
addition of the stored turn written as `CanimMove::AngleTangents`'s ints (`int x =
a->x; ... x -= t.x; a->x = x;`), and the products' inputs as `(int)a->x`
(CSE then takes the value just stored, sign-extended, as the original's
`sll`/`sra` before each `mult`). Left: the products' sign extension and
the sums `c + r`, which the original computes after all three products
(`lh` of `c`). Writing the sums as ints (`int x = c->x; x += r.x;`), or
the products into `short` locals, takes more saved registers and changes
the whole function (177 to 208 aligned).

## Wave 4, group 4 (tries, nothing kept)

- `CanimMove::Line`'s turn half comes out in the original's shape with the
  turn copy read through a pointer local (`SVec50 *pt = &t;`, `x -= pt->x`
  and the add back as ints through `pt`: the original's `lh` of `t.x` kept
  in `$t2` and `lhu` plus sign extension for `t.y`, `t.z`), the products
  cast to `short` into int locals and the sums as ints in a block. But the
  first half's `$t` registers then shift by one and `$s5` is no longer
  saved (the original's `c`, `&o->m_7C`, is in `$t4`, which local alloc
  had kept from the copies; ours gets `$t3`), so it's worse overall (74
  aligned differences to 112). Worth combining with whatever gives `c`
  `$t4` again.

## Group 4, wave 4o (tries, nothing kept)

- `CanimMove::Line` (71 aligned): the turn copy read through `SVec50 *pt =
  &t;` (copied before or after reading `a`; the add back through `t`,
  through `pt`, or as ints) is 105 to 131 aligned. The first half's
  registers move, as wave 4 found.
- `CanimSide::BlendPrims` (170 aligned, a first draft), notes for whoever takes
  it. The original loads `0x20004`, `0x40`, `0x20000`, `0x18000000` and
  `0xFFFF` through `$t8`. `0x20004` is stored at entry to 0x18 and
  reloaded from there, and the index and primitive pointers live at
  0x10 and 0x14. That is what hoisted pseudos left without a register
  look like (chunk_42's `MotoAi::Speeds`), so the loop needs more than
  nine values live across it. The polygons are walked through six
  pointers (`a`, `a + 4`, `a + 0xA`, and the same for `b`), and the
  inner loop through four more set from `k * 4` (`+ 8` for the colours).

## Group 4, wave 4p

- **`CanimSide::BlendPrims` matches** (170 aligned before), no workarounds. Five
  changes, each checked against the original:
  - the corners' colours read through their words' addresses,
    `((u8 *)&a->m_08[k])[j]` (and `b`'s), as the stores already were:
    the first byte's address stays `(k * 4 + 8) + a` and the next two
    fold into `a + k * 4` with offsets 9 and 0xA, the original's four
    inner pointers (`a->m_08c[k][j]` gives one pointer per polygon;
    170 to 58 aligned);
  - each colour written out as `b + (a - b) * t / 0x10000` instead of
    through the `Lerp50` inline: the inline evaluates `a`'s address
    first and computes the stored value before the store's address,
    where the original reads `b`'s address first and loads `p->m_08`
    before the division ends (58 to 8);
  - `b` declared before `a` and stepped before it (`b--; a--;`): the
    loop's pointers into each polygon are then emitted in the original's
    order and `a + 4`, `b + 4` take `$fp` and `$s7` (8 to 0);
  - the kind byte read into an `int` before its test (`int c = a->m_18;
    if (c == 0x40) p->m_12 = c;`): the original stores the loaded byte,
    where `p->m_12 = a->m_18` inside the test stores a constant 0x40.
  The 0x20004 mask in the stack slot and `$t8` reloads are GCC's own
  once these are right.

## Group 4, wave 4r

- **`CanimMove::Curve` is compiled C** (490 instructions; written and parked,
  371 off aligned, 33 instructions short). The `sub`s splat marks as
  hand-written are `MULSHIFT`'s (`include/mulshift.h`), the prologue and
  epilogue are GCC's, and its shift constants are reloaded at each use as
  the volatile macro's are elsewhere.
- What it does: chunk_49b's mover calls it on a curved segment. From
  `t = m_10` it makes the cubic Hermite weights in 27-bit fractions (`tt
  = t*t >> 2`, `ttt = t*tt >> 19`, `tt >>= 3`; `2ttt - 3tt + 1`, `3tt -
  2ttt`, `ttt - 2tt + t`, `ttt - tt`) and blends the two end positions
  with the directions at them (`m_5C`, `m_68`, from `CanimMove::Tangents`):
  each scaled with `MULSHIFT(.., h, 27)`, summed with three
  `VecAddTo` calls into `m_44`. Unless `m_94`'s low byte is set it
  does the same for the turn (shorts; `m_84` and `m_8C`, from
  `CanimMove::AngleTangents`) into `m_74`, and marks the flags at 0x94 and 0x98 as
  `CanimMove::Line` does. It also copies the neighbouring nodes' position
  and turn to locals it never reads (the original does too).
- Left: the turn's sums. The original sign-extends each product and each
  partial sum before adding (`sll`/`sra` pairs, 33 of them); here combine
  drops them, as every result ends in a `sh`. `CanimMove::Line`'s parked
  turn has the same difference ("adds the three products, sign-extended").
  And from the first struct copy on, the short-lived temporaries take
  `$t6`/`$t7` where the original's take `$s1`/`$s2`; with that `o` and
  the weights take `$s4` and `$s2`-`$s5` instead of `$s7` and
  `$s3`-`$s6`. Tried, no better: the products through inlines (`Scale50`
  per vector: 383 aligned; a `MULSHIFT` inline per product: 371, its
  first-argument copy as the original's `addu $t8, $s1, $zero`),
  `m_10` read again for each use, `--gcc 2.95.2` (421).

## Group 4, wave 5

- **`CanimMove::Curve`'s turn sums now extend each short** (371 to 363
  aligned, 492 instructions of the original's 489): each partial sum
  computed into ints and stored from them (`int x = a.x + b.x; ... s1.x =
  x;`, and the same for `s2` and `s3`), and the turn's inputs as `(int)`.
  `s1.x = a.x + b.x` is narrowed by the front end to a 16-bit add (both
  operands are promoted shorts and the result is truncated), which needs
  no extensions; the sum through an int isn't, so every product and
  partial sum is read back (CSE'd from the register just stored)
  sign-extended, the original's 33 `sll`/`sra` pairs. Left: the
  original adds all nine before storing any, loads `m_10` twice (for `u`
  and `t`), keeps `a0` in `$fp` from the start, and spills the sums'
  address arguments; the register shift from the first struct copy on is
  as before.
- `CanimMove::Line` (71 to 63 aligned): the turn read into ints before the
  copy of the old turn (`int x = a->x; ... t = o->m_7C; x -= t.x;`), as
  the original loads `a` first. Tried, no better: the products into
  `short` locals (assignment then sign-extends, which the original does
  before each store: `r.x = rx = MULSHIFT(..)`, 72; as `int rx =
  (short)MULSHIFT(..)`, 70, 68 with the add back as ints) but the sums
  `c + r` are then narrowed and load `c` with `lhu`, ints for the sums
  included (an `int` temporary for `c->x + rx` changes nothing); the
  copy read through a pointer (105 to 126, as before).

## Group 4t, wave 4

- `CanimMove::Line` (63 aligned), not moved. Tried:
  - the products as `int rx = (short)MULSHIFT(...)` stored to `r.x` and
    the old turn read into int locals before the sums (`int cx = c->x;
    u.x = cx + rx;`): the sums are then the original's (`lh` of the old
    turn, the products' registers added), 70 aligned;
  - the turn's difference and add-back as inlines on `&t` (`SSub50(a,
    &t)`, `SAdd50(a, &t)`), each reading `a`'s fields into ints and the
    copy's into `short` locals: every load comes out as the original's
    (`lh` of `a`'s fields, the copy's x by `lh` once and kept for the
    add-back, its y and z through `&t` as `lhu` + `sll`/`sra`, both
    times). But the position half then loses `$s5` (frame 0x58, not
    0x60): its products' registers come from global alloc's first pass,
    which takes registers already used, and the original's turn half has
    the third product's shift constant in `$s5`. With the inlines that
    constant goes to a `$t` register and everything before it moves (132
    aligned). Worth taking up from there: find what keeps the turn half's
    `$t` registers busy at the third product in the original (the copy's
    pointer `$t1`, its x `$t2`, `c` `$t4`, the first two constants `$t6`
    and `$t7`).
  Note (`-dl`): in the position half each MULSHIFT's asm has its shift
  as `(const_int 16)`, its second input as the memory `v->x` and its
  result set straight into `p.x` in memory, so reload supplies all three
  registers (the `$s5` of the original's `mfhi $s5` and `lw $s5, 8($s1)`
  is a reload register, as are the `$t6`/`$t7`/`$s5` loads of 0x10 in the
  turn half). They follow reload's order of spill registers, which counts
  uses across the whole function: that's how the turn half moves the
  position half's registers.

## Group 4w (tries, nothing kept)

- `CanimMove::Line` (63 aligned): the turn's difference and add-back as
  inlines reading `a` into ints and the copy into `short` locals
  (`SSub50(a, &t)`, `SAdd50(a, &t)`) reproduces wave 4u's 134 aligned;
  no global is read in the turn half, so #664's struct-field alias has
  nothing to apply to.

## Group 4x

- `CanimMove::Curve` (363 aligned, unchanged): all nine turn sums computed
  into ints before any store (each partial sum read back as `(s16)`)
  gives the same code. The difference starts at the struct copies:
  `pb`'s words go through `$a0`/`$v1`/`$t0` in the original (ours
  `$t7`/`$s7`/`$t8`) and `sa`'s `lwl`/`lwr` temporaries through
  `$s1`/`$s2`, saved registers, so in the original those pseudos live
  across a call (a copy's value reused later?).

## Group 4z (greedy sweeps, aligned ranking)

- `CanimMove::Line` from 63 to 47 aligned (98 off): `do`s around the
  three `-=`s of the turn and `a->x += t.x;`, and the `u` and `a` field
  writes reordered.
- `CanimMove::Curve` from 363 to 290 aligned (404 off): the MULSHIFTs'
  order (each `.z` after the next vector's `.x`/`.y`), `r = s3;` before
  the copy into `m_44` (it only reads `s3`), three `do`s and `x`/`y`
  split.

## Group 4aa (hand edits on the swept source)

- `CanimMove::Line` (47 aligned, 211 built for 219): no change. Each of
  the five `do`s dropped is worse (47 to 53-75 aligned), and the turn
  written plainly in shorts (`a->x -= t.x; ... r.x = MULSHIFT(k, a->x,
  16); u.x = c->x + r.x; ... a->x += t.x;`) is 89-145. The original
  (read from the asm): the turn's x through the copy's slot (`lh`), y
  and z through a pointer to the copy as `lhu` + `sll`/`sra`, the
  differences stored and sign-extended again as the products' inputs,
  each product sign-extended before its store (it's read back as the
  short for `u`), and the sums back from `lh` of a again.

## Group 1al

`CanimMove::Line` (47 aligned) and `CanimMove::Curve` (290) share a 37-opcode
run (three MULSHIFTs and the `VecAddTo` sum: 5588's position, BEC's
`d` and its first sum). 5588's build is right there; BEC's is wrong only
by registers (its MULSHIFT temporaries in `$s1`/`$s2`). The twelve
position MULSHIFTs in the original's order (a, b, c, d, x y z each: the
original's load order) give 314 aligned, the turn's in order too 366: the
sweep's order stays.

## Group D2

- `CanimMove::Line` matches, from 47 aligned (98 by position). The turn
  half is the position half's twin written with SVECTOR helpers that the
  original inlined: `SVecNe50`, `SVecSub50`, `SVecAddTo50` and `SVecAdd50`
  as static inlines in the shape of chunk_68's matched `SVecAdd` (each
  component read into an `int`, the op, then the three stores). Written
  that way (no `do { } while (0)`), the compare's flag in `$a0`, the copy's
  `lhu` + `sll`/`sra` reads through `&t` and the reuse of `t.vx`'s register
  come out as the original's: 35 aligned. The rest was the products: each
  `MULSHIFT` result put in a `short` local and stored right away (`x =
  MULSHIFT(k, (int)a->vx, 16); r.vx = x;`, the three in turn) sign-extends
  it before the store, as the original does. With that it matches. The
  sibling `CanimMove::Curve` (parked, not tried here) adds its angles the same
  way and may take the same helpers.


## Group D4

`CanimMove::Curve` from 290 to 162 aligned, with group D2's lead from the
matched `CanimMove::Line`: the turn's three sums through `SVecAddTo50`
(the products stored straight into the four `SVECTOR`s; each product in a
`short` local first, as `CanimMove::Line` has them, is 335 to 346), the
position's and the turn's products in natural order (each vector's x, y,
z, then the next: the original stores `a` at 0x50-0x58 in a row), and the
blend's `tt` and `ttt` read `o->m_progress` themselves (`MULSHIFT
(o->m_progress, o->m_progress, 2)`): the original loads it twice, once
for `u`. Left: the original keeps `a0` in `$fp` and loads `a1` from its
stack slot at its use; ours spills `a0` to its home slot and gives `a1`
`$fp`, which moves every register after it. Not it: the turn's products
in any of the 24 vector orders, either pointer through a block-local
copy, `r` dropped or set after the position's copy.


## Group D14

`CanimMove::Curve` (162 aligned, unchanged): why `a0` and `a1` swap, read in
the greg dump (`tools/regprio.py --keep`). Global alloc takes `h00` ..
`h11` (`$s2`-`$s5`), `o` (`$s6`), `a0` (`$s7`) and `a1` (`$fp`) in that
order; then reload needs four registers for the first `MULSHIFT` (insn
69) and spills `$t8`, `$t9`, `$s7` and `$s1`, which puts `a0` on the stack.
The original has `o` in `$s7`, `a0` in `$fp`, a shift constant in `$s2`
and `a1` loaded once from its slot into `$t9` for its three reads: so
there `a1` was taken first (`$s2`), the `h`s and `o` after it, and reload
spilled `$s2`. `a1` needs a priority above `h00`'s 7091: with 4
references a live range under 12 insns, so in the original its load from
the stack slot sat by its uses. Not it: `const` on any parameter, the turn
block as an inline, `a0`'s reads in `do { } while (0)`s (worse, and `a0`
still spilled), `a1`'s vector copied once (`SVECTOR v1 = *a1;`, which
takes `a1` out of global alloc altogether).

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `CanimMove::Curve` (still asm, not attempted): 26 `sub`s, all `MULSHIFT`'s
  (the first at 0x80075CDC). The frame is GCC's: `$ra` in the top slot,
  then `$fp` and `$s7` down to `$s0`, stored in that order except for the
  registers the scheduler moves up to before their first write.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D22

`CanimMove::Curve` matches, from 162 aligned. The opcodes first (D5c's
opdiff), then the registers:

- The position's three sums with their addresses in locals, declared
  `p1`, `p3`, `p2` (`Vector3 *p1 = &s1; Vector3 *p3 = &s3; Vector3 *p2 =
  &s2;`) and passed to the three `VecAddTo`s: `&s2` is then set before the
  first call, in `$s0`, and `&s1` and `&s3` are pseudos reload spills to
  0xC4 and 0xC0, as the original's. With `&s1` and `&s3` written in place
  GCC builds `&s3` again at the third call (162 to 37 aligned; the
  declaration orders `p1 p2 p3`, `p2 p3 p1` and `p2 p1 p3` are 6 off).
- `r` copied as ints after the sums (`VecCopyL50(&r, &s3)`) rather than as
  a struct (`r = s3`): the BLKmode copy invalidated CSE's memory, so the
  position's copy loaded `s3` again; as three ints the loads are shared,
  and the copy's stores are scheduled after the flags (37 to 54 aligned but
  489 instructions, as the original's, and 56 by position from 253).
- The second key's position read into three ints (`int x = s->vx; ...;
  pb.vx = x; ...`) rather than as a struct copy: the copy's temporaries had
  taken `$s1`, `$s2` and `$t8`; with them `$a0`, `$v1`, `$t0`, and `o` and
  `h11` back in `$s7` and `$s6` (54 to 1).

No register pin was needed. The earlier note's reading (`a1` given a
register first, then spilled) was the symptom: the two struct copies'
extra pseudos were what pushed `a0` out of `$fp`.
