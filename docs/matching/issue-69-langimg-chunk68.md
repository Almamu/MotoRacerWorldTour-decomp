# The game's chunk_68: the vectors' operators, a menu's slots (#69)

The game's vector library (add, subtract, scale, shift, compare, dot and
cross products in fixed point, squared lengths and lengths, a
normaliser), a cubic ease, the game's start (the libraries, the cards,
then the main loop), and a two-player menu: its slots' callbacks, its
settings copied out, and the players' HUD each frame. One file,
`src/langimg/chunk_68.cpp`, 0x800990E8-0x8009B17C.

47 functions: 44 match, 3 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, and no
small globals (`langimg.chunk_68_*`, `--small-externs=` left empty).

## Notes

- **Read, then operate in place.** The vector operators load the
  first operand's three fields, then the second's, then do the
  arithmetic: `x = a->vx; y = a->vy; z = a->vz; x -= b->vx; ...`, then
  the three stores. On `SVECTOR`s the locals are `int`.
- **Fixed point with `MULSHIFT`.** The dot and cross products, with 12
  bits of fraction or a variable count, use the game's macro
  (`include/mulshift.h`). The 4.12 dot product matched with the sum built
  as `r = x + y; r += z;`; the variable-shift one as one expression.
- **The cross product's caller passes its arguments on.**
  `VecCrossShiftCall` only calls `VecCrossShift` and returns its first
  argument; the other three go through in `$a1` to `$a3` untouched.
- **The game's start.** `main` calls four setups, opens a card
  file, then loops forever on the main loop's step with a counter. The
  counter is set to 0 after the first call (it lands in the second
  call's delay slot), and the loop's argument is a scalar built with
  `la` each time (`&gMr3ModuleRunner`).
- **A 64-bit square, as an `asm` macro.** Four functions (the squared
  length, shifted or not; the length through a 64-bit or a 32-bit square
  root; and one through the GTE's leading-zero count) square each field
  with `mult; nop; nop; mflo; mfhi` and add the halves in C, carry
  included. `SQR64` gives that shape; the registers are still about 18
  instructions off, so they're parked.
- **`abs` as a macro and an inline helper.** The normaliser tests each
  field with `sra`/`xor`/`subu` (the `ABS` macro) and stores once after
  both paths (division or `MathShlDiv`): an inline helper,
  `ScaleDiv`. The registers are still off (parked).
- **The players' HUD.** `MenuConfigurationShow` prints each player's label, calls
  `InputRumble` with a value times `0xFF01` while a counter runs down,
  and fills ten value slots from a layout table.
  Keeping pointers to the field arrays (`int *sel =
  m->m_A9C->m_08.m_18;`) brought it from 266 to 88 off; the rest is
  registers: the original compares with 4, 7 and `~2` through `$t6`, the
  reload register (parked).
- **A slot's callback.** `MenuConfigurationPadType` matched after the permuter
  replaced a local `int *p = d->m_114` with `d->m_114[...]` at each use.

## The functions

| Function | State | Notes |
|---|---|---|
| `VecSetLength64` | matches | the normaliser |
| `VecLength`, `VecLength64` | match | the length (32-bit root with the GTE's count; 64-bit root) |
| `VecLengthSq` | matches | the squared length, or 0xFFFFFFFF past 32 bits |
| `VecLengthSqShr` | matches | the squared length, shifted |
| `VecMulShift` to `VecSubTo` | match | scale (by an integer or in fixed point), divide, negate, add, subtract (15 functions) |
| `VecCrossFix`, `VecCrossShift`, `VecCrossShiftCall` | match | the cross product, 4.12 or with a shift, and its wrapper |
| `VecDotFix`, `VecDotShift`, `VecCross` | match | the dot products and the integer cross product |
| `VecShr` to `SVecSubTo` | match | shifts, equality, `SVECTOR` sums |
| `main` | matches | the game's start |
| `MenuConfigurationSetImages` | matches | the settings, copied out of `gVrmTable` |
| `MenuConfigurationShow` | parked | the players' HUD: `$s7`'s address set late (2 aligned) |
| `MenuConfigurationPadType`, `MenuConfigurationStart`, `MenuActionVib` to `MenuCurveClose` | match | the menu's slots, callbacks and counters |
| `MenuCurveEase` | matches | a cubic ease |
| `MenuCurveDraw` | matches | a lap's graph: the eased curve through its three points, the frame and the ticks (the ticks' copy and step as asm) |

## Group 5, wave 4

- Tried and failed: wave 3 went back to the four `SQR64` functions (about 18
  off each, registers) and got none of them closer. They are left for a fresh
  idea; the `SQR64` shape itself is right, only the allocation differs.

## Group 5, wave 5

- `MenuConfigurationShow`: 69 to 51 off, two of its stores in `do { } while (0)`
  (a greedy `tools/sweep.py dowhile` run). No `-fno-*` flag helps any of the
  chunk's parked functions by more than a few instructions.

## Group 5, wave 6

- `VecLengthSq` (the squared length, or 0xFFFFFFFF): 18 off to 16 (10
  when aligned). The result is a variable of its own (`r = tl;`, then -1
  if the high word is set), as the original's `addu $a1, $v1, $zero` and
  `addiu $a1, $zero, -1` show. The second carry is written against `l2`
  (`th += tl < l2;`) and the first sum is `l1 + l0`, which gives the
  original's registers for the second sum. Left: the original makes the
  copy before the carry and keeps the sum (`$v1`) for it. GCC merges the
  two, so it is one instruction short. `r = tl` before the carry,
  `r = tl = ...`, the sum into `r` directly, and a `?:` return don't keep
  the copy. A permuter run found nothing that keeps it.
- `VecLength64` with the three products summed as a 64-bit `long long`
  comes out longer. Built from the halves it is 63 instructions for 43.
  Through an `"=x"` asm output (the product left in `hi`/`lo`), GCC moves
  it out itself, `mfhi` first and in other registers.

## Group 5, wave 7

- `MenuCurveDraw` written and parked, 81 off of 468 (the sibling of
  chunk_69's `MenuBdVitesseDraw`). What it took:
  - `w = c[2] - c[0] - 20;` rather than `x1 - x0` (the original subtracts
    the corners); the spilled locals declared in the order of their stack
    slots (`sx, sy, x0, x1, w, y0, y1, h`).
  - The points read twice in full (`s->m_04->m_194->m_C4[i][n - 1].m_02`,
    then `.m_00`), no pointer local: with one the loop pass makes the row
    offset `0xC4 + 20 * i`, the original's is `20 * i` with the
    `0xC4` in the loads.
  - One variable for the loop counter and both ticks' loops (the original's
    `$s4` throughout): 224 to 141.
  - Each section its own packet pointer (the curve's in the loop, the
    frame's, the ticks'), and the curve's two words in temporaries before
    the pointer is read: the original reads the buffer before the stores.
  - The ticks' draw mode as in matching_techniques.md's "a draw mode just
    past a primitive", the link reading the global; then `r = q; q += 2;
    gPacketNext = (u8 *)q; r[2] = 0x03000000;` for the line after it: the
    original's copy of the old pointer for the line's tag.
  - The curve's and the frame's links as `ADD_PRIM_E` (a sweep of all 256
    `ADD_PRIM`/`ADD_PRIM_E` combinations: 122 to 108).
- Left: the original reads `gPacketNext` again for the ticks' last link
  (`lw $t9`), after the line's four stores through the new pointer; GCC
  knows it is still the pointer it stored and links a copy, one temporary
  fewer, which moves the loops' constants by one register. `gPacketNext +=
  8` and a read back, the stores through the global, the tag through the
  new pointer, a `"memory"` clobber on the link: all worse. A permuter run
  (several thousand iterations) found nothing real.

## Group 5, wave 8

- `MenuCurveDraw` from 81 to 73 off, still parked. The ticks' last link
  now reads `gPacketNext` again, as the original: the line's tag is stored
  through a pointer variable (`u32 *t = r + 2; *t = 0x03000000;`). As
  `r[2]` the store is marked as in a struct, and GCC 2's alias heuristic
  takes such a store as unable to change a scalar global
  (matching_techniques.md, "Types"). The opcodes all match now.
- Left: registers. The links' two outputs come out `$a0`/`$v1` where the
  original has `$a1`/`$a0`, and the lines' temporaries are one register
  off. All 63 mixes of `ADD_PRIM68` and `ADD_PRIM68_E` in the ticks' loops
  were no better. A local copy of the global for the link, a `volatile`
  read and a permuter run (6,500 iterations) didn't help either.


## Wave 4g: register priorities from the dumps

- `VecLengthSqShr`: 23 to 16 off. It's all local alloc (one block): the
  original reuses registers for the third square (its low word where the
  first square's was, its high word where the first's high was) and keeps
  the high sums in the second square's register. A script that compiled
  each choice of reused variables found the best: the third square into
  `l1, h2` and the high sums accumulated in `h1`. Splitting the `asm` into
  one for the `mult` and one each for `mflo`/`mfhi` puts the sums in the
  original's order (low first) but moves the rest (25 off).

## Wave 4h

- `VecLength`: 21 to 17 off. The original's registers follow five
  values reused as in `VecLengthSqShr` (`a`, `b`, `c`, `d`, `e`: the
  first square's words, the second's, the first low sum), but the third
  square's low word has to be a variable of its own (`f`): reusing `a`
  for it is 21. What's left is local alloc taking the high sums `d` first
  (8 references over 10 insns) and giving them `$v0`, which the original
  gives the first low word. Neither splitting `d` into a variable per sum
  nor swapping the operands of any of the six additions (all 64 orders)
  changes a register: local alloc ties each sum's result to its dying
  operand either way. `n` is `u32` (the original's `srl`). A `long long`
  sum of `(long long)` products isn't it (GCC's own `mult` has no `nop`s,
  54 off).
- `VecLength64` matches, from 18 off. The high words are summed into
  the first's variable and copied to the second's (`h += h2; h2 = h;`,
  which gives the original's `addu $v0, $a2, $v0`; `h2 = h + h2` or
  `h2 += h` come out with the operands the other way), the first carry
  reuses `l`, the third square's low word reuses `l` and its high word
  is a variable of its own, its addition to the high sum is in a
  `do { } while (0)` (tools/sweep.py dowhile), and the two calls are an
  if/else into a result (with two `return`s the branch is the other way).
- `VecLengthSq`: 16 to 9 off with the same high sum (here in a
  `do { } while (0)`), the third square's high word in `h` and its low
  word in a variable of its own; a script compiled 576 such choices of
  variables and `do`s (and 216 more for the carries and the low sum's
  variable), none better. The same search took `VecLengthSqShr` from 16
  to 15 (the same high sum, the third square's low word in `l2`) and
  found nothing for `VecLength`.

## Group 5, wave 7

- `VecSetLength64` from 31 off aligned to 10, written as chunk_67's
  `VecSetLength` (the same code): each value stored once after its
  `if`/`else`, the abs in a local; `ScaleDiv`, the inline it went through,
  is gone. Left: the original's copy of each loaded value (`addu $a1,
  $a0, $zero`), three instructions this has fewer.

## Group 5n

- `VecLength` (17 off): the original copies the high word for the
  lzc (`beqz $a3` with `addu $v1, $a3` in its slot, `mtc2 $v1`), the rest
  of the function on `$a3`. `t = b;` before the `if`, `if ((t = b) !=
  0)`, `t = b = d + e`, a dead `t = 0;` or `t = n;` at the end of the
  `if`, the lzc in a `do { } while (0)` or through an inline function
  taking the value: no copy (17 off each).
- `VecLengthSq` (8 off aligned): `r = s + l3; tl = r;` (the low sum into
  the result first, which a permuter run suggested inside a wrapping
  `do { } while (0)`): 10 aligned. The permuter's best (75 from 270)
  reads `h2` into `tl`, which changes the result.

## Group 2t, wave 4

- `MenuCurveDraw` from 73 off aligned to 2. Each tick loop declares its
  own pointers, one for the tick's line (`q`) and one from the draw mode
  on (`p`), with the copy for the next line's tag (`r`) declared there
  too: the function-wide `q` was global alloc's first (`$a3`) and pushed
  the asm outputs and the lines' temporaries a register down; a block
  local is local alloc's, and the original's `$a0` for the line and `$v1`
  for the draw mode (the global read again) show two variables. Left: the
  original steps the pointer from the copy (`addu $a2, $v1, $zero; addiu
  $v1, $a2, 8`), here from itself (`addiu $v1, $v1, 8`). CSE makes the
  copy the class's head only when it lives past the end of the CSE block
  (cse.c's `make_regs_eqv`, matching_techniques.md's "A loaded value used
  through a copy"); `r` at function scope (its last use in the second
  loop) or with a dead `r = 0;` after the loop gives the original's
  `addiu`, but `r` is then global and takes other registers (27 to 84
  aligned). `p = r + 2`, a new variable for the stepped pointer, the tag
  stored after the line's words: no better.
- `VecLengthSq` (8 aligned), looked at again. Every variable reuse of
  the original's registers (the second low word, the first carry and the
  result in one variable, `$a1`; the first low word, the third and their
  sum in another, `$v1`) keeps the result's copy only with the second
  carry computed into a variable of its own before the copy (`tl = s +
  l; c = tl < s; r = tl;`; after it, CSE substitutes `r`, which lives
  longer, into the compare, and the sum goes straight into `r`). That
  gives every instruction and the order (0 runs out of place) but the
  first high word in `$a1` and the second low word in `$a3`, swapped (9
  aligned); a script over 160 such choices of variables found nothing
  better.
- `MenuCurveDraw` (2 off): `tools/sweep.py` dowhile, swap and split from
  the new form, none better.
- `VecLength` (17 off): the 1EFC shape for its copy (the high sum
  read into `t`, copied into `b`, `t` tested and given to the lzc; or
  `t = b = d + e`): 17 to 19 aligned.

## Group 2u, wave 4

- `MenuCurveDraw` (2 off). Why the copy can't simply be made the head
  (`-dl` dumps, `tools/regprio.py`): each loop's `r` declared just
  outside its loop with a dead `r = 0;` after it (flow deletes the store,
  so `r` stays block-local) makes `r` the head, and every instruction is
  the original's. But `p` is then one pseudo that dies twice, once at the
  copy (its later uses go through `r`) and once at the end, and local
  alloc takes only pseudos that die once (local-alloc.c sets up a
  quantity only for `REG_N_DEATHS == 1`; the `.lreg` dump says "dies in
  2 places"). `p` goes to global alloc, after the locals, and gets `$t0`
  (52 aligned). With the line's pointer a variable of its own (`n = r +
  2;`, so `p` dies once) local alloc ties `r` to `p` at the copy (`p`
  dies there) and the copy disappears (466 built, 14 to 20 aligned
  whatever form the tag's store takes: `*t`, `*(r + 2)`, `r[2]`, before
  or after the global's store). With `r` one variable for both loops
  (global, no dead store) global alloc's copy preference gives it `p`'s
  register, the same (40 to 46). In the original `p` and the line are in
  `$v1` and the copy in `$a2`: as if the copy were global and the two
  pointers one local that dies once. Also no better: `r` read back from
  the global (`r = (u32 *)gPacketNext; p = r + 2;`), `p = r + 2` in place
  of `p += 2`, the step as `gPacketNext += 8` with `p` read back (127
  off).
- The four squared lengths (`VecLength` 17, `VecLength64`
  matching, `VecLengthSq` 8, `VecLengthSqShr` 18 aligned) with other
  forms of `SQR64`, `VecLength64` checked against its old `.s`: the
  `asm` not `volatile` keeps `VecLength64` matching and takes
  `VecLengthSqShr` to 14, but `VecLength` to 19 (`VecLengthSq`
  stays at 8); the outputs swapped (`"=r"(hi), "=r"(lo)`) changes nothing;
  the `mult` in an `asm` of its own and the moves in one or two more (as
  chunk_67's `MULTU67`), 16 to 20. Plain `long long` C (`(long long)v->vx
  * v->vx + ...`) gives `mult` with `mfhi` first and no `nop`s (28
  aligned), so the original isn't GCC's multiply.

## Group 2v, wave 4

- `MenuCurveDraw` (2 off). The copy made global by reusing the
  function-scope `r` (the frame's) in both loops: with `p += 2` (one `p`)
  or `p = r + 2`, 48 aligned (`p` dies twice and goes to global alloc,
  `$a3`); with the first packet's pointer apart from the line's (`p0 =
  gPacketNext; ... r = p0; p = r + 2;`), every instruction the original's
  (`addiu` from the copy) but `p0` in `$a1`, `r` in `$t1` and `p` in `$a2`
  (88). The same split with block-local `r`: 14 aligned.

## Group 2x, wave 4

- `MenuConfigurationShow` from 44 to 43 aligned: a greedy `tools/sweep.py` pass,
  the colour call in `do { } while (0)`.
- `VecLength` from 17 to 11 (aligned and by position): greedy, the
  second carry `e = c < e` in `do { } while (0)`. Left: the first low word
  and the first low sum swapped (`$a1`/`$v0`, the original's `$v0`/`$a1`;
  local alloc ranks the sum first, 8 references to the word's 3) and the
  high word's copy for the lzc. The third square's low word in `a`
  (making it longer-lived) is worse (15), as are `d += b`, the carry
  added in place, or the lzc straight from `b` (all 11).
- `VecLengthSqShr` from 18 to 16 aligned: greedy, `th = h2 + s` in `do { }
  while (0)`.

## Group 2y, wave 4

- `VecLength` from 11 to 2 (aligned and by position). Method: write
  every value into a variable of its own (13), sweep every subset of the
  sums and carries in `do { } while (0)` (256, times a few operand
  orders: 8 off with `hs = h1 + h0`), then sweep every merge of two
  variables that the original's registers put together (`tools/sweep.py
  edits` with a generated spec: 3 off, then `hs = b + h1`: 2). The result
  has one variable per original register except `$v1`'s two (h1, hs):
  `l0` (both squares' low words and the first carry), `c` (the second low
  word and the low sum), `s0` (the first low sum and the second carry),
  `b` (both high words and the high sum). All three `do { } while (0)`
  are needed (12 to 16 off without each). Left: the high word's copy for
  the lzc (`addu $v1, $a3, $zero` in the beqz's delay slot). CSE takes
  `t` for `b` before local alloc whichever way `t` is set (in or before
  the `if`, through an inline function, the asm split as gte_ldlzc and
  gte_stlzc). `OPAQUE(t)` keeps the copy but in `$v0`, the lzc in `$a1`
  (4 off), and after the asm the copy goes again.
- `VecLengthSqShr` from 16 to 14 aligned by the same method (1024 subsets
  and orders, then 64 merges of the best 16): the third square's words in
  the first's variables, `hs += h0` (its high word) in `do { } while (0)`.
  Left: the original's first square in `$t0`/`$t1` with its loads in
  `$t2`, here `$a3`/`$v0` and `$t0`.
- `VecLengthSq` (8 aligned) by the same method: nothing better. The
  merges that put the result in the second low word's variable (as the
  original's `$a1`) lose the result's copy (6 aligned, 12 by position).
- `MenuConfigurationShow` (43): the original's `h` and then `t->m_F4`'s pointer
  in `$s4`, and `s->m_B0`'s in `$s5`. Ours has them swapped (regprio: the
  F4 pointer, 11 refs, ranks below B0's, 12). `t->m_F4[i]--` in `do { }
  while (0)` pushes it past a third pointer into `$s3`, still 43. `-=
  1`, `--x`, the condition as `0 < x` or `>= 1`, and the if/else or its
  arms wrapped: all 43 or 44.

## Group 2z, wave 4

- `VecLength` matches, from 2 off. The high word's copy for the lzc
  (`addu $v1, $a3, $zero` in the beqz's delay slot, `mtc2 $v1`) is a
  register variable, `register u32 t asm("$3") = b;`, reused for `33 -
  z` (the original's `addiu $v1, $zero, 0x21`): CSE can't fold a copy
  into a hard register away. With `t` only the asm's input, CSE makes it
  the class's head and the later `b << (32 - n)` reads `$v1` too (7 off);
  `t = 33 - z` ends its value at the asm. A workaround in that it names
  the register, but no pseudo keeps the copy (Group 2y above).
- `VecLengthSqShr` (14 aligned): the same trick for the first square
  (`register` `l0`/`h0` in `$t0`/`$t1`, the loads through `$t2`) gives
  every register of the first square but sets the high sum before the
  low one and reuses `$t0` for the carry (7 aligned at best over 32
  variable and order choices); not committed.
- `VecSetLength64` / chunk_67's `VecSetLength` (10): a register variable
  in `$a1` for the copied value collides with the call's second argument
  (26 aligned); the loads through a `volatile` cast keep the second
  component's copy (combine won't merge a volatile load) but not the
  first's (10 to 11).

## Group 2ab, wave 4

- `VecLengthSq` from 8 to 4 aligned: the result a register variable in
  `$a1` (`register u32 r asm("$5")`, as `VecLength`'s lzc copy),
  copied right after the low sum (`tl = s + l3; r = tl;`) with the high
  sum after it in `do { } while (0)`, so the copy comes before the carry
  as in the original. Without the register variable the same order is 15
  (the copy is merged away). Left: the first two low words in `$a1`/`$a2`,
  the original's `$v1`/`$a1`. The first carry into `l2`, `c` or `tl`, the
  first sum's operands swapped, and `l` as a register variable in `$v1`
  are all 4 or worse.
- `VecLengthSqShr` (14): the square as an `asm` with a `long long` output
  (`"=r"(p)`, `mflo %0; mfhi %D0`) puts each square in a register pair
  (`$t0`/`$t1`, `$v0`/`$v1`) as the original does. Read through `>> 32`
  the high word costs a `srl $x, $y, 0` and a zero (31 aligned). Through a
  union (`union { unsigned long long ll; struct { u32 lo, hi; } w; }`) it
  costs nothing and the first two squares come out in the original's
  registers, but the sums take new registers (`$t2` for the high sum,
  where the original reuses the second square's `$v1`), 21 aligned, and
  19 at best over 16 merges of the variables (the carry into
  `p1.w.lo`). Statement and operand orders make no difference (48 tried).
  64-bit sums (`s.ll = p0.ll + p1.ll`, GCC's `adddi3`) 21 to 25. Using the
  pair for only some of the squares, with the committed `u32` sums: 18 or
  worse. The committed form stays at 14.
- `VecSetLength64` (10): no copy before the abs from `ABS(v->vx)` on the
  field (CSE merges the loads), the load in a block local copied into
  `x`, or the abs as an inline function: 10 each.
- `MenuConfigurationShow` (43): `t->m_F4[i]` through a pointer (`f4 = &t->m_F4[i]`
  before or after the `sprintf`, or `f4 = t->m_F4` before the loop): 43
  or 44.

## Group 2ac, wave 4

- `VecLength`: the `register u32 t asm("$3")` copy for the lzc stays
  (as `u32 t = b;` CSE folds the copy: 2 off, the `addu $v1, $a3, $zero`
  in the `beqz`'s slot), and so do the three `do { } while (0)`: the
  sums as `hs = b + h1 + (s0 < l0); ... b = hs + b + (c < s0);` are 22 off.
- `VecLengthSq` (4, with the `register u32 r asm("$5")` pin): without
  the pin, 10 aligned (combine merges the copy `r = tl` into the sum).
  Written with the variables reused as the original's registers suggest
  (the third square into the first's `l`/`h`, `h2 = h + h2`), 20; the
  three squares as `unsigned long long` sums, 50.
- `VecLengthSqShr` (14): the components read into locals before the
  squares, 26.
- `VecSetLength64` (10): as chunk_67's `VecSetLength` below, unchanged.

## Group 2ad, wave 4

- `VecSetLength64` from 10 to 4 aligned, as chunk_67's `VecSetLength`
  (the same code; see that write-up): each value read into a variable of
  its own and copied into `x`, the abs back into it, `a` for `vx`, `b` for
  `vy`, `c` read and `a` for the abs for `vz`. Left: `vz`'s copy.
- `VecLengthSq` (4 aligned with the `$a1` pin). Without the pin the
  committed form is 10; a permuter run (`-j1`, about 15 minutes) found the
  doc's earlier "carry before the copy" (`c = tl < s;` before `r = tl;`)
  and nothing better. Natural forms that keep the copy: the result passed
  through an inline (`static inline u32 Clamp68(u32 lo, u32 hi) { if (hi)
  lo = -1; return lo; }`, `return Clamp68(tl, th);`) or, the same thing
  written out, `tl = s + l3; h2 += h; c = tl < s; th = h2 + c; r = tl; if
  (th) r = -1;`: 8 aligned (the carry's compare between the sum and the
  copy keeps combine off it). A 30-minute permuter run on the inline form
  got to 7 only with a junk temporary (`t = l; s = t + l2; ... t = h2; th =
  t + c;`, which puts the copy before the high sum as the original). The
  first two low words' registers (`$a1`/`$a2` for the original's
  `$v1`/`$a1`) stay, pinned or not; 45 variable reuses with the inline,
  none better. The pinned form stays.

## Group 2ad, wave 4 (second PR)

- `VecLengthSqShr` from 14 off aligned to 3. A `-j1` permuter run on the
  committed form suggested the first square's low word in another
  variable (its candidates changed the result, but the idea held). Sweeps
  over which variable takes each value (`tools/sweep.py edits`, generated
  specs: 142, then 165, 696 and 840 choices, each round from the best)
  went 14, 9, 7, 3: the first low word in the result's variable (`r`, the
  original's `$t0`/`$t1`/`$t2` for the first square follow), the second
  and third low words and the first carry in one (`lo`), the second carry
  into the low sum's (`s = c < s`), the high sums in `hs` with the final
  carry added in place, `s = lo + r` and `hs = h0 + h1`. Left: the first
  two low words' registers swapped (`$v0`/`$t0`, the original's
  `$t0`/`$v0`); declaration orders, operand orders and the third low word
  in `r` (95 more), a greedy `tools/sweep.py` pass and a 20-minute `-j1`
  permuter run from the new form: 3 or worse.
- `VecLengthSq` with the same merges (448 choices, the copy before or
  after the carry, unpinned): 7 aligned at best, no copy; the pin stays.
- `MenuCurveDraw` (2 off): a 22-minute `-j1` permuter run from the
  committed form found nothing better than the base.

## Group 2ae, wave 4

- `VecLengthSqShr` matches, from 3 off aligned. A spec over every
  liveness-valid assignment of the low words, sums and carries to
  variables (the high words kept as they were; 1057 variants, `-j1`)
  found it: `l` the first and third low words, `r` the second low word
  and the result, `s` the first low sum and the second carry, `k` the
  first carry, `c` the second low sum (matching_techniques.md, "Every
  valid assignment, not pairwise merges"). A 10-minute `-j1` permuter run
  on the 3-off form, stopped once the sweep matched, found nothing.

## Group 2ae, wave 4 (second PR)

- `VecLengthSq` (4 aligned with the `$a1` pin). The same
  every-assignment spec without the pin: copy before the second carry
  (2299 variants, four statement orders) 8 at best, no copy; the carry
  before the copy (`c = tl < s; r = tl;`, six orders with or without the
  high sum's `do { } while (0)`, 2190) 7, every instruction and the
  order the original's. A `-j1` permuter run on that (13 minutes)
  suggested the second high word in a variable of its own (`SQR64(l2,
  h2, v->vy); hs = h + h2;`, through a junk identity inline): 6, unpinned
  and natural. Left: the first low word in `$a1` and the second in `$a2`
  (the original's `$v1`/`$a1`), and the third in `$a1`. Every assignment
  from there with `h2` free (3104 variants) and a 30-minute `-j1` permuter
  run on the 6 form: nothing better (its "ties" read uninitialised
  temporaries). The original's own grouping (`$v1` the first and third
  low words, the sum and the second carry; `$a1` the second low word, the
  first carry and the result) needs the copy before the carry, and then
  CSE folds the copy (`do { } while (0)` around any one of the four
  statements: 9 to 13). The pinned form stays.
- `VecSetLength64` matches, from 4 off aligned (and chunk_67's
  `VecSetLength`, the same code). First, sweeps of the halving's
  variables: with the halving (`n < 0`) into the function's `r`, `b` and
  `a` (`r = v->vx >> 1; b = v->vy >> 1; a = v->vz >> 1;`, then the
  stores) and vz's abs back into its load's `c` (as vx's and vy's), vz's
  copy stays but vx's goes: 2 aligned (61 by position). vx's load and abs
  in any of `a` to `d` with vz's anywhere (1280 choices over five
  halvings), `lim` computed between vx's load and copy, or any
  declaration order (720): still 2. Then a `-j1` permuter run (about 20
  minutes, stopped once it matched) from that form: the call's result
  through `a` (`a = MathShlDiv(x, sh, n); r = a;`, written `r = a =
  ...`, in each
  else). `a` set in vz's block (as the old form's vz abs did) is what kept
  vx's copy: the abs into `a` there costs vz's copy, the call's result
  doesn't. In vz's else alone it matches too; it is in all three, as the
  three blocks are written alike. Either change alone: 4 and 2. An earlier
  30-minute run from the permuter's old junk candidate (`a = ABS(x); b =
  a;`) gave only wrong-meaning code; declaration orders on the old form
  (792): no better.

## Group 2ae, wave 4 (third PR)

- `MenuCurveDraw` (2 off), other base shapes first: the step through an
  inline (`static inline u32 *Step68(u32 *x) { return x + 2; }`, as `p =
  Step68(p)`, `p = Step68(r)` or `p = Step68(r = p)`) and `p = r + 2`:
  2 each; the tag stored through an inline that also steps (`p =
  Tag68(r)`), 118 aligned; the copy into the line's `q` (set twice, `q =
  p; p += 2;` or `p = q + 2`) or the line through `r` (no `q`), 116.
  A 25-minute `-j1` permuter run from `p = Step68(r)`: nothing better
  than the base.

## Group 2ag, wave 4

- `MenuCurveDraw` (2 off). The copy's placement crossed with the draw
  mode's `ADD_PRIM68` operand and the step's form (`r = p;` before the
  block, before or after the global's store inside it, or after it;
  `ADD_PRIM68` on the global, `p` or `r`; `p += 2`, `p = r + 2`, or the
  global set to `r + 2` and `p` read from it; 32 variants, both loops
  alike): 2 at best, as committed. Flags added to the chunk's
  (`-fmove-all-movables`): none better (`-fno-move-all-movables` 56,
  `-fno-gcse` 12, `-fno-force-mem` 18, the rest unchanged or worse). No
  other matched function draws a tick this way (chunk_69's frames, the
  closest, store no draw mode between the lines).
- `VecLengthSq` (4 aligned with the `$a1` pin). Unpinned, each value in
  the original's register group's variable or a fresh one (the sums,
  both carries, the third square's words, the result: 256), crossed with
  the third component's load as a statement of its own at six places (or
  in the `SQR64`) and the copy before or after the last high sum (3584
  variants): 7 at best, and the load's place changes nothing (the `asm`
  takes the register whatever the load's order). No flag changes it.
- `MenuConfigurationShow` (43). A 35-minute `-j1` permuter run (17,300
  iterations, its score 1135 to 490): the colour call's `do { } while
  (0)` dropped, which is 58 aligned by `tools/try_func.py` (the
  permuter's score weighs differently).

## Group 2ai, wave 4

- `MenuCurveDraw` (2 off): a 90-minute `-j4` permuter run from the
  committed form (63,800 iterations, base score 10): nothing at or below
  the base.
- `func_800993C8` (4 aligned with the `$a1` pin). A 90-minute `-j4`
  permuter run on the unpinned 6-aligned form (`a`, `b`, `c`, `h2`, `hs`,
  `d`; 131,400 iterations, base score 30): its eight candidates below the
  base (3 to 6 aligned by `tools/try_func.py`) all read a variable before
  it is set (a fresh `new_var` for the first low word in the sums or the
  third square's, or `a` copied before the first `SQR64`), so none is
  valid. Its one other idea, the third component read through a copy of
  `v`, is 6 without the uninitialised read. The pinned form stays.
- `MenuConfigurationShow` (43). A 90-minute `-j4` permuter run (88,100
  iterations, its score 1135 to 490): two candidates, 53 and 58 aligned by
  `tools/try_func.py` (the 490 is group 2ag's colour call without its
  `do { } while (0)` again). Nothing kept.

## Group D2

- `VecLengthSq` matches, from 4 aligned (pinned). Two spec sweeps
  (`tools/sweep.py edits`, generated) from the pinned form, the pin and
  both high sums' `do { } while (0)` kept: first which variable takes the
  first carry, the third low word and the third high word, and where the
  copy goes (432 variants; best 2, the carry in the second low word's
  `l2` and the copy right after the low sum), then from that the third
  low word, the low sum and the second carry (1200): the third low word in
  a variable of its own (`l3`) and the second carry back in the first low
  word's `l` match. That is `l` the first low word and the second carry,
  `l2` the second low word and the first carry, as the original's `$v1`
  and `$a1`: earlier sweeps had the carries the other way round. Without
  the `$a1` pin, or without either `do`, it is 2 to 21 off again.

## Group D5

- `MenuCurveDraw` (2 off). The `-dl` dump of the committed form: the
  copy `r = p` (insn 928) keeps `p` (312) as the head, so the step is `p
  = p + 8` and local alloc ties it to `p`. What the original's registers
  need is a copy local alloc refuses to tie although its source dies there
  (`combine_regs` refuses only for a destination that isn't local alloc's
  or already has a quantity), so a global `r`. Tried that way, with the
  stepped pointer a variable of its own: `r` reused for the tick's line
  (two lives) 52 aligned, one `r` across both loops 40, an `r` per loop
  with a dead store after the loop 14; in each the global `r` takes the
  dying `p`'s register by copy preference and the copy goes (466
  instructions), because `p` and the stepped pointer don't share a register
  once the line's references leave `p`.
- A sweep of 336 forms of the draw mode's block, both loops alike (the
  draw mode's pointer `p` or a `d` of its own; `ADD_PRIM68` given the
  global or the pointer; the copy read from the pointer or `gPacketNext`;
  the step from the copy, the pointer, `+= 2` or `gPacketNext += 8` read
  back; the global's store before or after the tag; the tag through `*t`,
  `r[2]` or the line; the `ot` block or a plain `gOt + 1`): seven tie at
  2, the rest 18 or more.
- The copy read back from the global (`r = (u32 *)gPacketNext;`) after
  `ADD_PRIM68(ot, p)`: CSE forwards the store and the global's own store
  is deleted (6 aligned, 466). With a `"memory"` clobber on that
  `ADD_PRIM68` the load stays a load (`lw $a1, gPacketNext`; 114 aligned):
  reload's CSE can't make it a move across the clobber.
- The step as the post-increment of an 8-byte pointer (`r = (u32 *)d++;
  p = (u32 *)d;`), the shape of the matched `Pose::Blend` and
  `Anim::SetPoseListed`'s `move`/`addiu` from the copy: 2, the same code.
  There the stepped pointer is a loop's (global), here a block's.

## Group D5b: `MenuCurveDraw` (still 2 aligned)

Read against GCC 2.95.2's own sources (local-alloc.c, cse.c, sched.c) and the
`-dl` dump of the ticks' loop body (basic block 22, one block per loop body):

- In the original the draw mode's pointer `p` (`$v1`, the 26-reference
  pseudo that wins `$v1` over the links' `asm` outputs, which is why those
  come out `$a1`/`$a0`) dies at the copy, the copy `d` is `$a2`, and the
  line pointer `l` stepped from `d` takes `$v1` again. `combine_regs` refuses
  a tie when the source has no quantity (not local), when the destination
  is not local (`reg_qty == -1`) or already has a quantity, or on a mode or
  class mismatch; with `p` local and dying at the copy, `d` has to be
  global or born earlier.
- `d` function-scope (used in both loops, so global and CSE's class head:
  its first use is before the second loop's block and its last after `p`'s)
  with a separate `l = d + 2` gives the original's RTL exactly (`d = p`
  with `p` dying, `l = d + 8`), 466 instructions, 40 aligned: global alloc
  gives `d` the dying `p`'s register by copy preference, and the copy goes.
  `p += 4` in a `do { } while (0)` (more references) puts `p` back in `$v1`
  and the links' outputs in `$a1`/`$a0` (14 aligned), but `l` then comes out
  `$a2` and `d` again takes `$v1`. 92 `do { } while (0)` combinations of the
  draw mode's statements and 30 of the line's: 14 at best, the copy gone.
- `d = p;` before `gPacketNext = (u8 *)p;` (still function-scope `d`) keeps
  the copy and the step from it (468 instructions, 36 aligned): `p` is then
  still live at the copy. `d` comes out `$t0` (global, after the locals)
  and the copy is scheduled before the link where the original has it
  after. A 30-minute permuter run (`-j3`) from that form: see below.
- A dead `p = 0;` between the copy and the step (CSE then can't fold `d`
  into `p`) steps from the copy too, 27 aligned: `p` dies twice and is
  global (`$t0`), so the links' outputs take `$v1`.
- `ADD_PRIM68` with no outputs (`$4`/`$5` hard-coded) would flush CSE's
  table (cse.c: "A volatile ASM invalidates everything" applies to a bare
  `ASM_OPERANDS` only, not to one with outputs or clobbers), but the copy
  then lands in `$a0` under the hard-coded `sll $4`, wrong code; and the
  step still comes from `p`.
- So what the original's source does is still open: a `d` that is local
  to the block but already has a quantity at the copy (a `CLOBBER` before
  it, as `store_constructor` emits for a structure held in a register?)
  is the one way left that fits every register.

## Group D5c

- `MenuConfigurationShow` (43, unchanged). Besides the registers in the comment,
  the spilled loop invariants have other stack slots. The original puts
  `s + 0x60` at 0x14, `s + 0xB8` at 0x18 and `s + 0xD8` at 0x1C. Ours puts
  them at 0x18, 0x1C and 0x14. The `$s4`/`$s5` pair (the hold `h`, then
  `t->m_F4`, against the `m_B0` pointer) is swapped. Not tried further this
  pass.

## Group D13

`MenuCurveDraw` (2 aligned, unchanged).

- The CLOBBER idea from group D5b: the copy as a one-field struct
  initialised by a constructor (`struct PK68 { u32 *p; }; PK68 d = {p};`,
  then `p = d.p + 2;` or `p += 2;`, the tag through `d.p + 2`, `d.p[2]`
  or a copy `r = d.p`). cc1plus gives the struct a pseudo but emits no
  `CLOBBER`: its `.rtl` has `(set d 0)` then `(set d p)`, and flow deletes
  the dead zero, so local alloc still ties `d` to the dying `p` and the
  copy goes. Each form is 2 (the `d.p[2]` tag 8).
- Each of the six `ADD_PRIM68`s as a plain block (the `_E` statement
  expression, no `do { } while (0)`), every subset (63 variants): 2 each.
  The links' temporaries already take the original's registers here.

`MenuConfigurationShow` from 43 to 33 aligned (X2's sweep lead, checked): the
labels' pointers `s->m_B0[i]` walked by a pointer stepped with the loop,
stepped before the index (`for (i = 0, pb = s->m_B0; i < 2; pb++, i++)`;
`i++, pb++` is 36), and the second arm's layout read through a `const`
one-element alias (`D_800C9290__C[sel[i]]`, the mechanism of #940). Same
length as the original (285); either change alone is 34 or 42.

## Group D18

- `MenuCurveDraw` matches, from 2 aligned, with a workaround: each tick's
  copy and step (`r = p; p += 2;`) as two asm statements, `move %0, %1`
  (`"=r"(r) : "r"(p)`) and `addiu %0, %1, 8` (`"=r"(p) : "r"(r),
  "0"(p)`), the file's `STEP_FROM_COPY68`. The move is not a copy insn,
  so local alloc doesn't tie `r` to the dying `p` and CSE can't make `p`
  the class's head; the step's `"0"` changes `p` in place, so `p` stays
  one pseudo with one death (local) and keeps `$v1`. The move alone with
  `p = r + 2` gives every instruction but `p` dies twice and goes to
  global alloc (`$t0`, 52 aligned); the move with a separate stepped
  pointer (`n = r + 2`) 84 (the links' asm temporaries outrank `p`, 3 refs
  over 1 half against 14 over 16); weighting `p` with `do`s then takes
  `$v1` but the stepped pointer's widened life overlaps `p`'s and it
  gets `$a2` (60). The plain copy with only the step as asm: CSE puts `p`
  back into the asm's input (2). The macro is a statement expression: in
  a `do { } while (0)` it weighs `p`'s references a loop deeper (40 off).


## Group D20c

`MenuConfigurationShow` (33 aligned, unchanged). With the labels' pointer back
to `s->m_B0[i]` (a strength-reduced giv, as the original's `$s5`, set
after the hoisted addresses), the prologue's order of the hoisted
addresses is the original's (`0xB8`, `0xD8`, `0x60`, `0xCC`, then `$fp`,
the counter and `0xB0`), but the stack slots aren't. The `-dL` dump
shows the hoisted addresses are the giv add values loop.c computes in
front of the loop (insns 1085-1094), in pseudos numbered 392 (`0xD8`),
394 (`0x60`) and 400 (`0xB8`), and reload gives the spilled ones slots
in pseudo order: `0xD8` at 0x14, `0x60` at 0x18, `0xB8` at 0x1C. The
original's slots (`0x60`, `0xB8`, `0xD8`) are another pseudo order;
what numbers those pseudos was not found (it isn't their insns' order).
That form is 42 aligned with the first label's `do { } while (0)` and
57 without, where the F4 and B0 pointers (`regprio`: 11 and 12 refs)
then get the original's `$s4`/`$s5`; a greedy sweep from 57 found only
the `do` again. Pinning the hold `h` to `$s4`: 69-70.

## Group D20d

`MenuConfigurationShow` from 33 to 25 aligned. The hoisted addresses are not
loop.c's: `-dG` shows GCSE's PRE inserting them before the loop
(`PRE: end of bb 1, ... copying expression N to reg R`), with the
registers numbered in its expression hash table's bucket order (129
buckets in group D20c's form). Reload then gives the spilled ones stack slots in register
order (docs/matching_techniques.md, "A spill store after a loop guard's
load"). The function's insn count changes the bucket count. Dead
`found++;` steps at the end of the function (0 to 20 of them tried)
give the original's slots (0x60 at 0x14, 0xB8 at 0x18,
0xD8 at 0x1C) with 12-15 of them in this form (25 aligned, 133 buckets) and with
7-10 in group D20c's `s->m_B0[i]` form (35; without its `do`, 48).

Left: the labels' pointer is set before the hoisted addresses and stepped
before the counters, where the original's is a giv (group D20c's form
has that order but other registers: `$s4`/`$s5` swapped, 35); `$s7`'s
`s + 0xC0` is set after the `0xE0` slot's store in the original; and in
the first layout's block the original loads the labels' pointer, the
`m_E8` and the `0x60` slot before the first store (ours stores at once:
the `do { } while (0)` around it, without which it is 50-60).


## Group D20e

`MenuConfigurationShow` from 25 to 2 aligned (5 by position). From group D20c's
`s->m_B0[i]` form (the labels' pointer a giv, 35 with its `do`), with the
pad count re-tuned for each form (`found++;` steps: 9 to 12 in the
committed form):

- the first arm's label store out of its `do { } while (0)` (35 to 48):
  `m_B0`'s pointer loses that weighted reference and ranks below `t->m_F4`'s
  (11 refs over 192 insns against 11 over 182), so the hold and the F4
  pointer take `$s4` and `m_B0`'s `$s5`, as the original; but the arms'
  temporaries move (`j` in `$a3`, `k` in `$a0`);
- `Layout68 *l` declared in each arm (48 to 12): one `l` across both arms
  was one pseudo in `$t3`, the original's has `l + 8` in `$a0` in the first
  arm and `l` in `$t1` in the second (docs/matching_techniques.md, "A
  variable per `switch` case");
- the first arm's inner store out of its `do { } while (0)` (12 to 4), the
  third arm's `s->m_60[j + i * 10]` (one `addu`'s operand order), the
  colour read as `((int *)((u8 *)col + (i << 2)))[0]` (the `addu`'s col
  first), and the first layout also read as a const array (4 to 2: its
  `lui` goes after the loads, as the original's). With every layout read
  const, the asm-named alias went: `gPadLayouts` is declared `Layout68
  *const [1]` itself.

Left: `$s7`'s `s + 0xC0` (the `m_C0` giv's init). Loop.c emits the givs'
inits in its giv list's order, the reverse of the body's (the `m_E0` giv
before `m_C0`'s, then `t->m_F4`'s), and sched1 (backward, ties to the
later insn) puts the `col` load between them; the original has `s + 0xC0`
before the load and the `0xE0` slot's address after it, as if the `m_C0`
init came first. Not moved by: the three loads before the loop in any
order, an `m_E0` pointer taken at the loop's top or before the `m_C0`
store (CSE folds it back into the load), `m_C0` through a pointer, the
`|=` or `&=` written out, or the arms as a `switch` (10-20).

## Group D20f

`MenuConfigurationShow` matches (2 aligned before). The last difference was the
order of the givs' inits before the loop (`-dL`: `giv at 252 reduced`
before `giv at 224`): strength_reduce emits them in its giv list's order,
the body's last giv first, and each address's givs are combined into its
latest replaceable one. The `m_E0` load (insn 252) came after the `m_C0`
store's address (224), and the third arm's `s->m_C0[i]` reused the first
arm's register (a non-replaceable giv), so the `m_E0` init went first and
sched1 put the `col` load between them. A dead copy of the `m_C0` address
in the first arm, `dead = (int)&c0[i];` through a `c0 = s->m_C0` set
before the loop (so GCSE leaves it, and both givs add `c0`), kept by a
`found += dead;` after the loop and deleted by flow, is now the latest
`m_C0` giv but still before the `m_B0` and `sel` givs' last uses: the
`m_C0` init goes before `m_E0`'s, the steps' order unchanged. The pad
re-tuned to eight `found++;` (7 to 9 match). In the third arm instead
(`c0[i]->m_04 &= ~2`) it was 4: `$s7`'s init and step went before `$s5`'s.
The second arm's spot (before `s->m_B0[i]->m_08 = s->m_EC`) also matches.

