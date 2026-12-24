# The game's chunk_18: shapes, a bike's sound and a menu cursor (#19)

- a shape's points placed through its matrix at 0x60: each point's
  position at 4 transformed (`func_80098768`) and moved by the matrix's
  translation into 0x10, then the shape's own at 0x18 into 0x44
  (`func_8003674C`);
- a race object's bike (at 0x154): bit 12 of a channel's flags cleared,
  the channel's value at 0xC set from its reference, a byte at 0x34
  cleared, then, with a sound at 0x158, chunk_04's `func_8001B350` and
  `func_8001AFF4` with the bike's model's position, the result written
  to the position's y; five bytes from 0x16F cleared (`func_80036850`);
- `func_80097E4C` called with a short vector's three values
  (`func_800372E8`);
- a menu cursor moved by a direction: its entry and a second counter
  stepped, wrapped or stopped by the mode at 0x2F, then the new entry's
  sequence started through `func_80019578` (`func_80037318`).

One file, `src/langimg/chunk_18.cpp`, 0x80035518-0x8003762C.

7 functions: 4 match, 1 is parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **A callee's result, unused.** `func_80036850` calls chunk_04's
  `func_8001B350` without using its result, but the callee returns one
  (`$s2` into `$v0` before its `jr`); declared `void`, the vector's copy
  before the call came out in other temporaries (8 off). Declared `int`,
  it matched (the permuter's find, checked against the callee).
- **A pointer from an inline function.** The same function reaches the
  channel at 0x100 of an object through an inline function returning its
  address, called twice; written as a field path GCC folded 0x100 into the
  loads.
- **A switch's range check.** `func_80037318` tests the mode for 0, then
  below 0 and below 3: a `switch` with `case 0:` and `case 1: case 2:`;
  `>= 0 && < 3` became one unsigned compare. Its last two tests (the mode
  after moving) are an `if` on the mode with a two-case `switch` inside
  for 1 and 2.
- **`func_80037318`** was parked here: moving back, the original lays
  mode 0's body before modes 1 and 2 (a switch's bodies after its
  compares); here mode 0 was an `else` after them (15 off). As a full
  `switch`, GCC compared 1 first. Matched in wave 2 (below).
- **Parked.** `func_80035518`, a shape's points pushed out of the ground
  (up to three passes, each point up to 50 tries): 43 off, the saved
  registers of the point, its try counter and its hit flag rotated. The
  chunk is now built with `-fmove-all-movables` (the 0x19000 limit and the
  stack addresses are hoisted to spill slots in the original); the other
  functions match under it. The passes are a `goto` into the body with the
  `iter < 3` test above it (no C loop gave that layout), and the largest
  move by axis is an inline `Max18` returning `Abs18(v) > Abs18(m) ? v : m`
  (as `if`s, 112 off). The decomp-permuter found reading the translation
  through a `long *` (225 off before these).
- **Still asm.** `func_80035904` (914) and `func_80036964` (609), not
  tried.

## The functions

| Function | State | Notes |
|---|---|---|
| `func_80035518` | parked | a shape out of the ground: two registers of the max-abs helper (18 off) |
| `func_80035904` | asm | 914 instructions |
| `func_8003674C` | matches | a shape's points placed |
| `func_80036850` | matches | a bike's channel and sound |
| `func_80036964` | parked | the shape's flight frame: registers and spills (588 off, the frame laid out as the original's) |
| `func_800372E8` | matches | a short vector passed on |
| `func_80037318` | matches | a menu cursor |

## Group 2, wave 2

`func_80037318` matches: the second wrap is a full `switch` on the mode
with an empty `case -1: break;` besides cases 0, 1 and 2. With it, GCC's
compare tree tests 0 first, then below 0, then 1 and 2, and lays the
bodies out in case order, mode 0's first, as the original. A `goto`
version of the same tree matched too; the empty case is the plainer.

## Group 2b, wave 4

- **`func_80035518`, 43 to 18 off.** The matrix through a pointer,
  `MATRIX *m = &o->m_60;` (its translation then at `0x14($t0)`, as the
  original; the copy back written out on `m->t`), and the outer loop as a
  `do { ... } while (moved && iter < 3);`: the decomp-permuter's find was
  the `goto` body wrapped in `do { } while (0)`, which rotated the point,
  the try counter and the hit flag into the original's registers; the
  plain do-while gives the same. `hit = 1;` after its call, and `Max18`
  with the two abs values in locals (`av`, then `am`) fixed all but its
  own two registers: the result (the old maximum) in `$a1` and the new
  value in `$a0`, the other way round. `?:`, `if`/`else`, a result local,
  swapped arguments, a pointer and turned comparisons don't change that.
- **`func_80036964` parked, 588 off** (the shape's flight frame: its
  speed falls and drags, it turns, it is moved to the bike's aim and put on
  the ground, then bounces off it). The same length and the original's
  frame, but its registers rotated (the shape in `$s5`, the original
  `$s6`) and two spill slots fewer. What gave the frame (see
  matching_techniques.md, "An inline function's frame is one slot"): the
  first step as an inline function (its 32-byte frame is reused whole by
  the turn's product matrix), the turn in a block, the bike's vectors
  copied with `VecCopyL18` (int loads, not a struct copy), and the aim as
  an inline (`Aim18`) whose frame (a short vector and two vectors) lands
  in the freed scratch vectors at 0x80. The aim matrix sits at 0xB0, past
  the scratch vectors, and stays while they are freed: only declaring it
  in their block and using it through a pointer after the block gave that
  (not the original's form; nothing plainer found). Also: `0xC00` in a
  local (`k`), so GCC multiplies (a constant is folded to `x * 3 >> 2`);
  the packed 10-bit triples read as a `Pack18` bit-field word, once each;
  the speed tests are the branchless `abs` macro.

A flag sweep: `func_80036964` is 539 off with `-fno-rerun-cse-after-loop`
(588 without); `func_80035518` is far off with it or `-fno-gcse`.
