# The game's chunk_58: a camera's moves and a buffer (#59)

A camera's move (`Cam58`):
- its two pairs of four shorts (where it is, where it looks), set at once
  or moved from where it is to a new point over a time;
- its interpolation by the time elapsed (`gTimerRunTime` the clock).

A buffer (`Buf58`: its memory, its size, whether it owns it):
- its constructor, destructor, memory allocated or given, and a word read.

Also:
- a 0x34-byte settings block cleared and filled from the game's settings;
- a point and two values set;
- five entries' flags set;
- globals reset, then `Dashboard::Init` (chunk_04's range setup) called.

One file, `src/langimg/chunk_58.cpp`, 0x80085258-0x80087468.

19 functions: 16 match, 3 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, five
small globals, `-fmove-all-movables` (for `TrackMap::Draw`'s loop
constants; the matched functions build the same with it).

## Notes

- **Four shorts copied with `lwl`/`lwr`.** The camera's points are four
  shorts, so their struct is 2-byte aligned and GCC copies it with
  unaligned loads and stores. Plain struct assignment (`c->m_40 = *v;`)
  matched, including the original's odd save and reload of `$s0`.
- **A global read before the stores.** `Mr3Pic::MoveTo` loads the clock
  before storing the duration and the fraction; it matched with the clock's
  store written before them.
- **Products before stores.** `Mr3Pic::Update`'s original computes all
  eight differences times the fraction before storing any result; with an
  inline storing as it goes, GCC kept each store in place (a store
  through a `short *` may change what the next load reads). Written as
  eight locals first, the shape is right; the registers aren't. Matched
  in Group 5ad with five locals: the last three products written in their
  stores (the original multiplies them after the first stores).
- **A gp global's neighbours.** `DashboardStaticInit` stores to `gHudContext`
  (a gp global) and to words 8 and 16 bytes after it through its address,
  built with `lui`/`addiu`. With the address in a pointer local (`int *w
  = &gHudContext;`) it matched: the global is small, so GCC loads its
  address with an `la` (chunk_28 has the rule). An earlier try, a second
  unsized declaration of the symbol, left two registers swapped.

## Group C, continued

- `StartLights::Update` (the start's lights: the step's progress clamped to
  0..0x1000, the lamps lit one by one, the go, and the lights' size) is
  written and parked, 65 off. `Set58` is now the lights' state (centre,
  corner, size, the lamps' kinds and levels, the step and its timing).
  Its switch's jump table and bodies are the original's; GCC merges the
  first branch's size store into the second branch's tail, and the clamp
  and the bike's lookup come out in another order.

## Group C, more

- `TrackMap::Draw` (the map: a dot for each racer in the race, coloured
  by its kind and place, a draw mode, then the map's textured quad) is
  written and parked, 15 off. Its loop keeps five constants in saved
  registers, which needs `-fmove-all-movables`; the image's three fields
  read into locals first and the draw mode as a two-word struct gave
  the rest. Left: after the draw mode and the quad, the original keeps
  one copy of the packet pointer to link and another to step past it;
  GCC uses one register for both. An inline link helper, separate
  locals for the next pointer and a `do { } while (0)` (the permuter's
  one find) didn't change it.

## The functions

| Function | State | Notes |
|---|---|---|
| `MapMarker::Reset` | matches | five entries' flags set (the table declared small) |
| `MapMarker::Sort` | matches | the bodies' markers on the map's edge, projected and sorted by distance (group D36c) |
| `StartLights::Init` | matched | a settings block filled |
| `StartLights::Update` | matched | the start's lights |
| `StartLights::Draw` | matches | the start lights drawn (group D52) |
| `Mr3Pic::SetPlace` | matches | the camera set at a point |
| `Mr3Pic::MoveTo` | matches | the camera moved to a point over a time |
| `Mr3Pic::Update` | matched | the camera's interpolation (Group 5ad) |
| `Mr3Pic::Draw` | matches | a model drawn flat in a box, with two lines of text (group D47) |
| `DashboardStaticInit` | matches | globals reset |
| `Texts::Get` | matches | a buffer's word |
| `TrackMap::Init` | matches | a point and two values set |
| `TrackMap::Draw` | matches | the map drawn |
| `WorkBuf::WorkBuf` | matches | a buffer's constructor |
| `WorkBuf::~WorkBuf` | matches | a buffer's destructor |
| `WorkBuf::Free` | matches | a buffer's memory freed if it's its own |
| `WorkBuf::Set` | matches | a buffer given memory |
| `WorkBuf::Alloc` | matches | a buffer's memory allocated |
| `WorkBuf::Rgb24To15` | matches | a movie strip's pixels made 15-bit in place, dithered through the GTE (Group 5p, wave 4) |

## Group C large functions, continued

`StartLights::Draw` (458 instructions) draws the start lights: a draw area for
the screen, the six lamps (each a lit image at its level and the dark one
at the rest), a grey bar, the box's outline (a polyline of three sides and
a line), the box in the player's colour, and a draw area for the box. It
is written in the original's order and parked (424 off; 196 with stack
offsets and branch targets left out):
- the draw area is a macro (`SET_AREA58`) reading its rectangle's fields
  where they're used, as the original does (`lhu` when masked, `lh` when
  added); passed as values or through a pointer, they were read once;
- the grey bar's four corners are computed into locals before its
  stores, the later packets read the fields again after each store;
- left: before each link the original loads the packet pointer
  `gPacketNext` again; GCC keeps it in a register, not treating the
  packets' stores as able to change it. The draw areas' words are also
  or'ed in another order, and the images' base and the constant 5 are in
  swapped saved registers.

`ui.h` is included for `ADD_PRIM`, so the chunk's own `memset`, `malloc`
and `free` declarations went (`psyq.h` has them).

## Inline helpers and small symbols

- `MapMarker::Reset` (five entries' flags set) matches. The original builds
  the table's address as one unsplit `la`; declared as an `int` (8 bytes or
  less, `extern int gMapMarkers;` used as `(Ent58 *)&gMapMarkers`), GCC
  addresses it `$gp`-relative and maspsx, the symbol not being one of the
  chunk's small globals, expands that into the `la` ("One address unsplit:
  declare the symbol small" in the techniques). The chunk stays split.
- `StartLights::Draw`'s packet pointer: the original copies the pointer for the
  first link and the step past it (`addu` from the loaded value), and reloads
  it after later packets; linking the global, a second byte pointer read
  next to `p`, `(u_long)`/`(u8 *)` casts on the link's operand and `+=` on
  the global didn't give either. Still parked (424 off).

## Group 5, wave 4

- `TrackMap::Draw` (the map drawn) matches, from 15 off. The draw mode
  packet and the map quad are linked with `ADD_PRIM_E` (the statement
  expression) instead of `ADD_PRIM` (the `do { } while (0)`), and the draw
  mode packet's bump is `gPacketNext += 8;`. The original then copies the
  packet pointer for the link (`$a3`) and bumps another copy (`$v1`). Each
  change on its own left 7 and 8 off.

## Group 5, wave 4

- `StartLights::Init` from 15 off to 9. `tools/sweep.py edits` tried every
  order of the eight stores after the `memset` (5040, the first kept
  first): the best puts the small global's store second
  (`m_0C`, `m_30`, `m_10`, `m_08`, `m_0A`, `m_14`, `m_2C`, `m_24`). The
  scheduler runs backwards and breaks ties by the later insn, so the
  source order moves the stores; what's left is the `$gp` read placed
  early (the original reads it after the third image's store) and the
  images' base in `$a3`. The three images copied as one 12-byte struct,
  in each of the 720 orders of the rest, gave 10 at best; the sweep's
  `do { } while (0)` wraps 10.

## Group 5, wave 5

- `Mr3Pic::Draw` is written and parked, 110 off (from 255 for the first
  draft). chunk_32 calls it for each of the three pictures shown with the
  results (chunk_32's `Cam32`, here `Pic58`): it sets the GTE's rotation to
  a scale (an identity matrix with its third diagonal cleared and the
  first two the box's size over the model's, in 4096ths) and its
  translation to the box's place less the scaled centre, turns the model's
  points (`rtv0tr`) into the scratchpad as screen words, makes each face
  a flat triangle or quad (code 0x20 or 0x28, the semi-transparency bit
  from the face's flags; a quad's last two points swapped) linked at the
  ordering table's first entry (or one before the end, for a short table),
  then a draw mode, and draws the two lines of text in the first font size
  and grey. What took it from 255: the reads of `o` and of the screen's
  origin that the original does before filling the matrix written before
  `Ident58` (the matrix is a local whose address is taken, so GCC can't
  move reads through `o` past its stores), and the translation computed
  before `GTE_SET_ROT_VA` (asm statements are volatile: nothing moves past
  them). Left: registers. In the faces' loop the original has the ordering
  table in `$s0` and its length in `$t7` (all ten `$t` registers hold the
  loop's invariants, `-fmove-all-movables`, so two of them spill to saved
  registers); GCC gives the length `$s0`. Reading the table and the length
  where they're used, other forms of the entry's test and other
  declaration orders are no better. The translation's `ctc2 $s5, $7` (0 in
  a saved register) comes out the same.

## Group 5, wave 7

- `Mr3Pic::Draw` (110 off): the per-function flag sweep (#428's method:
  about thirty `-f` flags, `-O1`, `-mno-split-addresses` and GCC 2.95.2)
  gives no drop worth a cut; most flags make it worse.
- `MapMarker::Sort` (385 instructions, the map's markers: each body's position
  turned by the camera, projected with `rtps`, clamped to the screen's
  edges and kept in a list sorted by distance) written and parked at 212
  off, the original's shape but for two instructions. It sets `V1`, the
  back colour and the translation to the table's values and zeros, one
  `GTE_MTC2`/`GTE_CTC2` each (GCC gives each zero a register of its own, as
  the original's `$t3` to `$t7`); the Z scale factors from `* 0x1800` and
  `<< 13`; scales the camera matrix's second row with four `MULSHIFT`s in a
  helper taking the matrix's address (`ScaleY58`: the original goes
  through `$a0`); copies it and negates the copy's third row; then per
  body: the light matrix set to the body's, `mvmva` with the back colour
  (`V1` turned and offset), the rotation set to the camera's, `rtps`, and
  the marker's bitfields (chunk_57's `Mark57`) set from the screen
  position. The sums of the GTE's outputs need variables of their own: as
  the function's `a` and `e` reused they move every register (296 to
  220). Left: the allocation of the loop's saved registers.

## Group 5, wave 6

- `StartLights::Update` (the start's lights) from 65 off to 12, registers only:
  the bikes' table read before the `k >= 0` test (`Run58 *r =
  o->m_378;`, as the original's unconditional `lw $a0, 0x378`); the
  else's size through `sz` set in an if/else (`if (!b->m_320) sz = 0x100;
  else sz = 0x80;`, the original's `bnez` with 0x80 in its slot) and 50
  stored before it (stored after, its `sh $v0, 0x2($s0)` is the first
  branch's and the two are cross-jumped, a 1-instruction shift that made
  every count after it 174); the clamp as `if (t >= 0) { lim = 0x1000; if
  (t <= 0x1000) lim = t; } else lim = 0;` into a variable of its own (the
  original's `bltz` first, the zero last); case 8's three-way stores in
  the order `m_18[5] = m_18[4] = m_18[3]` (stored 3, 4, 5) and its level a
  block-local `l` (shared with cases 0 and 10's `v` it took `$a1` from
  `a`). Left: the size and the 50 in each other's registers (the 50 is
  block-local, allocated first, and takes `$v0`), the step's length
  loaded into `$v1` (the original `$a0`) and case 10's 0x1000 in a
  register of its own (`v = 0x1000; v -= c->m_28;` folds back).
- `StartLights::Update` from 12 off to 7: the sizes as an `else if` chain whose
  arms each store both halves (`m_00 = 0x100; m_02 = 50;`, `m_00 = 0x80;
  m_02 = 50;`). One `else` choosing the size and then storing it and the
  50 either put the 50 in `$v0` (the 50 stored first) or, with `m_00`
  stored first, ended in the same `sh $v0, 2($s0)` as the first arm, which
  jump cross-jumped (201 instructions). Left: the table's address and the
  length loaded through it in each other's registers (`$a0`/`$v1`;
  `*(&gStartLightSteps + i)`, an index local, a pointer local and casts don't
  move them) and case 10's 0x1000.

## Group 5n

- `StartLights::Update` matches, from 7 off. The step's length read through a
  pointer to it (`short *q = &gStartLightSteps + c->m_24; c->m_30 = *q;`):
  indexing the table puts its address in `$a0` and the length in `$v1`,
  the original's the other way round. Case 10's `0x1000` shares the
  result's register in the original (`addiu $a0, $zero, 0x1000`, `subu
  $a0, $a0, $v1`): cases 0 and 10 each store the sizes themselves (no
  shared tail through a `goto`; cross-jumping merges the two tails again)
  so that `v` is local to its block, and case 10 sets `v = 0x1000; v -=
  c->m_28;`. With the `goto`, `v` is a global pseudo and local alloc gives
  the constant a register of its own (2 off with the split alone).

## Group 5o, wave 4

- `Mr3Pic::Update` (47 aligned): the minimum as an if/else (`if (n < t) r
  = n; else r = t;`) gives the original's branches exactly (the compare on
  `t` itself, `r = t` in the `beqz`'s slot): 47 to 45. Left: `r` and the
  fraction in `$a1` where the original has `$a2` (its first difference
  `d0` takes `$a1`), and everything after shifted by one register. The
  fraction as a `short` (51), through `r` (`r = (r << 12) / n; f = r;`,
  45 but in `$t5`), or `(short)f` in a local (43 by position, worse
  aligned) don't give it.

## Group 5p, wave 4

- `WorkBuf::Rgb24To15` matches (322 instructions, never written before). It
  turns a decoded movie strip's 24-bit pixels into 15-bit ones in place:
  for each four rows, the rows' bytes copied to the scratchpad
  (`0x1F800200`, four words at a time), then each row's pixels, four at a
  time, with a 4x4 ordered dither (`-4 0 -3 1`, `2 -2 3 -1`, `-3 1 -4 0`,
  `3 -1 2 -2`) added to each byte, shifted up 4, moved to IR1-IR3 and the
  colour read back from ORGB. The next pixel's three bytes are read
  between the `mtc2`s and the `mfc2` (the GTE's delay). What it took: the
  copy's four words read into locals before the stores (as `c[i] =
  t[i];` the loads and stores interleave); the copy's count and the rows'
  count separate variables (the original's `$t5` and `$t1`); the dither
  as `r += d; ... r <<= 4;` in place; one `GTE_MTC2` per IR (with the
  three in one `asm`, red came out in `$a1`, blue in `$v1`; 124 off); the
  ORGB read as a statement-expression with its own temporary (`$v0`); and
  the row's count stepped before the last pixel's `mfc2` (`k--` written
  there, `} while (k);`).
- `Mr3Pic::Update` (45 aligned), looked at again: the fraction kept in
  `r` throughout (no `f`) makes the shape match (100 instructions, as the
  original; ours has an extra `nop`) but puts `r` in `$t5`, since it then
  lives across all the products as a global (the original's `$a2` is free
  of the products' registers until `m_58`'s store); 45 aligned either way.
  The `m_58` store moved first or after `d3` changes nothing (the first
  scheduling pass places it).

## Group 5u

- `StartLights::Init` (9 off): the three image words read into locals before
  their stores (10 aligned), or through a `Cfg58 *` (12): no better.
- `Mr3Pic::Update` (45 aligned): `regprio.py --local` has the fraction's
  division result (local, `$a1`) and `r` (global, `$a1` too) sharing a
  register; in the original both are `$a2`, so something else holds `$a1`
  across `r`'s life there. The first difference's loads put before the
  division in the source (as `d0 = x - y; f = ...; d0 *= (short)f;` or
  `int x0 = c->m_48.x;` first) change nothing: the first scheduling pass
  puts them back.

## Group 5v

- `Mr3Pic::Update` (45 aligned): with sched1 deciding the order, none of
  these moves it: the fraction stored first, last or between the pairs,
  the products through `c->m_58` (CSE gives the same insns), `r`
  unsigned, the duration read again for the division, the fraction in a
  block-local `short`. The fraction's division in a `do { } while (0)`
  is 43 aligned but 86 by position.

## Group 5v, second batch

- `Mr3Pic::Draw` from 97 aligned to 84: each arm's depth (`z`) a
  variable of its own (the original has `$v0` in one, `$v1` in the
  other; 93), then a greedy `tools/sweep.py` pass (the screen's `by` read
  after the mesh, the closing draw mode's two words in `do { } while
  (0)`, its mode stored after the link). The faces' flag test with the
  mask in its own variable (#653's fix) changes nothing here.
- `MapMarker::Sort` from 94 aligned to 92 (greedy: two `mfc2`s swapped, a
  marker's `x` after its kind, its `y` in a `do { } while (0)`).

## Group 5v, third batch

- `StartLights::Draw` 151 to 119 aligned: `SpriteDraw` declared returning
  `int`, as chunk_51 defines it (the sweep's `ret` mode found it), plus
  `r.w--` and the area's bump each moved one statement and three stores in
  `do { } while (0)`.
- `Mr3Pic::Update` 45 to 40: `d0`'s product in a `do { } while (0)`.

## Group 5x

- `StartLights::Init` matched (9 off). The original's order is the source's
  with the three image words first (`m_0C`, `m_10`, `m_14`, then the two
  shorts, the step, `b`, `m_24`: 4 aligned, a `nop` short) once
  `gStartLightSteps` is read as an array element: as a scalar, GCC's alias
  check takes a scalar at a fixed address for one no store into the
  struct `c` can reach (`fixed_scalar_and_varying_struct_p`), so its
  `lh` and the stores around it were scheduled freely (`b`'s store moved
  above it). Read through `extern short D_800C8BACa[1]
  asm("gStartLightSteps");` (two bytes, so still through `$gp`) it stays
  between the stores as in the original: 0.

## Group 5ab: workarounds in matched functions

- `StartLights::Init`: the `asm` alias `D_800C8BACa` is gone. The table is
  declared once as `extern short gStartLightSteps[1];` (12 steps, declared with
  one so it's still small and `$gp`-relative), read as `gStartLightSteps[0]`
  here and `gStartLightSteps + c->m_24` in `StartLights::Update`. Declared with its
  12 entries it isn't small (24 bytes over `-G8`) and GCC builds the
  address with `lui` (13 off).

## Group 5ad: the permuter at -j1

- `Mr3Pic::Update` matched, from 40 aligned (66 by position). A 35-minute
  run (20,000 iterations, base score 3870 to 1385) wrote the last
  product, `d7`, in its store; written plainly (no `do { } while (0)`
  around `d0`'s product) that is 31 aligned, `d6` in its store as well
  13, and `d5` too all 100 instructions. The original computes five
  products into locals before the stores, and the second pair's last
  three in the stores, where the scheduler starts each multiply after the
  stores before it.

## Group 5ae

- `StartLights::Draw` 119 to 101 aligned: the draw areas' words written
  with their y part before x (`0xE3000000 | (((y + bank) & 0x3FF) << 10)
  | (x & 0x3FF)`, as chunk_52's `Display::DrawArea` has them). Its link reads
  the packet pointer through two copies of it (`$t3` for the link, `$v1`
  for the advance); the global reread for the link is the original's
  length (458) but reloads it (101), and an inline for the link or for
  the whole area (returning `p + 3`) is 109 to 131.
- `Mr3Pic::Draw` (84 aligned): the products in their stores (`tx = x -
  ((sx * o->m_04) >> 12)`, either or both) are 99 to 112; the centre's
  two shorts read into locals first, or `tx`/`ty` split, no change.
- `Mr3Pic::Draw` (84 aligned; base score 3040): a 35-minute `-j1` run
  (17,600 iterations, best 2465) found only noise: `tx` computed through a
  `char` (truncating it, so invalid) and the second line's `x` split
  (`x = ...->m_18; x = o->m_14 + x;`, 83 aligned alone, not kept). With
  `tx` computed right after `x` in an `int`: 85. The `do { } while (0)`
  around `m.m[0][0] = sx;` dropped, which scored better: 99 aligned.
- `MapMarker::Sort` (92 aligned; base score 2480): a 35-minute `-j1` run
  (20,200 iterations, best 1845) took `&r2` into a pointer at the top of
  the body's block (before `VecCopyT58`) for the second `rtps`'s matrix,
  and the marker through a copy of `m`. Written plainly (`MATRIX *pr2 =
  &r2;` there): 77 aligned, and the prologue's saved registers become the
  original's (`$s7` for `bodies`), but two instructions short (383 built,
  221 by position: the original keeps `&r2` in `$s4` and a copy of the
  marker in `$s5`; ours spills the marker to the stack). At the
  function's top: 136. The copy of `m` alone is no change (coalesced).
  The `* 0x1800` written as two shifts or two products (the original's
  `sll 12`, `sll 11`, `addu`; GCC gives `(x * 3) << 11`): 99 to 100, so
  GCC folds those back. Not committed: a lead for the next run.

## Group 5af: siblings

- `MapMarker::Sort` 92 to 73 aligned, and the original's length (385;
  149 off by position, from 141 of 383). Three steps: the lead from
  Group 5ae (`MATRIX *pr2 = &r2;` at the top of the body's block, 77
  aligned, 383 built); the lens factors in chunk_52's `Display::DrawArea`'s
  shape (`int num = p->m_1C << 16; int h = p->m_14 << 11; a = num /
  ((p->m_14 << 12) + h); e = num / (p->m_14 << 13);`, as chunk_07 and
  chunk_02d write them too), which gives the original's `sll 11`,
  `sll 12`, `addu` (74); and, from a 35-minute `-j1` permuter run,
  the left marker's `x` stored before its kind (73, 385 built).
  Left: the mask (-16) takes `$fp` and `&r` is spilled to the stack,
  where the original gives `&r` `$s5` (a copy of `$a0`) and the mask
  `$t2`, saved and restored around the two calls.
- `StartLights::Draw` (101) and `Mr3Pic::Draw` (84): no new sibling.
  `StartLights::Draw`'s draw areas are already chunk_52's `Display::DrawArea`'s;
  `Mr3Pic::Draw`'s points loop (`rtv0tr` into the scratchpad) and flat
  faces have no matched counterpart (chunk_66's `GTE_RTV0TR66` user and
  chunk_50's face-flag readers do other work).

## Group D4

- `StartLights::Draw` (101 aligned): the original reloads `gPacketNext` for
  every link after a packet's stores (`lw $t3` before each `lwl`), ours
  keeps the last stored value, since GCC takes a scalar global for one no
  store through a pointer with an offset can reach. Reading and writing
  it in this function through a one-field struct alias (`struct PN58 { u8
  *m_next; }; extern PN58 gPN58 asm("gPacketNext");`) gives the reloads
  and the original's length (458), 95 aligned; with the lamps' images
  read as an array field of a cast (`((Img58x *)o)->m_img[o->m_18[3]]`,
  `struct Img58x { u8 pad[0xC]; int m_img[3]; }`, for the original's
  base-first `addu $v0, $s1, $v0`) 88, now the parked C. Left: the first and last draw
  areas link and step through two copies of the packet pointer (`addu
  $t3, $a2`; `addu $v1, $a2`, then `+ 0xC`), and the three area codes
  are set in saved registers right after `Screen::GetRect` with `r.h` and
  `r.w` both loaded before either store. Not it: an inline for the area
  returning `p + 3` (120), an inline for the link (91 to 130), the
  decrements in either order or in `do`s, the codes in locals set first
  (103).

## Group D4b

`StartLights::Draw` (88 aligned): ui.h's `ADD_PRIM` redefined in this chunk
as a plain `{ }` block (what matched chunk_55's `Font::DrawEditing`): 107,
worse. ui.h's own macro as a block breaks a matched function elsewhere
and helps no parked user (chunk_07's `Particles::Draw`, chunk_65's
`RenderVertex::DrawQuad`, this chunk's `Mr3Pic::Draw`, chunk_70's
`CardTask::DrawGaugeAt`: the same or worse), so its `do` stays.

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`StartLights::Draw`: 88 to 73 aligned, `SET_AREA58` a plain block rather than a `do` (75) and the width's decrement without its `do` (73); 457 instructions built for the original's 458.

## Group D9b

`StartLights::Draw` stays at 73 aligned. The original links and steps the
first draw area's packet through two copies of its pointer (`addu $t3,
$a2`, `addu $v1, $a2`), which looks like an inline's parameter copies.
The link in an inline (`ADD_PRIM` or `ADD_PRIM_E`), the step in an inline,
and both, all give the same code: the copies are folded. The whole area
(packet, link, step) as one inline returning `p + 3` is worse (93 to 99,
466 built).

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`MapMarker::Sort`: 73 to 72 aligned, with `gMapDistanceShifts` read through a small one-element alias.

## Group D19

- `Mr3Pic::Draw` 84 to 60 aligned (103 to 76 off). Register pins: the
  faces' loop's scratchpad base `sp` in `$t0` (65), the points loop's
  pointer `d` and count `n` in `$t0` and `$t4` (62), and the text's
  sums written screen first (`x = gScreen->m_left + o->m_14.vx;`, the
  original's `addu` operand order, 60). Pinning the faces' loop's
  ordering table to `$s0`, its length to `$t7` or its count to `$t4`
  (the original's) is worse each time (68 to 104), as are the GTE
  outputs `mx`/`my` in `$a3`/`$t3`. The two words of the end's draw
  mode packet stored before `ADD_PRIM` without the `do`s: 67; the
  products `sx * o->m_04` moved after the matrix (the reads into locals
  first): no change. Left: the top block's schedule (the original loads
  `m_04`, `m_06` and the screen before the first multiply), the faces'
  loop's table and length (`$s0`/`$t7`), the packet's tail.
- `MapMarker::Sort` (72 aligned): `&r` pinned to `$s5` (the original's
  copy of the inline's `$a0`), declared before the copy, after the
  scaling, before the screen's reads or in the body's block: 144 to
  166, every saved register moves. The original's -16 mask is a pseudo
  in `$t2` kept by caller-saves around the loop's calls, and its two
  other masks are in `$s6`/`$fp`: global alloc's order, not one value
  to pin. A pin in a caller-saved register isn't saved around calls,
  so it can't give the original's save and restore.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `MapMarker::Sort`: 40 GTE moves and four `MULSHIFT` `sub`s (0x800853E8,
  0x8008541C, 0x80085450, 0x80085480). `Mr3Pic::Draw`: ten GTE moves only
  (`ctc2` at 0x8008669C-0x800866C8, `mfc2` at 0x800866EC and 0x800866F0).
  The frame is GCC's: `$ra` in the top slot, then `$fp` and `$s7` down to
  `$s0`, stored in that order except for the registers the scheduler moves
  up to before their first write. `StartLights::Draw` (not marked) has
  nothing.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D20e

`StartLights::Draw` from 73 to 70 aligned (460 built for 458). The opcode
diff showed the draw areas' two extra copies (`addu $t3, $a2` for the
link, `addu $v1, $a2` then `+ 0xC` for the step) as the main structural
difference. They are GCSE's: a later read of `gPacketNext` that PRE
finds redundant becomes a copy of the loaded value, and the copy stays
because the loaded register is still live. So the original read the
global again for the link and the step (`ADD_PRIM(gOt + 1,
gPacketNext); ... gPacketNext += 12;`) and nothing between killed it:
the first area's words are stored through a struct (`struct Area58 {
u_long m_00, m_04, m_08; }`, `SET_AREA58S`; a plain `p[0]` store, no
offset, may alias the scalar global and the link reloads it, 73), the
last area's off the pointer with offsets (`q[1]`, `q[2]`, its tag
already stored as `p[6]`). Both areas: 70. The middle packets keep the
`gPN58` alias (the original reloads there).

Left: the copies and the global's loads are scheduled elsewhere (each
area's copy after the `gOt` load's delay instead of in it: the two extra
`nop`s; the first area's `gPacketNext` load before the rectangle's
loads), the rectangle's `h` loaded before `w` (`r.h--` first: 72), and
the grey bar's registers (`p` in `$a3`, the width in `$t1`). ADD_PRIM
with the packet as the asm's first input, the decrements, the step and
the `gSpriteMode` store in either order, and the step in a `do`: no
change.

## Group D26

- `Mr3Pic::Draw` (60 aligned, unchanged). The faces' loop still has
  the ordering table and its length the other way round (`tools/regprio.py`:
  the table's priority 3667, the length's 1519; the original's allocation
  puts the length first). The table read after the length, the length
  read first or the table assigned after the declarations: 60 to 64. The
  end's draw mode with both words stored before the link (the original
  builds `0xE1000200` first and stores both before `ADD_PRIM`): 86 to 90,
  as each change after the loop moves the loop's registers; the
  text's `x`/`y` computed before `gPacketNext = p` (the original loads
  `gScreen` there): 59, not kept.
- `MapMarker::Sort` (72 aligned, unchanged). The original keeps `&r` as the
  scaling inline's `$a0` and copies it to `$s5` after it (`addu $s5,
  $a0, $zero`), with `&r2` in `$s4` set right after, both before the loop;
  the `-16` mask then has no saved register left and goes to `$t2` with
  caller-saves. `MATRIX *pr = &r;` at the top (used for the scaling and
  the loop's rotation) and `pr2 = &r2` moved from the body's block to
  after the scaling: the mask in `$t2` with the original's save and
  restore around `VecSub`/`VecShr`, but `pr` is the inline's register
  itself (no copy), 386 built, 155 aligned. `pr` set after `ScaleY58(&r,
  p)` (CSE then copies the inline's `$a0`) with `pr2` there too: 90 (387
  built, `pr` spilled); `pr` alone so: 75.

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`Mr3Pic::Draw`: 60 to 58 aligned without the points' scratchpad pointer's `$t0` pin. The count's pin, the faces' scratchpad base pin and the three `do`s are still needed (61 to 83 without one). `MapMarker::Sort`'s and `StartLights::Draw`'s `do`s are still needed.

## Group D20f

`StartLights::Draw` from 70 to 61 aligned, 458 built as the original (460
before). The first area's link: `ADD_PRIM(gOt + 1, gPacketNext)` passes
the global as a memory operand of the asm (an `"r"` input that is a
general operand stays a `mem` through expand, `-dS`), so reload loads it
in front of the asm, after the table's `addiu`, and the reload becomes a
copy of the packet's register: the copy after the `gOt` load's delay
slot (a `nop` there). The table read into one local and the packet into
another (`u_long *ot = gOt; u8 *pn = gPacketNext; ADD_PRIM(ot + 1,
pn);`) puts the copy in the delay slot, as the original's. The same for
the last area is worse (63-64), as is `({ u8 *q = gPacketNext; q; })` for
the operand alone (62, the copy still after the add).

Left: the link and the step share that copy (the original copies the
packet twice, `$t3` and `$v1`; the step in a `do`, or `gSpriteMode`'s
store in the `do` with it: no change), the first area's `gPacketNext`
load before the rectangle's two loads (sched1: the packet's load heads
the longest chain, through its stores that may alias `r`), `h` loaded
before `w` (`r.h--` first: 63, `h` then in `$v0`), the last area's copy,
and the grey bar's registers.


## Group D20g

`StartLights::Draw` unchanged (61 aligned). Tried, all no better:

- `*const` on `o`: the same code.
- The first area's link and step on two copies. The link's `pn` pinned
  to `$t3` (`register u8 *pn asm("$11")`) gives the original's link
  copy, but cse2 then takes `t3` for the step's `gPacketNext` read
  (`-da`: still a load after gcse, the copy after cse2), so the step
  shares it (78). The step read into an `OPAQUE` copy (`u8 *q =
  gPacketNext; OPAQUE(q); gPacketNext = q + 12;`) gives two copies,
  but the step's is a copy of `pn`, not of the packet's register (68).
  With `pn` pinned as well, 79-80, and off `p`, 69. Note that chunk_58
  doesn't include match.h: an `OPAQUE` there without the include
  compiles as an implicit call (a `jal`), so add the include first.
- The plain `ADD_PRIM(gOt + 1, gPacketNext)`, as before group D20f:
  the reload's copy for the link and gcse's for the step are two
  copies, as the original's, but the reload copy is emitted after the
  table's `addiu` and sched2 keeps it there (a `nop` in the `gOt`
  load's slot; 70).
- The rectangle's decrements through `RECT *rp = &r` (64), as
  `r.w = r.w - 1` (61), or read into locals first in either order
  (62-63).

## Group D29

- `Mr3Pic::Draw` 58 to 56 aligned (76 to 73 off): one scratchpad
  pointer for both loops. The points loop steps `d` from `0x1F800000`;
  the faces' loop read through `sp`, a second pointer to the same base
  pinned to `$t0`. Declared once at the top, `d = (u32 *)0x1F800000;`
  again before the faces' loop, it takes the original's `$t0` with no
  pin (pinned to `$t0` itself, 60). One count variable for both loops
  (the original's `$t4` holds both) is worse: 61 pinned, 66 plain. The
  end's two `do`s and the count's pin are still needed (57 to 64
  without them).

## Group D29b (tries, nothing kept)

- `Mr3Pic::Draw` (56 aligned, unchanged). The faces' loop's registers
  pinned again on the one-`d` form, every subset (`ot` `$s0`, `len`
  `$t7`, `n` `$t4`, `f` `$t3`): `len` alone gives 52 aligned (69 off,
  17 runs out of place still), `ot` 79, `n` 59, `f` 81 (260 built), the
  pairs worse. The end's draw mode as the original builds it (`u32 t_ =
  0xE1000200; p[0] = 0x1000000; p[1] = t_;` before the link, both `do`s
  dropped): 63, 59 with the `len` pin. The top block's schedule (the
  original interleaves the matrix's translation stores with its
  diagonal and off-diagonal ones, and loads `m_06` and the screen before
  the first multiply) is still the larger part: 17 runs out of place.

## Group D33

Checked for chunk_65's `RenderVertex::DrawQuad` pattern (an asm's temporaries one
register off): `Mr3Pic::Draw` (56 aligned) has its links' temporaries
right already (the third link only scheduled differently);
`StartLights::Draw` (61 aligned) differs at its links by the packet pointer's
register (`$v1` for `$t3`) and an `addiu $v0, $v0, 4` the original does
before the `lwl`, not by the temporaries. Nothing tried.

## Group D35b

`StartLights::Draw` (61 aligned, unchanged). I started from D35's two-copy form
(the first area's link pointer pinned, `register u8 *pn asm("$11")`, and
the step through `register u8 *s asm("$3")` behind two `OPAQUE`s; 69
aligned, 459 built):

- **What pinning `$11` costs.** Reload never uses a register a hard-register
  variable is pinned to, anywhere in the function. With `pn` on `$t3`, every
  later link's reload of `gPacketNext` (the `lw $t3` before each `lwl`, as
  in the original) takes `$t4`. That is most of the extra difference, not
  the step. Giving every link the same pinned form (`u_long *ot = gOt;
  register u8 *pn asm("$11") = gPN58.m_next; ADD_PRIM(ot + 1, pn);`, six
  of them) keeps `$t3`. But sched1 then hoists three of the pinned loads
  above the table's load (`$11` has six sets, so none counts as a birth),
  and each leaves a load-delay `nop` (460 built, 99 aligned). A
  `DELAY_SLOT_BARRIER()` between `ot` and `pn` gives 457 built, 84
  aligned.
- **The extra instruction.** In the last area, the step reuses the link's
  copy (`addu $t4, $a2` after the `addiu`, and a `nop` in the table
  load's delay slot). Writing the last area's link the way the first area
  was written before D35 (`ot` first, `pn` a plain local) gives 457
  built. Then a single copy serves both the link and the step, where the original has two (`addu $t3, $a2` for the
  link, `addu $v1, $a2` for the step). A second copy for the step there
  (pinned or behind `OPAQUE`) doesn't change that: CSE merges it with
  `pn`.
- **Where the original's `addu $t3, $a2` comes from.** It is reload's
  inheritance. With the first area's link written as
  `ADD_PRIM(gOt + 1, gPacketNext)` and no `pn`, the global is a memory
  operand of the asm. Reload finds its value still in `$a2` (the packet
  pointer) and copies it into `$t3`, its reload register, as the
  original's. The step then has its own copy into `$v1`. That gives 58
  aligned, but 460 built. Reload puts the copy right before the asm,
  after the table's `addiu $v0, $v0, 4`. sched2 keeps that order (equal
  priorities, so position decides), so the table load's delay slot gets a
  `nop` where the original has the copy. The last area behaves the same
  way. To get the original's order, the copy would have to be before the
  add in the RTL. A reload can't be placed that way, so the add would
  have to become a reload too, emitted after the copy.

## Group D36: `MapMarker::Sort` (72 to 38 aligned, 146 to 71 off)

The original's `&r` (a copy of the scaling inline's `$a0` into `$s5`)
and `&r2` (`$s4`) are both hoisted before the loop, and the kind's mask
(-16) has no saved register left: it is in `$t2`, saved and restored
around `VecSub`/`VecShr` (caller-saves). `tools/regprio.py` showed why
ours couldn't: a pointer read only by `GTE_SET_ROT_V58`'s one `"r"(m)`
input has 3 references (priority about 190, under the mask's 870), so it
lost its saved register to the mask whatever its place. Steps, each
measured with `tools/try_func.py --aligned`:

- `GTE_SET_ROT_V58` reading the five words through `"m"` operands (the
  same instructions, `0($s5)` to `16($s5)`): each pointer then has 11
  references. With `MATRIX *pr = &r; MATRIX *pr2 = &r2;` at the loop's
  top (loop moves both out; `pr` is CSE'd to the inline's register, so
  the move is the original's `addu $s5, $a0`) the mask takes `$t3` with
  the original's save and restore at 0x78, 385 instructions (172 aligned:
  every register after it is one off).
- `list = 0;` after the first three GTE moves instead of at its
  declaration: its shorter life (197) puts it above the pointers, and the
  saved registers are the original's but for `bodies`/the y mask
  (143 aligned). The original sets it at the top; there it falls under
  the pointers (85 aligned).
- `GTE_SET_IR` as three `GTE_MTC2`s (matching_techniques.md, "A
  multi-operand GTE asm split into single moves"): the shifts' widened
  lives no longer reach the MAC reads, `dx` no longer holds `$t2`, and
  the mask takes `$t2` (52). `GTE_GET_MAC` split as well is worse (138).
- `dx` and `dz` pinned to the original's `$a3`/`$a2` (49; `dy` pinned to
  `$a1` as well: 135).
- The old `do { } while (0)` around `m->y = y0 + 15;` dropped: `bodies`
  and the y mask then take `$s7`/`$fp` (38).

Tried and not kept: the pointers set before the loop behind `OPAQUE`
(152 to 203), pinned to `$s5`/`$s4` (144 to 159), set in the body's
block after the copy or the calls (88 to 154), `ScaleY58` returning the
matrix's pointer (79), `bodies` copied into a variable pinned to `$s7`
(45, but one instruction short: the first load folds into the copy),
`KEEP_LIVE(b)` around the light matrix's read (394 built), the six-word
`"r"` forms with the pointer copied behind `OPAQUE` (80 to 94). A greedy
`tools/sweep.py` pass from the result found only a swap of two
`GTE_MTC2`s (37), not kept.

Left (71 off, 38 aligned): `list = 0` at the top as the original; the
hoisted movables' order (`&v` first in the original); `dy` in `$t0` for
`$a1` and the IR shifts in other registers (the original does the three
shifts before the three moves, as one asm would); the light matrix's
pointer reloaded into `b`'s dying `$s1` (the original's `$v0`); the
screen position's `$a1` and the bounds' registers after it.

## Group D36b: `MapMarker::Sort` (38 to 13 aligned, 71 to 16 off)

Steps, each measured with `tools/try_func.py --aligned`:

- `GTE_SET_LIGHT_VA` reading the light matrix's five words through `"m"`
  operands, as `GTE_SET_ROT_V58` (the same instructions): `b->m_34`'s
  reload is then a pseudo of its own and takes the original's `$v0`
  rather than `b`'s dying `$s1` (38 to 32).
- The second `GTE_CFC2(flag, 31)` (after the second projection) into a
  variable of its own. As `flag` it was in `$v0`; in the original it is
  in `$v1`, a local whose register keeps `sxy` out of `$v1`: `sxy` then
  takes `$a1` and the bounds `x0 + 15`/`y1 - 15` the original's
  `$a3`/`$t1` (32 to 24).
- `dy` pinned to `$a1` (with the two above in place; before them it was
  135): 24 to 17.
- `Vector3 *pv = &v;` at the loop's top beside `pr`/`pr2`, passed to
  `VecSub`/`VecShr`: loop hoists it first, the original's `addiu $t7`
  before the two matrices' (17 to 16).
- `(ix & 0xFFFF) + (iy << 16)` (16 to 15).

Tried and not kept: `list = 0` at the top as the original (15 to 35: its
longer life puts it under `pr`/`pr2` again, `$s5` for `$s3`); one
`GTE_SET_IR` asm (the original's three shifts before three moves), with
or without `GTE_GET_MAC` split into three `GTE_MFC2`s (21 to 111: with
both, the order is right but the shifts take `$t0`/`$v0`, and with the
MAC read as one asm the mask loses `$t2`); the IR reads as one
three-output asm (117 to 123); `ix`/`iy`/`iz` read or summed in other
orders (15 to 19); `sxy` pinned to `$a1` (34); `pv` also for
`VecCopyT58` or for the three reads (one instruction longer).

Left at that point (46 off, 15 aligned): `list = 0` at the top (the prologue's order);
the IR shifts interleaved with the moves (`$v1`/`$v0`/`$v1` for
`$v0`/`$a0`/`$v1`) and `sz` in `$t0` for `$v1`; `ix`/`iy`/`iz` in
`$v0`/`$a0`/`$v1` for the original's `$v0`/`$v1`/`$a0`.

Then (46 to 16 off, 15 to 13 aligned): `list` pinned to `$s3` and set at
its declaration, at the top as in the original. That replaces the old
`list = 0;` after the first GTE moves, and the prologue's order is now the
original's. Unpinned at the top it was 35. Set after `b`'s load, the
pinned `list` is 27 off, 15 aligned: the original clears it before `b`'s
load.

From there, not kept: one `GTE_SET_IR` asm with the MAC read as three
`GTE_MFC2`s (20 off, 18 aligned, but 2 opcode runs out of place for 4:
the shifts come before the moves, as in the original, and the shifts and
MAC reads then take `$t0`/`$a0`/`$v0` and `$v1`/`$v0`/`$a0` for
`$v0`/`$a0`/`$v1` both times). The same with the MAC read as a two-output
asm plus one `GTE_MFC2`, with the shifts in named locals, or with
`d = sz + (sx + sy)`: also 18. The sum split around the third read: 387
built. One `GTE_SET_IR` with the MAC read as one asm: 107 (the mask loses
`$t2`). The IR read as one three-output asm: 115. `ix`/`iy`/`iz` read in
the order 9, 10, 11 and/or `(iy << 16) + (ix & 0xFFFF)`: 14 to 17.

Left (16 off, 13 aligned): the IR shifts between the moves (`$v1`/`$v0`/
`$v1` for `$v0`/`$a0`/`$v1`), `sz` in `$t0` for `$v1`, and `ix`/`iy`/`iz`
in `$v0`/`$a0`/`$v1` for the original's `$v0`/`$v1`/`$a0`.

## Group D36c

`MapMarker::Sort` matches (13 aligned to 0), from the form D36b left
untaken: one `GTE_SET_IR` asm for the three IR moves and the MAC read as
three `GTE_MFC2`s (18 aligned, the original's instruction order in the
moves). Then, piece by piece:

- **The IR reads and their sum.** Read in the order 9, 10, 11 and summed
  as `(iy << 16) + (ix & 0xFFFF)`, the order is the original's (0 opcode
  runs out of place) but the registers aren't. The sum's quantity is tied
  to its first operand (the shift's pseudo, dying there), so it took
  `$v1`. With the high half in a variable pinned to `$v1`, the first
  operand is a hard register, which local alloc's `combine_regs` only
  suggests, so the sum ties to the low half's `$v0`; the sum is pinned to
  `$v0` too. Assigned to a hard register, combine merges the copy into
  the `addu` and, seeing the halves' disjoint bits (`nonzero_bits`),
  turns it into an `or`: `OPAQUE` on the high half hides them.
- **The MAC reads and the shifts.** `sy` pinned to `$a0` and the first
  shift (`dx >> 4`) in a local pinned to `$v0`: the shifts then take
  `$v0`/`$a0`/`$v1` and the MAC reads `$v0`/`$a0`/`$v1`, as the original.
  `sx` and `sz` pinned as well make no difference.
- **The comparison in `$v1`.** Unpinned, `d < lim` takes `$v0`. Pinned to
  `$v1`, its set is no longer raised in sched1 (a pin counts as a set of
  the hard register, #1055), and it loses the tie with the store
  `m->m_04 = d` on the hazard rule, so it goes above the store and
  reload's load of `lim` with it (2 runs out of place). A `do { } while
  (0)` just before the store makes the store a barrier (the insn after a
  loop note): the comparison follows it, and the reloads are free to
  schedule as the original's.

Not kept: the sum written into `ix` itself (an `or`); the high half
unpinned with `OPAQUE` and `ix` pinned to `$v0` (also 0, the same count
of workarounds); the high half unpinned and `ix` unpinned (10); the MAC
read as one `GTE_GET_MAC` with the pins (2); the first shift unpinned (8);
`sy` unpinned (4); the barrier after the store instead of before (an
extra `nop`: `lim`'s load right before the comparison).

## Group D43: `Mr3Pic::Draw` (56 to 31 aligned)

Structure first, then one pin:
- **The identity's store order** (56 to 48). The original fills the
  matrix (all ties for the scheduler, so in source order) as each row's
  diagonal, its translation, then the other two from the right:
  `m[0][0], t[0], m[0][2], m[0][1], m[1][1], t[1], ...`. `Ident58` now
  stores in that order.
- **The translation as three moves** (to 55, with the above). The
  original's `addu $s5, $zero, $zero` for the third operand sits between
  the second and third `ctc2`, which one `asm` with three operands
  (`GTE_SET_TRANS`) can't give: `GTE_CTC2(tx, 5); GTE_CTC2(ty, 6);
  GTE_CTC2(0, 7);`.
- **`ADD_PRIM_E` for the three links, the old `do`s gone** (48 to 39).
  The end's mode packet as `p[0] = ...; p[1] = ...; ADD_PRIM_E(ot, p);`
  (the original stores both words before the link); the two `do`s that
  were there and `ADD_PRIM`'s own `do` (a loop for the allocator's
  weights) are what put the faces' loop's registers off. Each link alone
  as `ADD_PRIM_E`, or the stores kept in their `do`s: 49 to 60.
- **The faces' count pinned to `$t4`** like the points' (39 to 31): the
  original uses `$t4` for both counts; with it the faces' pointers take
  the original's `$t5`/`$t3`/`$t6`.

Left (31): the prologue's schedule. The original loads `m_06` right
after `m_04` (before the identity's `0x1000`), where sched1 here puts it
after the screen's loads: `sy`, `m_04`, `m_06` and the mesh then take
`$a1`/`$a3`/`$t3`/`$t5` in the original and `$a3`/`$t0`/`$a1`/`$t3`
here, and through the mesh's register the points' `mfc2`s (`$a3`/`$t3`
in the original, `$v1`/`$v0` here). Tried without effect: the products
and the screen's reads in every order, `m_04`/`m_06` read into locals
first, the identity before the products or in a `do { } while (0)`
(39 to 71). The points' `mfc2`s into function-scope variables (`x`/`y`,
`tx`/`ty`): 31 to 34. The text's sums the other way round: 32 to 33.
Also one instruction counts forever: the points' pointer step `addiu
$t0, $t0, %lo(D_1F800004)` is a relocation in the original's listing
(the scratchpad's symbol), 4 either way once linked. Without the
points' pin, the `d` reset or the `do` around `m.m[0][0] = sx`: 41, 58,
43.

## Group D37

`StartLights::Draw` from 61 to 60 aligned (459 built for 458):

- **The first area's link copy in the `gOt` load's delay slot.**
  D35b's plain `ADD_PRIM(gOt + 1, gPacketNext)` gets reload's
  inheritance copy (`addu $t3, $a2`) but after the table's `addiu`.
  The reason is the `do`'s loop note: `gOt + 1` is expanded inside the
  macro's `do`, so the `gOt` load is the first insn after
  `NOTE_INSN_LOOP_BEG` and a barrier, and in sched2 the copy and the
  `addiu` both hang off it with priority 7 (`-fsched-verbose=5`), the
  copy later by luid. As `ADD_PRIM_E` (no loop notes) the `addiu`
  outranks the copy and the copy fills the load's slot; the step then
  has its own copy into `$v1`, the asm's temporaries are `$a1`/`$a0`
  as the original's. 61 to 60 (94 off by position, 459 built).
- **The last area** the same way (`ADD_PRIM_E`) fixes its copy too
  (458 built) but loses the `do`'s weights, and the whole function's
  registers shift (72). Inside a `do` again with an empty barrier first
  (`do { DELAY_SLOT_BARRIER(); ADD_PRIM_E(gOt + 1, gPacketNext); } while
  (0);`: the barrier is then the empty asm, and the copy outranks
  nothing) the area matches but for its `m_04`/`m_08` loads, which come
  out the other way round (64 aligned, 79 off by position, 458 built).
  The barrier elsewhere (before `q[1]`, before `q[2]`, outside the `do`)
  or a `CLOBBER_REG("$2")`: 62-72.
- **The packet pointer** `p` is one function-scope pseudo, `$t2` in
  every section, where the original has `$a2` (first area), `$a3`
  (grey bar) and `$v1`/`$a2` after the links (reload's copies). Block
  locals per section give the first area its `$a2` and its loads after
  the rectangle's, but the links' reloads then take the free `$t2` for
  `$t3` (the original's `$t2` holds `0x05000000` from the grey bar to
  the box), and the grey bar's registers shift: 79.

## Group D45: `Mr3Pic::Draw` (31 to 6 aligned)

The prologue is the original's now:
- **`m_04` and `m_06` read into the points' `mx` and `my`** (31 to 27
  with `my` alone, 23 with both after the next): the original's `$a3`
  and `$t3` hold them and later the loop's two `mfc2`s. Declared at the
  top and set twice, the loads are no longer birthing insns for sched1
  (not raised), so they stay with the scales' loads, as the original's;
  the mesh then takes `$t5`. `sched1`'s dump (`-fsched-verbose=5`) shows
  the load of `m_06` raised (`7f000001`) before.
- **The mesh's load after `by`'s** (`bx`, `by`, then `s`): the screen's
  `top` before the mesh, as the original (18 to 17).
- **The scales' stores without the `do`, both before the translation**
  (`m.m[0][0] = sx; m.m[1][1] = sy; tx = ...; ty = ...;`): the loop
  note after the old `do` kept the second product's `mflo` above the
  stores. Every instruction is then in the original's place (25
  aligned), only `sx`, `sy` and `ty` in the wrong registers: `ty` (6
  refs over 32 insns) outranks both scales (8 over 66 and 72) in local
  alloc and takes `$a1`. A `do` around each store gives the scales the
  original's registers but puts the barrier back (10).
- **The scales pinned** (`register int sx asm("$6")`, `sy asm("$5")`):
  6. `sy` alone: 13; `sx` alone: 20. Tried for `ty` without a pin: the
  shift in the product's statement, the difference into `y` or `oy`, the
  move's operand written out, `ty` pinned to `$a3` (29-61).

Left (6, all in the text): the four loads of the first line's position
take `vx`/`left` and `vy`/`top` in each other's registers (`$a2`/`$a0`,
`$a1`/`$v0`; the original's `$a0`/`$a2`, `$v0`/`$a1`), and the second
`Font::Draw` reads `m_34` before `gScreen`. Tried: the sums the other way
round, `y` first, `gScreen` in a local, the fields in locals, `bx`/`by`
or `mx`/`my` set again (6 to 52); the second line's sums in `x`/`y` or
through a local `gScreen`: 6.

## Group D46: `StartLights::Draw` (60 to 42 aligned, 94 to 75 off)

- **The first area's packet pointer a block local** (`u_long *pa =
  (u_long *)gPacketNext;` in a block around the area, its link and its
  step): the original's `$a2`, loaded after the rectangle's fields, and
  everything up to the sprites in place: 60 to 54. D37's "block locals
  per section" (79) made every section's local at once; the first
  area's alone is the gain.
- **`r.h--` before `r.w--`**: the original loads `h` first; with the
  first area's pointer local the registers no longer shift (D20f's try
  was 63): 54 to 50.
- **The box's pointer a block local too** (`pb`): the original's `$a2`
  there, and its `0x05000000` store reads the grey bar's register: 50
  to 42.
- Tried, no better: the grey bar's, the outline's, the side's or the
  last area's pointer local as well (alone or together, 42 to 75: the
  grey bar's local takes `$a2` and sched1 hoists its `0x28404040` store
  to right after the load, so the constant is short-lived and
  `0x05000000` gets `$t1`; the links' reloads then take the free `$t2`
  for the original's `$t3`), a local for `0x05000000` from the grey bar
  to the box (CSE folds it: the same code), `0x28404040` in a local at
  the block's top, the grey bar's stores in a `do`, in another order, or
  its pointer loaded before `y` (64-77).

Left: the grey bar's registers (`p` `$t2`, `0x05000000` `$t1`, `w`
`$a3`; the original's `$a3`, `$t2`, `$t1`), the outline's and the side's
copies of the reload (`$t2` where the original's are `$v1`), the links'
temporaries one register off, and the last area's copy after the `gOt`
load's delay slot.

## Group D47: `Mr3Pic::Draw` matches (6 aligned before)

Both of the text's differences were the order the source reads its
fields in:
- **The first line's four loads in block-locals** (`int l =
  gScreen->m_left; int a = o->m_14.vx; int t = gScreen->m_top; int b =
  o->m_14.vy; x = a + l; y = b + t;`): `vx`/`left` and `vy`/`top` take
  the original's registers (`$a0`/`$a2`, `$v0`/`$a1`). One of the 192
  orders tried (the four reads in every order, each sum either way
  round, `y` first or second) matched them; the rest gave 8 to 41
  aligned. Local alloc's priorities tie among the four (two refs each),
  so the order sched1 leaves them in decides.
- **The second line's `left` read into a block-local before the call**
  (`int l = gScreen->m_left;`, then `o->m_14.vz + l + o->m_2C`):
  `gScreen`'s load is then placed between `m_3C`'s and `m_34`'s, as the
  original's. sched1 (backward) takes the raised loads `top`, `left`,
  `vz` in reverse source order. In the call's own expression `vz`'s load
  comes first, so `left`'s is taken just before it and `gScreen`'s
  (raised too) is ready at once and goes below `m_34`'s move; read
  before, `left`'s load comes first and is taken last, and `gScreen`'s is
  ready a cycle later, once `m_34`'s move has gone below it. Tried before it: the four arguments in locals in
  every order (6), `gScreen` in a local set once (6) or set twice (the
  load floats above the `Font::s_flags` store: 8 to 35), `vz` into a
  variable set twice (`m_34` then right, `vz` first: 2 to 18).

No new workaround: the scales' and the counts' pins from groups D19,
D43 and D45 stay.

## Group D49: `StartLights::Draw` (42 to 22 aligned, 75 to 34 off, 458 built)

- **The grey bar's pointer a block local, its colour stored after the
  first point** (`pg[0] = 0x05000000; pg[2] = a; pg[1] = 0x28404040;
  pg[3] = b; ...`, no `do` around the last store): 42 to 25. D46 had
  tried the local with the stores in the struct's order, where sched1
  hoists `pg[1]`'s store up to the pointer's load, and local alloc then
  gives the colour `$v1`. Stored one later, the colour lives to the end
  of the block and takes the original's `$t0`, the pointer `$a3`, `w`
  `$t1` and `0x05000000` `$t2`, and the function's `p` (now the later
  sections' only) takes the original's `$v1`. Found by trying all 720
  orders of the six stores, with and without the `do` (the next best
  27); the orders of the reads and of `a`-`d` (144) change nothing.
- **The last area's link as `ADD_PRIM_E`, its step without the `do`**:
  25 to 23, 458 built; the link's copy into `$t3` now fills the gOt
  load's delay slot.
- **The outline's link as `ADD_PRIM_E`** (the other three links tried
  in all 16 combinations): 23 to 22.
- Tried, no better: the outline's four statements in each order, with
  and without the `do` around `q = p + 6` (24-29 without it); the grey
  bar's `x`, `w`, `y` as plain field reads (any of them, 22-23); the
  box's pointer as the function's `p` (38).

Left: every middle link's temporaries one register lower than the
original's (`lwl $a0`/`sll $v1` for `$a2`/`$v1`, `$a2`/`$a0`, `$a1`/`$a0`):
the original has the next section's first values (the outline's two
constants, the side's constant and pointer copy, the box's
`gGameStatePtr`) in `$v1`/`$a0`/`$a1` across each link, where ours are
born after the asm and local alloc hands the link's outputs the lowest
registers. The volatile asm keeps loads from memory below it in both
schedulers, so how the original's `gGameStatePtr` load got a register
that conflicts with the box link is open. Also the outline's constants
after its pointer and step (the original's before), and two pairs
swapped in the grey bar (the `andi` of `x + 1` and `y - 20`'s add; the
colour's store and `a`'s).

## Group D52: `StartLights::Draw` matches (22 aligned before)

Every step below was found by compiling all the variants of one block
(a script, three builds at a time) on top of the previous step:

- **The middle links with a third, unused output** (`ADD_PRIM58`: the
  link's asm with `"=&r"(_x)` added, which no instruction uses): 22 to
  10. The original's link temporaries are one register up from the
  lowest free ones (`$a2`/`$a0` for our `$a0`/`$v1`): local alloc gives
  the asm's outputs the lowest free registers, and a third output
  occupies the one the original skips. The outputs' order (`_p` first),
  four or five outputs, each link on its own: none better. The two links
  that kept it are the outline's and the box's (with the side's too
  before the table's size below; the grey bar's link is better
  without).
- **The grey bar's link as `ADD_PRIM_E` and the outline's step without
  its `do`** (all 24 orders of the outline's four first statements, with
  and without the `do`, times 19 forms of the grey bar's link): 10 to 4.
  The outline's two constants now come before its pointer copy and step.
- **The box's step without the gGameStatePtr load in between**: 4 to 3
  with a `gs` local read before the step and `ADD_PRIM_E` at the side's
  link (later dropped again, below).
- **The grey bar's `x + 1` and `y - 20` in locals** (`int x1 = x + 1;
  int y1 = y - 20;` before the four words): 3 to 2. sched2 had the mask
  of `x + 1` and the add of `y - 20` tied, and a tie goes to the insn
  later in the block: written inside the expressions, the mask came
  first. As statements, both adds are expanded before the mask and the
  shift. Masked locals (`(x + 1) & 0xFFFF`), casts to `u16`, the
  operands swapped, the words in other orders: no change.
- **The grey bar's stores in the struct's order** again (all 720 orders
  rerun): 2 to 1. D49's `pg[2]` before `pg[1]` was only needed for the
  old schedule.
- **`extern u32 gTrackBoxColours[2];`**, the colour table with its size: a
  match. The box's `lw` of the player index then goes before the
  table's `lui` as the original's (sched1 had the two tied, and the
  load won the tie: "a greater potential hazard"). With the table's
  size, the `gs` local, the box's `do` and the side's scratch output
  are no longer needed. It is two players' colours (`m_16A0` is the
  player). Sizes 4, 6, 8, 16, `int` and `&gTrackBoxColours[0]` don't change
  the order; only 2 does: 8 bytes, within the target's `-G8`, so cc1 flags the symbol small and costs its address one instruction (matching_techniques.md, "Arrays small to cc1 only").

Tried: the link asm without `volatile` (deleted, its outputs unused),
with the packets as `"=m"` outputs (the reloads of gPacketNext come back:
32-51 aligned), `-fstrict-aliasing` (worse throughout).
