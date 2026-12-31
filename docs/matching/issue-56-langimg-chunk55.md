# The game's chunk_55: text, a map and a pulse (#56)

What's here:
- **Text.** A string's width in a font (glyphs, spaces, a code that skips
  three bytes, icons), and characters mapped to the font's symbols
  (`-`, `+`, space and the digits) and back.
- **A text colour.** Chosen from the mode's flags.
- **A map (`Map55`, now font.h's `KeyTable`).** Keys, values and a count: its constructor and
  destructor, its arrays allocated, an entry set or cleared.
- **Small helpers.** A pair's value looked up in a table, a sprite's two
  fields, a counter, and a value pulsed up and down by 32.

One file, `src/langimg/chunk_55.cpp`, 0x8007F294-0x80081270.

20 functions: 13 match, 5 are parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals from `Font::s_flags` on.

## Notes

- **`char` is unsigned** (the techniques doc has it). Written with
  `char`, the mappings cut the argument with `andi 0xFF`; the original
  sign-extends it, so they take an `s8`.
- **An `if` chain.** The mappings test each character in turn, as an
  `if`/`else if` chain.
- **The table in a local.** `Font::KernPair` looks for a pair in a table
  of 4-byte entries. With the table read through `t->m_18[i]`, GCC's
  three walking pointers came out in other registers. With the table in
  a local first (`Pair55 *e = t->m_18;`), it matched; the permuter found
  it.
- **A loop GCC doesn't see.** `Font::TextWidth`'s original enters its loop
  at the test at the bottom, re-materializes its constants on each pass,
  and doesn't duplicate the test before the loop. Those are signs of a
  loop GCC's loop optimizer didn't recognize. A `goto` loop gives that
  shape; the function's start and its registers still differ. Parked.
- **An empty case kept.** `Font::DrawText` tests the value `0x1000`
  before the case it acts on, though the `0x1000` case does nothing: the
  switch is on an unsigned value with a third empty case (see "Group C
  near-misses" for what finished it).

## Group C, continued

- `Font::LineWidthKerned` (a string's width with its kerning, up to the end of
  its line) is written and parked, 92 off. Its loop keeps -1, -4, 0xFFFF
  and the glyphs' base in saved registers: the chunk is now built with
  `-fmove-all-movables`, which took it from 169 to 92 off (every matched
  function still matches, the parked `Font::TextWidth` unchanged). Left: the
  space's glyph addressed through the hoisted base where the original
  indexes the font, the previous character in another register, and the
  width added through a copy. The previous character declared `u8` saved
  the zero-extension before chunk_55's `Font::KernPair` (which takes `u8`s).

## The functions

| Function | State | Notes |
|---|---|---|
| `DrawStaticInit` | matches | a counter |
| `Font::SetKerning` | matches | a sprite's two fields |
| `Font::KernPair` | matches | a pair's value |
| `Font::LineWidthKerned` | matches | a string's width with its kerning (group 4, wave 4n) |
| `Font::TextSizeKerned` | matches | a text's size, every line (wave 4m: the spacing's test negated; wave 4n: a walked copy of the string in place of `OPAQUE`) |
| `Font::DrawKerned` | matches (group D31b) | a text drawn with kerning, aligned: the last link's temporaries past a `$v0` held by a register variable |
| `Font::Draw` | matches (group D29b) | a text drawn, a sprite each glyph: the goto loop's body weighted by `do { } while (0)`s |
| `Font::TextWidth` | parked | a string's width: see above |
| `FontToSymbol`, `FontFromSymbol` | match | characters to the font's symbols and back |
| `FontBlinkUpdate` | matches | a value pulsed |
| `Font::DrawEditing` | matches | a text in fixed width with a character being edited |
| `Font::DrawText` | matches | four values cleared, then `Font::DrawKerned` in mode 0 (its arguments passed through) |
| `FontSetColour` | matches | the colour (a workaround: two `do`s) |
| `KeyTable::KeyTable`, `KeyTable::~KeyTable`, `KeyTable::Free` | match | the map's constructor and destructor |
| `KeyTable::Alloc` | matches | the map's arrays |
| `KeyTable::Add`, `KeyTable::RemoveAt` | match | an entry set, cleared |

## Group C near-misses

- `Font::DrawText` matches. Its result was in `$a0` where the original
  has `$t0` (3 off): chunk_22 calls it with four arguments (`font`, the
  text, x and y), and it passes them straight to `Font::DrawKerned`, so they
  stay live in `$a0`-`$a3` until that call and the result goes to `$t0`.
  Both functions now take `(void *font, void *t, int x, int y)` (the
  callee's asm reads all four).

## The `$fp` pass

Two of the functions with nine saved registers, both parked:
- `Font::TextSizeKerned` is `Font::LineWidthKerned` for every line (the widest line's
  width and the height packed in a word, the first line's width apart).
  Written as that one, it has the original's shape once the kerning table
  is read through a pointer set where it's used (`s8 *kt = (s8 *)f->m_18`,
  hoisted as the original's base at 0x10) and the space's glyph indexed
  from the font (`((u8 *)f)[(c - f->m_02) * 4 + 0x1A]`). Left, as in
  `Font::LineWidthKerned`: the previous character in `$a1` where the original
  keeps it in `$t0`, which moves the constants and the spacing along
  (88 off).
- `Font::Draw` draws a text, a sprite a glyph (codes 1 and 2 for a
  colour and an icon, Font::s_flags's flags for its alignment), and gives
  back its box. As `Font::TextWidth`, the loop isn't one to GCC in the
  original (nothing hoisted under `-fmove-all-movables`): a `goto` gives
  that. Left: the original's frame of 0x48 (the last glyph and the
  height's word spilled and reloaded through `$s7`), the string copied to
  `$s1` only past the font's test, and the loop's values in other
  temporaries (209 off).

## Fifth wave, group 4

- `FontSetColour` (5 off): with the constant put in `c` first (`c =
  0x66000000; c = (f << 16) | ((f << 8) | c) | f;`) every instruction is the
  original's, in its order: in one expression GCC ors the constant into
  `f << 16` first. But `f` and `c` then take `$a0` and `$a1` where the
  original has `$a1` and `$v1` (23 off), with `int` or `unsigned` types and
  any declaration order. Left parked at 5 with a note.

## Seventh wave, group 4

- `Font::DrawKerned` (a text drawn with kerning: aligned first by
  `Font::TextSizeKerned`'s measure and Font::s_flags's flags, each line again by
  `Font::LineWidthKerned`'s width at a newline, a sprite per glyph and a space's
  glyph when the font has one; its box to Font::s_box and
  returned) written from m2c's draft and parked at 351 off, the
  instructions in the original's order but for the saved registers. What
  shaped it: the cases in the order `'\n'`, `'\t'`, `' '`, default (the
  original falls from its last test into the newline's code); the two
  switches on `flags & 0xF` cast to `u32` (tests of 1, 0 and 2 with no
  `slti`, 41 fewer differing); the spacing chosen with an `if`/`else` (a
  ternary laid the blocks out the other way round); the kerning table as
  a local (`s8 *kt = (s8 *)f->m_18;`, its address then hoisted out of the
  loop, as the original's stack slot 0x54); `prev` a `u8` (no `andi`
  before `Font::KernPair`); the ordering table read into `ot` before the
  spacing and `ot + 1` written at each `ADD_PRIM55`, so its `+ 1` is
  computed once before the loop as in the original. Left: the original
  puts that `ot + 1` on the stack (slot 0x58, three more loads) and gives
  the line's width `$fp`; here the reverse, and the position, the string,
  `y` and the colour come out in other saved registers.

- `Font::DrawEditing` (a text in the font's fixed width, the width of its `W`,
  each glyph centred in its cell, aligned by the flags; the n-th character
  is being edited: the choice in `*a` written into the text, blinking with
  flag 0x8000; called by chunk_03's name entry) written from m2c's draft
  and parked at 27 off, the loop's code (two sprites' colours, the
  kerning) the original's. What it took: the colour from the flags in an
  inline storing `p[1]` in each case (the original's stores are cross-
  jumped, not one), its codes through `K55(0x64000000)` (an inline
  returning its argument: the constant ored into `g << 8` as in the
  original and still hoisted into `$s6`); the ordering table's entry
  through an inline written `len > z ? z : len - 1` (319 to 66); the
  stack slots in the original's order by declaring the spilled values
  first (the saved colour, `y`, the cell width, the palette); the
  half-width shift as a ternary; the last entry's index in a local (`z =
  OT_Z55(1);`, 65 to 27, found by the permuter). Left: the original
  copies the flags into `$a3` for the 0x300 test and keeps the half
  width in `$v1`, loads the cell width into `$a2`, and at the end has the
  entry's 1 in `$a0` and its index scaled in each arm. The same `K55` makes `FontSetColour` worse
  (42 off), as nothing there is hoisted.

## Wave 6, group 4j

- `Font::TextWidth`: the shape is the original's but for the first
  instruction (61 off, all from the shift): `if (!s) return 0; if (!*s)
  return 0;` as two statements gives the original's return block between
  the tests, and the glyphs' address in a local (`gl = f->m_18;`, taken
  after `last`) its place. Left: the original copies `s` to `$a2` at the
  start and keeps `w` in `$a1`, `first` in `$a3` and the spacing in
  `$t0` (ours: `s` in `$a1`, `w` in `$a2`, the other two swapped). A
  second pointer (`u8 *s = str;`) is coalesced; two permuter runs (250
  to 210) found nothing but noise.
- `FontSetColour` (5 off): `c = (f << 16) | ((f << 8) | (c =
  0x66000000)) | f;` (the permuter's) gives the original's instruction
  order in the grey case, the constant in `c`'s register; ours has `f`
  and `c` in `$a0`/`$a1` against the original's `$a1`/`$v1` (23 off).
  With `0x66000000` written in place GCC computes `(f << 16) | K` first;
  a local for it, separate statements, other parenthesisings or types
  don't change that.
- `Font::DrawEditing` (27 off): the x alignment as `int d = w; if (flags &
  0x10) d = w >> 1; cx -= d;` (the same shape as the y one) gives the
  original's instructions there (`sra $v1, $a1, 16`, `subu` in the slot,
  `sra $v1, $a1, 17`); only the flags' copy into `$a3` for the 0x300 test
  is then missing, which shifts the rest (484 off counted), so it isn't
  kept. Reading `Font::s_flags` again for any of the four tests, or `flags`
  unsigned or short, doesn't give the copy.
- `gVrmTable` declared small (`[1]`) moves `Font::TextWidth`'s icon index
  before the table's address, which the original doesn't do (the count
  drops by luck); not kept.

## Wave 4, group 4k: copies into a second register

- `Font::DrawEditing` (27 to 16 off): the flags' copy into `$a3` comes from
  assigning `flags` a second time from the same global, at the 0x300 test:
  `if ((flags = Font::s_flags) & 0x300)`. CSE turns the second read into a
  copy from the first load's register, so the 0x300 test reads the copy
  and the 0x100 test inside it the first load's register, as in the
  original. With the x alignment as `int d = w; if (flags & 0x10) d = w >>
  1; cx -= d;` (wave 6's form, which only fit once the copy was there) and
  `h` declared before `flags` (the half height and the copy in `$a2` and
  `$a3`), the start matches. Left: the cell width's load (`$a2` in the
  original) and the last ordering table entry. Written `z = 1; if
  (gOtBuffer->m_04 <= z) z = gOtBuffer->m_04 - 1;`, the end has the
  original's instructions (the 1 in a register, compared and scaled) but
  `z` and the length in each other's registers (17 off), not kept.
- `Font::TextWidth` (61 off, unchanged): GCC 2.91's `global.c` explains the
  copy (techniques doc, "A parameter copied out of its register at
  entry"), but no source gave it. A second pointer copied from the
  parameter, with the tests on either one and the loop on the other, in
  any order; the loop in a `static inline` called with `(f, s)`; `w`'s
  type, declaration order or first assignment moved; `f` reused for the
  icon: all coalesce, and `w` still skips `$a1` because the parameter
  prefers it. The parameter declared `int w` and reused as the width
  (`u8 *s = (u8 *)w;`) does give the copy and the width in `$a1`, but
  then the tests read `$a1` (CSE keeps the parameter as the
  equivalence's register), so it isn't the original either. With a real
  `while` loop `first` and the spacing take the original's `$a3` and
  `$t0`, but the loop's constants are hoisted.

## Group 4, wave 4l

- `Font::TextWidth` matches (from 61 off). The string copied and passed
  through an empty asm that reads and writes it (`u8 *s = str;
  OPAQUE(s);`, `__asm__("" : "+r"(x))`) gives the original's copy out
  of `$a1` at the entry, the width in `$a1` (9 off); the glyph's width
  added in a `do { } while (0)` puts `first` and the spacing in `$a3` and
  `$t0` (1), and the offset scaled in a local and added to a byte pointer
  (`int o = (c - first) * 4; ... (u8 *)gl + o`) the last `addu`'s
  operands in the original's order.
- `Font::DrawEditing` from 16 to 13 off. The cell width read through the
  loop's glyph pointer, one `g` for the whole function (`g =
  &f->m_18['W' - f->m_02]; wd = g->m_02;`, the loop's two block-local
  `g`s gone), gives its load's `$a2` and the `addu`'s operand order.
  Left: the last ordering table entry's 1 and length (the original's
  `$a0` and `$v1`, ours the other way in every form of the clamp tried:
  statement orders, a local for the length, `do { } while (0)`s), and the
  link registers that follow. A permuter run found only a `1` set on one
  path.


## Group 4, wave 4m

- `Font::TextSizeKerned` matches (from 88 off, 37 aligned). `OPAQUE(s);` at the
  entry (match.h): the string is then no longer an equivalent of `$a1`,
  so the previous character, which wanted `$a1` for the kerning call, gets
  the original's `$t0` and the constants and the spacing follow (to 43
  off, 3 aligned; found by inserting `OPAQUE(v)` after each statement for
  each variable). The last 3: the glyph's spacing written
  `!(Font::s_spacing != -1) ? f->m_04 : Font::s_spacing` (a permuter find). With
  `Font::s_spacing != -1 ? Font::s_spacing : f->m_04`, or `== -1` with the arms the
  other way round, the branch's slot stays a `nop` and the `f->m_04` arm
  ends in a jump over the other; negated, reorg fills the branch's slot
  with the other arm's add and drops the jump, as the original.
- `Font::LineWidthKerned` with the same two changes: 30 to 19 aligned (prev still
  in `$a2`, the original's `$a3`).
- `Font::DrawEditing` (13 off): `z = 1; if (!(gOtBuffer->m_04 > z)) z =
  gOtBuffer->m_04 - 1;` gives the original's shape for the last entry
  (the `1` and the result one register, its shift in the branch's slot)
  but 14 off: `z` (5 references) gets `$v1` before the length (3) in
  global alloc, the original the other way; no placement of `OPAQUE` in
  the tail, local for the length, or order of the two moved it.

## Group 4, wave 4n

- `Font::LineWidthKerned` matches (from 30 aligned). With wave 4m's two changes
  and the previous character declared before the width, three more: the
  `'\n'` case first in the switch (in the original the decision tree
  falls into it, a `bne` to the default); the space's glyph width read
  from the font as a `u8` (`u8 g = ((u8 *)f)[(c - f->m_02) * 4 +
  0x1A];`): with an `int` it's added straight into `w`, with a `u8` the
  sum is made in `$v0` and copied, as the original; and that case's
  spacing as `Font::TextSizeKerned`'s, `Font::s_spacing == -1 ? f->m_04 :
  Font::s_spacing`.
- `OPAQUE(s)` gone from both: a pointer walked in place of the parameter
  (`u8 *p = s; while ((c = *p++) != 0)`) does what it did (the string no
  longer kept in `$a1`).

## Group 4, wave 4o (tries, nothing kept)

- `Font::TextWidth`'s `OPAQUE(s)` stays. Without it, 14 aligned. The
  string tested as the parameter and walked from a copy set after the
  tests (before `w = 0`, or before the `goto`), or the second test on
  the parameter, all give that same code: the copy is coalesced with
  the parameter.

## Group 4, wave 5

- `Font::Draw` from 209 off (157 aligned) to 90 (74), the original's
  0x48 frame now, its last glyph and height's word spilled through `$s7`.
  Each change checked against the dumps:
  - the string copied into a local after the font's test (`s = str;`):
    the parameter's pseudo then stays in `$a1` and the copy is the
    original's `addu $s1, $a1, $zero` past the `beqz` (157 to 147);
  - the height's correction through a local (`int d = (flags & 0x100) ?
    h >> 1 : h; y -= d;`): one `subu` after the arms, as the original's
    (137);
  - the icon's four corner bytes read into locals before `p[3]`, and
    `x += w + 1` (`w` keeps its `+ 1`; the original's `addiu $v0, $s2, 1;
    addu $s2, $v0, $a2`): four values live at once take `$t0`, so the
    packet moves to `$t1`, the table to `$t3` and the colour to `$t4`, as
    in the original (137 to 83);
  - the spacing set from the font first and overridden after the palette
    (`sp = f->m_04; ... if (Font::s_spacing != -1) sp = Font::s_spacing;`): with the
    loop's values' priorities as the original's, the last glyph and the
    height's word are left without registers (83 to 78);
  - the glyph table's address set after the height's word (it then takes
    `$fp` and the height's word is spilled, 77), the glyph's word an
    `int` (`sra`, not `srl`) and the end's mode bits or'd first (74).
- Left: the two spill slots swapped (the declaration order changes
  nothing), `x0` and the space's width swap `$t9` and `$s0`, the spacing's
  two loads (the original loads `Font::s_spacing` into `$a1` early and the
  font's into `$a0`, copied to `$t6` in the delay slot; with both in
  locals it's 83 to 88), code 1's colour built in `$t4` with `s += 3` in
  the jump's delay slot, and the `0xE1000200` constants loaded before the
  halfwords.

## Group 4t, wave 4

- `Font::Draw` from 90 off (74 aligned) to 74 (70):
  - the spill slots: `-dg` says which of the two was spilled by global
    alloc and which by reload. Global alloc's leftovers get their slots
    first (at reload's start), the pseudo that held `$s7` and lost it to a
    reload register gets the next one. In the original the last glyph is
    at 0x10 and the height's word at 0x18, so the height's word is the one
    that had `$s7`: it has to come first of the three (height's word,
    glyph table, last glyph) in global alloc's order. Their priorities
    differ only by live length (two references each), so the order they're
    set in decides it: the last glyph first, the glyph table, the colour,
    then the height's word (73);
  - the spacing's two loads: `e = Font::s_spacing;` and `fs = f->m_04;` each in
    a local, then `sp = fs; if (e != -1) sp = e;` (the ternary gives the
    same): the original's `addu $t6, $a0` in the delay slot and `addu $t6,
    $a1` after it (70).
- Tried: `space` sharing `flags`'s variable (it does take `$s0` then, but
  `flags` loses its own priority, 100 aligned); `x0 = x` before the test
  instead of in both arms (73); code 1's colour as `0x64000000 | ...`, as
  two statements or through a local (77-79 on top of the split below).
  `sweep.py greedy` found `ot = gOt; ot += 1;` (the original's `$t3`
  for the load; 77 alone, the packet table then swaps with the icon's
  pointer) and three `do { } while (0)`s, 60 aligned together; not kept.
- Left: `x0` and the space's width swap `$t9` and `$s0`: `x0` gets `$s0`
  in global alloc's first pass (a register already used, `flags`'s, before
  the free `$t8`/`$t9`), the loop's local registers, code 1's colour and
  the `0xE1000200` constants.
- `Font::Draw` (70 aligned), the register order worked out but not
  reached: the original's `$t4`-`$t9` and `$s0` say global alloc took the
  colour, first glyph, spacing and `y << 16` (`$t4`-`$t7`), then the
  space's width (`$s0`, already used by the flags and numbered before
  `$t8`), then the palette (`$t8`) and `x0` (`$t9`). Ours ranks the
  space's width (661) above the first glyph (650) and far above `y << 16`
  (259), the palette (275) and `x0` (548). A `do { } while (0)` around the
  loop's body (and one around its test, to keep the string above `x`)
  gives the first four the original's registers (the loop's references
  weighted), but the space's width gains nothing, stays under the
  palette, and the `do` moves the space and code 1 branches ahead of the
  glyph's (67 aligned, out of place). Setting the palette earlier, to
  lengthen it, moves its branch (76-83). The loop as a `while` is 197.
- `FontSetColour` (4 aligned): seven ways of writing the colour (locals
  for `f << 16` and `(f << 8) | 0x66000000`, `|=` chains, the constant in
  `c` first, `f` copied to an int) give either the current 5 off or the
  comment's 23 (the constant in `c`: right instructions, `f` and `c` in
  `$a0`/`$a1`).

## Group 4u (tries, nothing kept)

- `FontSetColour` (4 aligned): the grey colour through an inline taking
  `f` and the constant (as `int` or `u8`, the constant as an argument or
  set in `c` first), a block-local for the constant, a new variable for
  the second flags byte: the inline forms reassociate as before (7), the
  constant in `c` keeps the original's instructions with `f` and `c` in
  the wrong registers (23). `tools/regprio.py --local` shows why: the
  grey block's `f << 16` is a local pseudo and takes `$v1` (the original
  `$a0`), so `f` (allocated first) can't have it. The original's constant
  seems to be a block-local pseudo of its own that local alloc gave `$v1`
  and `c` then shared; every way of writing it as a separate local is
  folded into the `or` chain.
- `Font::Draw` (70 aligned): the `do { } while (0)` around the body and
  test (67 aligned, 95 off by position) with the space's width set later
  (`space = f->m_06 + sp;` 83, or its two statements after the spacing:
  65 aligned but 119 off by position), its sets or its use in a `do`, `y
  << 16` or the palette in a `do`: none gives the space's width the rank
  between `y << 16` and the palette.
- `Font::DrawEditing` (12 aligned): the last entry's `z = 1;` set earlier
  (at the block's top, before the flags' `m_16` updates, between the
  packet's stores), to lengthen it below the length's priority as a
  loop counter's start is: 14 aligned whatever the place. `z`'s live
  length stays 6 (`tools/regprio.py`), as if the constant set is placed
  at its use whatever the source.

## Group 4w (tries, nothing kept)

- `FontSetColour` (4 aligned). The original's grey block is `A | (B |
  K)` (`f << 16` in `$a0`, `f << 8` and `B | K` in `$v0`, the constant
  in `$v1`, loaded first), so at local alloc `$v1` was held by the
  constant, live across `f << 16`'s birth, which then took `$a0` and
  pushed `f` to `$a1`. Tried:
  - all 120 `|` trees of the four terms, with the constant written or
    put in `c` first (240 variants): 3 aligned at best (`A | K` or `B |
    K` built first, never `B | K` after `A`);
  - two statements through `c` (`c = (f << 8) | 0x66000000; c = (f <<
    16) | c | f;` and 71 more): 2-4 aligned, the partial sum stays in
    `c`'s `$v1` where the original's goes to a local `$v0`;
  - the constant in a block-local (`int k = 0x66000000;`, set before or
    after the byte's read, on the same line as the sum, through a comma):
    42 off, 7 aligned. The `or`s are then the original's and `f`/`c` are
    in `$a1`/`$v1`, but `k` takes `$a0` and `f << 16` `$v1`. The `-dl`
    dump gives `k` (a user variable set once to a constant, so with a
    `REG_EQUIV` note) a live length of 8 where its insns span 4, as if
    doubled, so local alloc ranks it last. A second set of `k` (`k = 0;`
    first: deleted as dead) or `k` shared with the other branch's mask (a
    global pseudo then, 17 aligned) doesn't help. Lead: a way to have
    the constant in a pseudo without a `REG_EQUIV` note.

## Group 4x

- `FontSetColour` matches (4 aligned to 0). With the constant in a local
  `k`, the instructions were already the original's but k took `$a0`. In
  this GCC a block with three local quantities isn't qsorted: a hand sort
  compares quantities 0, 1 and 2 by number, and it can't give the
  original's order (`f << 8`, then k, then `f << 16`). The second byte in
  a block-local `u8 g` makes four quantities, so the block is qsorted.
  k's set two `do { } while (0)` deep (a workaround) then ranks k
  between the two shifts. The doubled live length in 4w's dump is
  `update_equiv_regs`' `REG_LIVE_LENGTH *= 2`, which local alloc doesn't use
  (it ranks by the quantities' own birth and death), so the `REG_EQUIV`
  note wasn't the cause. See docs/matching_techniques.md, "Local alloc's
  sort of three".

## Group 4y (tries, nothing kept)

- The sort of three checked on the range's register-only near misses
  (chunk_46's `BikeSound::Update`, chunk_47's `TrackSection::Walk`, chunk_48's
  `TrackSections::WalkToNext` and `TrafficCar::Update`, chunk_49b's `CanimMove::Update`,
  chunk_53's `Model::DrawCells`, this chunk's `Font::DrawEditing`, chunk_56's
  `Display::PlaceProgressGauge`, `RacePanel::SetLapTimes` and `RacePanel::SetLapTime`): none of them
  differs in a block with two or three local quantities. The differences
  are in global alloc (saved registers, or values spanning a branch), in
  scheduling (`Model::DrawCells`), or in blocks of four or more locals
  (`Display::PlaceProgressGauge`'s first rectangle, `TrafficCar::Update`'s rotations), so
  the finding helped none of them.
- `Font::DrawEditing` (12 aligned): the last entry's index written in place,
  `z = 1; if (gOtBuffer->m_04 <= z) { z = gOtBuffer->m_04 - 1; }`, gives
  the original's single 1 (compared from its register, shifted in place
  after the label) where `OT_Z55(1)` loads 1 twice; but `z` (priority
  16667, 5 refs) then takes `$v1` before the length (6000), which the
  original has the other way round (`$a0` and `$v1`), and the entry's
  registers after it follow (14 aligned). Through a local length, with
  `do { } while (0)` around the compare, the second set or the first,
  `z` copied from a block-local: the same. A lead, if the length can
  outrank `z`.
- `FontSetColour`'s two `do { } while (0)` around `k`'s set: natural
  forms of the grey block with `g` (`int k = 0x66000000;` plain, through
  `K55`, `k = 0x66; k <<= 24;`, `g << 8` in a local before or after `k`,
  `k |= g << 8;`, the constant through `c`) are 13-23 aligned; none
  replaces them.

## Group 4z (greedy sweeps, aligned ranking)

- `Font::DrawKerned` from 169 to 117 aligned (342 off): four `do`s, `cx = x;
  cx += ...` split, the end's store after its link (the link's asm reads
  `p`, not `gPacketNext`), `p += 5` after `adv`.
- `Font::Draw` from 70 to 54 aligned (141 off by position, from 74):
  seven `do`s, `ot = gOt; ot += 1;`, `b0` after `t0`, `r[0]` last.
- `Font::DrawEditing` from 12 to 7 aligned (7 off), with a workaround. In
  wave 4m's in-place form (`z = 1; if (!(len > z)) z = len - 1;`) z had a
  preference for `$v1` (the shift's temporary, local-allocated first),
  and `find_reg` skips registers a conflicting pseudo prefers, so the
  length took `$a0` even when it outranked z. Shifting z in place (`z <<=
  2;` and the entry's address as bytes) drops the preference (z then 7
  references, 20000); two empty `__asm__("" : "+r"(len))` in the else arm
  give the length 7 too, and declared before z it wins the tie (lower
  pseudo) and takes `$v1`. One asm (16667) isn't enough; no natural extra
  reference found. Left: the last link's three local temporaries
  (`$a0`/`$v1`/`$a1` where the original has `$a2`/`$a1`/`$v1`).

## Group 4aa (hand edits on the swept source)

- `Font::Draw` to 60 off, 57 aligned (141 off, 54 aligned, 226
  built for 225): the `do` around the glyph's width dropped. In a block
  of its own it kept the spilled height's reload (`lw $s7`) after the
  width's `andi`, one nop more, and every later instruction read as
  wrong by position. The size stored `r[0]` first and the icon's bottom
  byte read before its top took 3 more. Left: x0, the space's width, ys
  and first in a rotation of `$t5`/`$t7`/`$t9`/`$s0` (global alloc's
  order: the original allocates first, the space and x0 later; the `do`
  around `space += sp` gives the space more weight), the image block's
  `p[3]` store and the 0xE1000200 constants scheduled after the
  halfwords (as `p[1]` before `p[0]`, or the word in a local: no better).
- `Font::DrawEditing` (7 aligned): no change. The last link's temporaries:
  local alloc has the block's six quantities qsorted (no sort-of-three
  issue), with `_l`/`_p` first after the sum (20000 each) and the end's
  copy (`gPacketNext` read for `+= 2`, 3333) last. The original's
  `$a2`/`$a1`/`$v1` needs the copy placed first and `$a0` busy at the
  asm, and `z` (`$a0`) is a global pseudo, so the widened lives can't
  see it. The macro's `p` given as the block's `p`, as a local `q`, the
  sum through `ot`, and `gPacketNext = p + 2`: all worse. For the len
  workaround: `z = len; z--`, `--len`, `len + -1`, a reread of
  `gOtBuffer->m_04`, `do`s around the arm or its test, and the shift
  as a temporary all give 14 (the asms' 7 references are needed).
- `Font::DrawKerned` (117): the `do`s one at a time, none better. Its
  difference is which values are spilled (the original keeps two zeroed
  counters in `$s6` and `$fp`, ours on the stack at 0x30 and 0x4C).

## Group 4ab

- `Font::Draw` (57 aligned): nothing committed. The original's
  registers give global alloc's order for the loop's values: `col`
  `$t4`, `first` `$t5`, `sp` `$t6`, `ys` `$t7`, `space` `$s0`, `pal`
  `$t8`, `x0` `$t9` (this port's order after `$t7` is `$s0`, then
  `$t8`, `$t9`: ours gives `x0` `$s0` with `$t8` free). Without the
  `do` around `space += sp` (59 aligned) ours takes `col`, `sp`,
  `space`, `first`, `x0`, `pal`, `ys`. The loop is a `goto` one, so its
  references aren't weighted; by the priority formula `first` needs a
  fifth reference, `ys` a fourth, and `x0` must fall below `pal`, which
  its two sets and two uses don't allow at its live length. So the
  original's live lengths differ (where `first`, `ys` and `x0` are set),
  not only the references.

## Group 3ag (permuter)

`Font::DrawEditing` (7 aligned): the parser can't read the two empty asms
on `len`, so the base was made from a scratch copy with them in a macro
(`#define TOUCH55(x) __asm__("" : "+r"(x))`, which compile.sh defines
again). 30 min (`-j1`), 12.5k iterations, nothing beat the base (score
40).

## Group 1al

`Font::DrawKerned` (117 aligned) and `Font::DrawEditing` (7) share runs of 30,
17 and 12 opcodes (the kerning step, the prologue). F948's differences
there are all registers (the line's width in `$fp`, the position and the
string one register off), not code; 806D4's kerning read (`u8` table, an
`(s8)` cast, no `do`) in F948 gives 148 aligned. Nothing changed.

## Group D4b

`Font::DrawEditing` matches (7 aligned before). Two changes, both needed:

- `ADD_PRIM55` is a plain `{ }` block, not a `do { } while (0)`. GCC
  counts the `do` as a loop and weighs the references inside it: the
  link's two asm temporaries had 3 weighted references (priority 30000),
  so local alloc placed them before the packet's reload after the asm
  and they took `$a0`/`$v1`. As a block they have one reference each,
  are allocated last and fall to `$a1`/`$a2` as in the original. With
  that alone, 4 aligned.
- The last link's entry indexed as a pointer, `ADD_PRIM55(gOt + z,
  gPacketNext)`, not shifted in place into a byte offset (`z <<= 2;
  (u8 *)gOt + z`): the shift is then a pseudo of its own, and z, the
  length and the 1 take the original's registers without the two empty
  asms on `len` the parked C needed (11 aligned with neither change, 14
  with only this one).

The block form changes the other two users' parked C: `Font::Draw` 57 to
46 aligned, `Font::DrawKerned` 117 to 134 (its sweep's `do`s were tuned
around the old macro).

## Group 5ag (long permuter runs)

- `Font::DrawEditing` (then 7 aligned, run on the parked C before group
  D4b matched it): the macro-wrapped base of group 3ag, 90
  minutes at `-j4` (45 default weights, 52.9k iterations; 45 with the
  junk passes off and reordering raised, `--keep-prob 0.4`, 65.6k):
  nothing tied or better (base score 40).

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`Font::Draw`: 46 to 29 aligned. The icon width's `do` dropped (34; with `ADD_PRIM55` a block it no longer helps), and the closing packet's colour word stored before its tag (`p[1] = ...; p[0] = 0x01000000;`, 29): the original builds `0xE1000200` before the tag's `0x01000000`. The icon's own packet the same way puts its order right too but costs one register (30). Left: the x0/space/ys rotation.

`Font::DrawKerned`: 134 to 122 aligned, the spacing's and the glyph position's `do`s dropped and the first closing packet stored colour word first, as in `Font::Draw` (the second closing packet that way is worse, 127).

## Group D9b

`Font::Draw`: 29 to 20 aligned (20 off, 225 built).

- Code 1's colour. The original loads `0x64000000` into `col`'s own
  register (`lui $t4`) and ors the shifted bytes into it. As `col = (v >>
  8) | 0x64000000;` the constant goes in a temporary. Written `col =
  0x64000000; col |= v >> 8;` inside the existing `do { } while (0)` it is
  the original's (29 to 27; without the `do`, 31).
- The icon's closing packet. The original builds `0xE1000200` (in `$a0`)
  before the tag's `0x01000000`, and ors it into the masked tpage's
  register. With both in locals, in a `do { } while (0)`: `u32 t_ =
  0xE1000200; u32 u_ = m->m_06 & 0x19F; p[0] = 0x01000000; p[1] = u_ |
  t_;` (27 to 20). With the block plain it's 28, and with `t_ |= ...` 22.

Left: the x0/first/space/ys rotation (15 instructions) and, in the
closing packet after the loop, `Font::s_mode` and the tpage in each other's
registers (5). The same locals there change nothing. Moving `x0 = x;` or
`ys` and dropping the space's `do` were worse. `tools/sweep.py greedy`
and `swap`, and X1's `xform.py` greedy, found nothing more.

`Font::DrawKerned` (group D9b): `Font::Draw`'s closing-packet locals (`u32
t_ = 0xE1000200; u32 u_ = ...; p[0] = ...; p[1] = u_ | t_;`) on either or
both of its closing packets change nothing in a plain block, and are worse
in a `do` (122 to 154). It stays at 122.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`Font::DrawKerned`: 122 to 112 aligned. `gOt` is read as a one-element table (`extern u_long *gOt_t[] asm("gOt")`, #904), so its address is split as in the original. The position count goes from 332 to 344.

## Group D17

`Font::Draw` stays at 20 aligned. `tools/regprio.py` gives global alloc's
order for the loop's values: `space` (6 refs over 121, the `do` around
`space += sp` weighing it), `sp`, `first`, `x0`, `pal`, `ys`, taking
`$t5`, `$t6`, `$t7`, `$s0` (free once `flags` is dead; numeric order puts
it before `$t8`), `$t8`, `$t9`. The original's registers need `first` >
`sp` > `ys` > `space` > `pal` > `x0` (`space` and `pal` may take `$s0`,
`x0` too; `flags` conflicts with none of them). Without the `do` and with
`first`'s set in a `do` the order is `first`, `sp`, `x0`, `space`
(`$t5`, `$t6`, `$t7`, `$s0`, 18 aligned), and `ys` and `pal` would then
both need more weighted references than `x0` (4 over 146) without
passing `sp`: no combination of `do`s around the six variables' sets
and uses does it (1024 variants; the `do`s also move the scheduling).
`flags` and `space` as one variable (`s0` for both, as in the original)
gives `flags` a priority under `s`'s, and they swap `$s0`/`$s1` (38).
Register pins: `first` in `$t5` and `space` in `$s0` give 17, with
`pal` in `$t8` and `x0` in `$t9` 15, but each pinned variable changes
the scheduling around it (the font's loads at 0xC0-0xD4 come out in
another order). Not committed.

## Group D21: register pins

`Font::DrawKerned` 112 to 111 aligned (344 to 307 off, 449 to 445 built of
446), still parked: the line width pinned to the original's `$fp`
(`register int lw asm("$30");`). The rest is which values are spilled: the
original keeps the packet's `&p[2]` at 0x5C and reloads it in each glyph,
where this keeps it in a register, and the reload registers `$t0`/`$t1` are
swapped throughout. Plain `gOt` for the first read with the pin is 113, for
the last 122; the glyph pointer pinned to the original's `$a2`, 122.

## Group D25b: `Font::Draw` (still 20 aligned)

0 runs out of place, so registers only. The four rotated variables were
pinned in every subset to the original's registers: `x0` to `$t9`,
`first` to `$t5`, `space` to `$s0` and `ys` to `$t7`. A pin on `x0`
adds a copy (226 built, 19-25 aligned). `first` with `space` gives 17,
but moves the font's loads (3 runs out of place). `space` alone gives 21
and `ys` alone 26. Nothing kept.

## Group D29: `Font::Draw` (still 20 aligned)

- **A real loop.** The goto loop written `while ((c = *s++) != 0)`:
  loop.c hoists the packets' constants (173 aligned). Its `do`-like
  weighting of the body's references, which global alloc's priorities
  would see, can't be had that way.
- **`flags` and `space` as one variable** (the original's `$s0` holds
  both): the six-way order the loop's values need becomes five of them
  in `$t5`-`$t9` (`first` > `sp` > `ys` > `pal` > `x0`) plus the merged
  variable outranking `s` (2653) and staying above `x` (2400). As is,
  the merged variable has 11 references over 137 insns (2409) and takes
  `$s1`, `s` `$s0` (38 aligned, 0 runs out of place). The `do` around
  `space += sp` nested in a second `do` raises it to 2628+ and gives
  `$s0`/`$s1` as the original (21 aligned), but `sp` then has 6
  references and outranks `first`; a `do` around `x += space` raises
  `x` too (3657, `$s0`). `do`s around `sp = fs`, `sp = e` or `pal =
  ...` leave the counts as they are (`tools/regprio.py`); one around
  `space = f->m_space` gives `$s0`/`$s1` but 4 runs out of place (26).
  576 combinations of up to three of 15 such edits on the merged form
  (`tools/try_func.py --aligned`, `tools/regprio.py`): none gets both
  orders.
- The arithmetic for the plain form (no merge): `ys` and `pal` have 3
  references each against `x0`'s 4 (over 116, 109, 146 insns), so the
  original's `ys` > `space` > `pal` > `x0` needs at least one more
  reference on each of `ys` and `pal`, and `first` (4 over 123, 650)
  above `sp` (4 over 104 without the `do`, 769) one more.

## Group D29b: `Font::Draw` matches

From 20 aligned (registers only). The original's order for the loop's
values (`first` `$t5`, `sp` `$t6`, `ys` `$t7`, `space` `$s0`, `pal`
`$t8`, `x0` `$t9`) is what global alloc gives when the loop's body is
weighted as a loop's: `ys` and `pal` get their fourth and fifth
references from their uses in the glyph's and the icon's packets, and
`space` from `x += space`. The loop is a `goto` one, so a `do { }
while (0)` stands in for the depth in each place:

- around the glyph's body (inside its `if`: around the whole `if`/`else`
  chain the jump pass moves the glyph's block, 7 runs out of place), the
  space's `x += space`, code 1's colour (already there), code 2's body,
  and the loop's `c = *s++` (to keep `s` above `x`); the old `do` around
  `space += sp` dropped (it weighed `sp` too). With those the order is
  `sp`, `ys`, `space`, `first`, `pal`, `x0` (27 aligned);
- `first` needs one more reference to pass `sp` (813 against 962): the
  table's offset `i = (c - first) * 4;` in a `do` of its own (14). Around
  the glyph's load instead, `gl` gains a reference too and takes `$t9`
  from `x0` (and the load moves, 12 runs out of place). Read through a
  byte pointer (`*(int *)((u8 *)gl + i)`) the table's base goes first in
  the `addu` (13);
- the closing packet after the loop: the mode and the tpage each in a
  local (`md`, `tp`; 13 to 8, the mode in `$a0`);
- the icon's closing packet: the tag's `0x01000000` and m_06's load have
  the same local-alloc priority and the load, set first, took `$v0`. Its
  store in a `do` of its own (a scheduling barrier) gives the tag `$v0`
  and the mask in `$v1` (8 to 2), but the load is then scheduled
  between the constant's `lui` and `ori`; the load in a `do` of its own
  as well keeps it after them (2 to 0).

Each of the nine `do`s removed alone gives 2 to 38 aligned.

## Group D31b: `Font::DrawKerned` matches

From 1 aligned (12 off): the original copies `p` for the last packet's
next pointer after the last `ADD_PRIM55` (`addu $a0, $s2, $zero` past
its last `swl`). `OPAQUE(q)` after the asm and a `DELAY_SLOT_BARRIER()`
gave that (4 aligned), but the asm's temporaries took `$v0`/`$a1` for the
original's `$a1`/`$a2`: in the original `$v0` still holds the packet's
mode word (`(mode & 3) << 5 | 0xE1000200`, just stored to `p[1]`) over
the asm.

- `KEEP_LIVE(v)` after the asm (v a plain local): the temporaries right,
  but `v`'s longer life lowered its priority, so the two constants and
  `v` took other registers (15 aligned).
- `v` pinned to `$v0` with `KEEP_LIVE`: 6 aligned; with the constant
  0xE1000200 in its own local and the store's 0x01000000 pinned to `$v1`
  as well, 1 (the `lui` of 0x01000000 after the `sll`, not before: the
  hard registers change sched1's order). Statement orders didn't move
  it.
- Kept: `v` plain, copied into `register u32 hold asm("$2")` after its
  store and `KEEP_LIVE(hold)` after the asm. `v` dies in the copy, so
  local alloc ties it to `$v0` and deletes the move; its life and
  priority, and the block's schedule, are the unpinned ones, and `$v0` is
  live across the asm. 0 off.
