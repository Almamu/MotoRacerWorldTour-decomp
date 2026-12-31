# The game's chunk_57: the HUD's messages (#58)

The HUD's per-player state, two of everything (`Hud57`, `Txt57`):
- a message shown to a player for a time, from a table of texts and
  values;
- a player's timers and values cleared;
- how far through the lap the player is, in 4096ths;
- a time written as text (minutes, seconds, hundredths, colour codes);
- a value slid between two others as a countdown runs.

Also a node tree whose missing values come from its parents, and six
globals set or cleared together.

One file, `src/langimg/chunk_57.cpp`, 0x800831BC-0x80085258.

22 functions, all matching (the last, `TrickMsg::Place`, in group D100).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals from `gDashboardBar` on, `-fmove-all-movables` (for
`MapMarker::Draw`'s loop constants; the matched functions build the same
with it).

## Notes

- **A table's entry through a pointer.** `TrickMsg::Show` computes the
  message's address after storing a flag. With `gTrickMessages[k]` used
  directly (as an array or as a scalar), GCC computed it earlier; with
  the entry in a local (`m = &gTrickMessages[k];`) set after that store, it
  matched.
- **A gp global's neighbours, again.** `HudContext::Clear` clears
  `gHudContext` (a gp global) and the four words after it through its
  address, a pointer local (`int *w = &gHudContext;`, chunk_58's
  technique); `HudContext::Set`, which also sets them, is parked on the gp
  store's place.
- **A call's arguments read first.** `CModuleMr3::DrawPauseText` matched with the
  window's two fields read into locals before the call (the permuter).
- **A recursive lookup.** `HudLayout::Get` returns a node's value or, if
  it has none, its parent's; `HudLayout::Inherit` fills a node's missing
  values from its parents.
- **A word stored anywhere.** `RaceGap::SetTime` writes 4-byte colour codes
  into a string at any offset (`swl`/`swr`); a packed one-`int` struct
  gives that. It's parked on its registers.

## Group C, continued

- `RaceGap::Place` went from 15 to 11 off: its rows' addresses written as
  byte offsets (`(u8 *)t + (i << 1) + 4`) give the original's `t + 2i`;
  the width and the texture's width are still in swapped registers.

## The functions

| Function | State | Notes |
|---|---|---|
| `RaceGap::Place` | matches | a text placed in its box |
| `RaceGap::SetTime` | matches | a time written (the colour code pinned to `$t0`) |
| `RaceGap::Slide` | matches | a value slid |
| `RaceGap::Draw` | matches (group D28) | a label and its box |
| `RaceGap::Clear` | matches | a text cleared |
| `TrickMsg::Place` | matches (group D100) | a message placed (the box through a volatile pointer) |
| `TrickMsg::Clear` | matches | a player's HUD cleared |
| `TrickMsg::TrickProgress` | matches | how far through the lap |
| `TrickMsg::Update` | matches | a message's slide stepped |
| `TrickMsg::SetTimer` | matches | a timer set |
| `TrickMsg::Show`, `TrickMsg::SetState` | match | a message shown |
| `TrickMsg::Draw` | matched | a player's message drawn, its value and five stars |
| `HudLayout::Get`, `HudLayout::Inherit` | match | a node's values |
| `HudLayout::Draw` | matches | a screen's labels drawn (group 5, wave 4i) |
| `HudContext::Set` | matches | six globals set (two volatile stores, group 5, wave 4i) |
| `HudContext::Clear` | matches | the globals cleared |
| `CModuleMr3::ProgressGaugeDraw` | matched | the progress gauge (group D94) |
| `Dashboard::Show` | matches | the dashboard |
| `CModuleMr3::DrawPauseText` | matches | a text drawn while bit 8 of the clock is set |
| `MapMarker::Draw` | matches | the map's edge markers (group D32) |

## Group C, continued

- `TrickMsg::Update` (a message's slide stepped by its state at 0x7C) matches.
  Its switch's jump table starts at 0, so `case 0:` is spelled out with
  the default; the zero word after the table (the end of the file's
  `.rodata`, padding for chunk_58's 8-byte-aligned table) is
  `gDashboardRodataPad`, defined after the function.
- `RaceGap::Place` (a text placed in its box) and `TrickMsg::Place` (a
  message set to a texture and placed) store the box's words into shorts:
  written directly GCC narrows the loads to `lhu`; through an inline
  taking an `int` (`Put57`) they're the original's `lw`. Both parked on
  registers (15 and 73 off).
- `Dashboard::Show` (the dashboard) is parked: the original builds the
  dashboard's address for each of its five calls, GCC keeps it in a saved
  register (140 off).

## GPU packets

`RaceGap::Draw` (a label: its image, its text, a box behind it and a
draw mode) is written and parked, 91 off. Its packets come out as the
original's with the draw mode set through a helper on `p + 6` and the
pointer stepped after it ("GPU packets" in the techniques); what's left is
the text measuring before them: the label's x and y in swapped saved
registers and the measured width read back from the stack where the
original keeps it in a register.

## Inline helpers and small symbols

- `Dashboard::Show` (the dashboard): 142 off to 99. The dashboard object
  declared small (`extern int gDashboard;`, passed as `(int *)&gDashboard`)
  makes GCC build its address at each of the five calls as the original
  does, and the frame is the original's 0x28. Moving the calls into inline
  helpers alone changed nothing: a constant address is CSE'd whatever the
  call's origin. Left: the arguments and the race in other saved registers,
  and the warning flags' compares (`sltiu` in the original, `xori` here).

## Group C: more functions

- `RaceGap::Draw` (a label and its box), 91 off to 80: the box's top and
  bottom computed once (`int top = y; int bot = y + r[3] + 6;`) leave the
  label's x with more uses than its y, so x gets `$s1` and y `$s2` as in
  the original (#298's "Saved register order"). Left: the text call's
  arguments in another order and the measured width reloaded from the
  stack.

## The `$fp` pass

`TrickMsg::Draw` draws a player's message: its text, its image with a value
beside it (in the font by its size, and a unit from `CModuleMr3::Text`), then
five stars, those past the score dimmed. In the original's shape; the
stars' test written `if (n >= k)` for the original's branch. Left: the
saved registers. The original keeps `i * 4` twice (`$fp`, and a copy in
`$s3` later reused for the font) and spills only `h->m_84`'s base; here
`i * 4` is spilled instead and the others move along (151 off). A
20-minute permuter run found nothing real.

## Group C: more `$fp` functions

`HudLayout::Draw` draws a screen's labels (`Lbl57`, in `LblList57`'s array,
one bit each in its mask): a label stored at its last place, or placed
again by its two parents (indices of 6 bits, -1 for the screen) and its
alignment flags, its frame (by index, or through a pointer table), its
colour by its timer, then `Font::Draw` with the window's origin. The
packed words are bitfield structs. What helped:
- **Signed 2-bit flags.** The "placed" and "frames through pointers" tests
  are `and` with 0xC0000000 in the original, which a signed `int f : 2`
  field gave (unsigned, GCC shifted).
- **The frames pointer in a local** from the early null test
  (`!(fr = o->m_08)`), used again for the frame: 113 to 103 off.
- **A bit tested in the `if`, the skip in its `else`** (`if ((m >> i) & 1)
  {} else continue;`): GCC tested with `andi` instead of `xori`.
- **The colour's `goto`** past the untimed one and the table in a local
  (39 off), and the clip value written `z2 | z1` (31 off).

Left (parked, 31 off): the original loads the colour table's address
before the timer's test (GCC loads it in a temporary and copies it), reads
a parent's index before the alignment, and has `$v0`/`$v1` swapped in two
tests. A second linker symbol, `gRaceFont0_far`, gives the font table its
`%hi`/`%lo` access where the chunk's other functions read it small.

## Group 5, wave 4

- `CModuleMr3::ProgressGaugeDraw` (the progress gauge) is written and parked, 189 off. It
  draws a line between the gauge's ends (`gProgressGauge`-`gProgressGaugeY1`, along
  x or along y) and, for each racer in the race, a triangle where its
  position puts it along the line (`MULSHIFT(at, len, 24)`). The triangle
  is in the racer's colour, or red for the others, and is shown while the
  clock has the bit of the racer's lap. With both ends the same it calls
  `Display::PlaceProgressGauge` instead. The racers are `Field57`'s (`g->m_378`), so
  `Rider57` gained the fields at 0x10, 0x14 and 0x38. Each packet's link and
  bump are in their own branch (`ADD_PRIM57_E`, then `gPacketNext += n`):
  the original copies the packet pointer before a cross-jumped bump, and
  with the bump after the `if` GCC loaded the pointer again. What's left is
  the loop's registers. The original reaches the racers' fields through
  three pointers (+0; +0x10, with +0x38 and +0x43 off it; +0x14) and runs
  out of saved registers, so it loads the colour table's address and -1 in
  the loop and spills x0's low half. GCC strength-reduces five pointers
  and hoists the table's address. A pointer to the fields at 0x10 doesn't
  change that, and neither do a `do` loop, a decrementing pointer or
  `-fno-move-all-movables`.

## Group 5, wave 4

- `HudContext::Set` from 6 off to 4: its `$gp` store written after `w[3]`.
  `-dS` shows why it moves: the scheduler works from the block's end and
  the arguments' loads (`lw 0x10($sp)`, `0x14($sp)`) depend on the stores
  through `w` (they may alias), so those stay before the loads; the store
  to `gHudContext` itself doesn't alias them and is free to go later, and it
  goes into the loads' delay. A `volatile` store, an `asm` barrier before
  or after it, `w[0] = a` (CSE turns it back into the `$gp` store), `w`
  through an array alias of the symbol or an integer cast, the last two
  arguments read into locals first: all 6 off. A permuter run found
  nothing.

## Group 5, wave 5

- The per-function flag sweep (each parked function compiled with each of
  `-fno-gcse`, `-fno-rerun-cse-after-loop`, `-fno-cse-follow-jumps`,
  `-fno-cse-skip-blocks`, `-fno-regmove`, `-fno-schedule-insns`,
  `-fno-schedule-insns2`, `-fno-strength-reduce`,
  `-fno-expensive-optimizations`, `-fno-caller-saves`, `-fno-peephole`,
  `-fno-force-mem`, `-fno-thread-jumps`, `-fno-delayed-branch`,
  `-fno-rerun-loop-opt`, `-fno-defer-pop`) found nothing for this chunk:
  `Dashboard::Show` 99 to 80 with `-fno-schedule-insns` is the only large
  change, and the original is scheduled.
- `HudContext::Set` (4 off): no flag fixes it. The scheduling dumps
  (`--cflags="-dS -dR"`, written to the repo root) show why the small
  global's store drifts: both passes schedule backwards, and in the second
  the stack arguments' loads depend on every store through `w` before them
  (after reload, `$v0`'s base is unknown), while the `$gp` store depends on
  nothing and goes wherever the list puts it. The original's has the loads
  after `w[1]` and `w[2]` only and the `$gp` store before them, so its first
  pass's output had another order. `w` stepped (`*w++`), set twice, a
  volatile `w`, `(&gHudContext)[i]`: 20 off and more.
- `TrickMsg::Place`: 73 to 61 off with a greedy `tools/sweep.py swap` run
  (`tw` cleared after `th`, three of the stores in another order).

## Group 5, wave 7

- `CModuleMr3::ProgressGaugeDraw` (189 off): the per-function flag sweep (#428's method:
  about thirty `-f` flags, `-O1`, `-mno-split-addresses` and GCC 2.95.2)
  gives no drop worth a cut; most flags make it worse.

## Wave 4g: register priorities from the dumps

- `RaceGap::Place`: 11 to 10 off (`tw = 0;` just before the `if (tex)`,
  `th = 0;` before it as in the original). The priorities say what's left:
  the rows' `2i` ($a2) first, then the texture's width (5 refs over 18
  insns, 5556) before the width (6 over 42, 2857), where the original has
  the width first. The width needs two more weighted references and the
  texture's width none: a `do { } while (0)` around the max gives each
  two (19 off), around the `Put57`s it changes the blocks.
- `HudContext::Set` (4 off) is the scheduler, not registers: the gp store
  `gHudContext = a` goes after the `w[]` stores because GCC thinks it can't
  alias them (in-struct against a scalar). Writing the first store through
  a pointer (`t = w + 1; *t = b;`) folds it to a `$gp` address instead.

## Group 5, wave 4i

- A sweep of the parked functions of chunk_57 to chunk_74 for globals the
  original loads split (`lui $rX` then a load `%lo(...)($rX)` into another
  register) but our C declares as scalars found one: chunk_57's
  `D_800CC0A4` in `TrickMsg::Draw`. As `extern u8 *D_800CC0A4[]` read as
  `[0]` it's still 151 off (the function's shape is what differs). No
  parked function in the range declares as an array a global the original
  loads with one register.
- `HudContext::Set` matches: the gp global's store and the first table
  store both through volatile lvalues (`*(volatile int *)&gHudContext = a;
  ((volatile int *)w)[1] = b;`), which keeps the scheduler from moving the
  first after the others. Only one of them volatile is 6 off.
- `HudLayout::Draw` matches (31 off before), from five changes, each found
  by a small sweep over the last one:
  - the colour table declared small (`extern int gHudColours;`, read
    through `&gHudColours`). The original builds its address with one `la`
    in place; as an array GCC split it and hoisted the `lui` into a saved
    register (31 to 88 alone, as the branch layout was still wrong).
  - the timer's two outcomes laid out as the original's: the untimed
    colour falls through and jumps to `have:`, the timed one sits after it
    behind a `goto c1` (88 to 11).
  - the colour looked up into a new variable (`rgb = tab[c] & 0xFFFFFF`),
    not into `c` again (8).
  - the frames' table indexed as `(char *)fr + (k << 2)` (7).
  - the colour fields as `int c1 : 5`, read masked (`& 0x1F`). GCC then
    extracts c1 with `sll`/`srl` like the original, where a `u32` field
    gives `srl`/`andi` (5).
  - one variable `p` for both parents' indices, the second read before
    `ay` (0). With `py` its own variable it took `$v0`, not the
    original's `$v1`, in either order.
- A second sweep of chunks 57-74's parked functions declared each array
  they address (`addiu %lo(T)`) small (`T[2]` of ints, `[8]` of bytes),
  the trick from chunk_49 and chunk_46. Nothing matched; the best results
  were `MenuConfigurationShow` (51 to 48, `gPadLayouts`), `MapMarker::Sort` (212 to
  209, `gMapDistanceShifts`) and `CardUpdate` (826 to 820, `D_800B7BFC`).
  None of these was committed.

## Group 5, wave 7

- `RaceGap::SetTime` (a time written) from 72 off by position (12 aligned) to
  3, registers only: the time copied into a local before its sign test
  (`a = v;`, after the `m_00` store) takes `$a0`, the call's argument, as
  the original's; and the minutes read into a local (`mins = m;`) before
  the colour's store and used after: `m`'s address went to
  `TimeSplit`, so GCC reloads it after any store through `p`, where
  the original's load comes before the `swl` (and into `$a1`). Left: the
  original stores `-0xFF` through `$t0`, GCC through `$v0`; the constant in
  a variable, at the top or in its block, written as `0xFFFFFF01`, or a
  permuter run (2,600 iterations): no closer.

## Group 5, wave 8

A greedy `tools/sweep.py` pass (ranked by the aligned count since #534;
each kept swap checked to keep the meaning):

- `RaceGap::Draw` from 80 off (57 aligned) to 63 (50): five statements in
  `do { } while (0)` (the box's `left`, two corners, the draw mode, `ot`)
  and `p = (u32 *)gPacketNext;` above the `ADD_PRIM57` that only reads it.
- `Dashboard::Show` from 99 off (34 aligned) to 67 (28): the scale's call
  and the warning's flag in `do { } while (0)`, and two pairs of stores to
  different globals swapped.
- Nothing for `RaceGap::Slide`, `TrickMsg::Place` (no change in either count).

## Group 5n

- `RaceGap::SetTime` (3 off): local alloc's dump (`-dl`) has the colour code
  as a local pseudo of its block (`(set (reg 106) (const_int -255))`, then
  the unaligned store `movsi_usw`), and nothing else live there; it gets
  `$v0`, the first free register. The original's `$t0` would need `$v0`
  to `$a3` taken, or the constant to be a global pseudo. Not given by
  the store through an inline taking the colour, a local `k = -0xFF`,
  `*(p += 4) = c`, a second pointer, or `0xFFFFFF` through the colour's
  `(col << 8) | 1`. A 10-minute permuter run found nothing.
- `RaceGap::Place` (10 off): `if (tw > width)`, `tw = 0` before `th = 0`
  or after `fh`, `width += 0` after the max: 10 to 11. `do { } while
  (0)` around the width's two uses in the placement (to raise its
  weight): 16 to 20.

## Group 5o, wave 4

- `Dashboard::Show` matches, from 28 off aligned. Three changes: the racer,
  its race flag and its physics (`r`, `a`, `b`) read before the position's
  call `Dashboard::SetPosition`, not after (the original loads them into the slots
  before that `jal`, so x and y die there and `a` and `b` reuse their
  saved registers: 25 aligned, registers only); the else arm's gear read
  into an `int` of its own before the store to the short (stored straight
  it was `lbu` and two shifts; through the if arm's `g` it raised `g`'s
  priority above `warn` and swapped `$s2`/`$s3`: 15); and the warning flag
  as `warn = 1; if ((t & 7) < 3) warn = 0;`. The `sltiu` after the `slti`
  is that branchless if; every expression form (`!(a < b)`, `== 0`, `^ 1`,
  `?:`) combines into `slti` + `xori`. Both `do { } while (0)`s of the
  earlier sweeps were no longer needed.
- `RaceGap::Slide` matches, from 42 off aligned. The frame's time read
  into an `int` before it's subtracted from the short countdown (`int d =
  gTimerFrameMs; t->m_58[i] -= d;`; subtracted straight, GCC narrows the
  global's load to `lhu` where the original has `lw`), and the first
  slide's fraction computed in `n` in place: `n -= 2800; n = (n << 12) /
  300;` (the original's `addiu $a1, $a1, -0xAF0` and the quotient back in
  `$a1`). With the fraction in a fresh local the two slides' tails came
  out the same and were cross-jumped into one (13 aligned); the second
  slide keeps its fraction in a local (`int q`), as `n` it is 16 off.
- `TrickMsg::Place` (61 off, 50 aligned): the stores in the original's
  order (`m_08`, `m_04`, `m_10`, ... in the first arm; `m_08`, `m_04`,
  `m_18`, `m_1C` in the second): 61 aligned, the swaps the earlier sweep
  kept are better. The original adds the row's offset to `h` (`addu $a0,
  $t2, $a2`, `h` first) where ours adds `h` to the offset; one pointer
  `short *p = (short *)h + i` for all the stores computes it once (92
  aligned), where the original recomputes it in each arm.
- `RaceGap::Draw` from 50 off aligned to 25. The measured width is an
  `int`, not a `short`: the original adds and compares it unextended and
  sign-extends it only where it's packed (`XY57(left + (short)w, ...)`;
  44). Then two swaps from `tools/sweep.py` (the first packet's `p` read
  after its `ADD_PRIM57`, `p += 2` before the second; 33), the `left = x`
  and two of the earlier sweeps' `do { } while (0)`s dropped (31, 25 with
  the last), and the width read into `v` and copied into `w` with a dead
  `v = 0;` at the end of the block (#558's rule; the original's `lh $v0`,
  `addu $t1, $v0`; 27, then the new width written to `r[2]` and `w`
  separately: 26). Left: the sum taken from the copy (`$t1`) where the
  original adds the read (`$v0`), the text call's arguments in another
  order, and the draw mode's pointer `p + 6` in a register of its own
  (one instruction more). Writing the mode's two words around `p += 6`, or
  `p += 6; SetDM57(p, ...)`, is worse (33).

## Group 5p, wave 4

- `RaceGap::Draw` from 25 off aligned to 23: the box's bottom (`y + r[3]
  + 6`) computed before the packet's pointer is read and its first two
  words stored. `r` is a stack array whose address went to the text call,
  so a store through `p` may change it, and its load can't move above the
  stores; the original loads `r[3]` before them. Left: the load one slot
  late still (after the pointer's `lui`/`lw`, the original's comes
  first), the sum from the copy, the call's arguments. Tried and not
  kept: the draw mode written as `p[6] = ...; p += 6; p[1] = ...` (the
  original's shape exactly, `sw` to 0x18 then `addiu` 0x18) with the tail
  in a pointer of its own (28 off where the kept one is 39, but 27
  aligned: the tail's pointer, `ot` and the asm's outputs then come out
  in `$a1`/`$v0`/`$a0` where the original has `$v0`/`$v1`/`$a1`); the
  width's compare written five other ways; `v` declared before `w`; the
  text call's arguments through locals (no change at all).
- `TrickMsg::Place` (50 aligned), looked at: the original's `w` (the box,
  `$a3` on entry) is copied to `$t0`, the register of `i * 4`, after that
  product's last use, so its pseudo starts there, not at the entry; ours
  is live from the entry and takes `$t1`, which moves `fh`, `tw`, `th`
  and `d` up one register. A local copy (`Box57 *w = w0;` set later) is
  propagated away by CSE (no change).
- `TrickMsg::Draw` (48 aligned), looked at: the original computes `i * 4`
  once into `$fp` and copies it to `$s3` in the first test's delay slot,
  the copy used only for the second read of `h->m_7C[i]` (then `$s3`
  becomes `f`). Ours spills `i * 4` instead. No flag gives the copy
  (`-fno-gcse` 88, `-fno-rerun-cse-after-loop` 46, others unchanged).

## Group 5u

- `RaceGap::Draw` (23 aligned): the draw mode's packet is built off a copy
  of the reloaded packet pointer, stepped in place (`addu $v0, $t2`, `sw
  0x18($v0)`, `addiu $v0, 0x18`, `sw 4($v0)`); ours steps a second
  register. Twenty forms of the end (the step before or between the two
  stores, the link through `p` or the global, the table entry read
  before or after) give 22 at best (the wave 8 form in its `do { } while
  (0)`, with `ot` read where it's used and the link through `p`): not
  committed.
- `RaceGap::Place` (10 off): the call's result in a variable of its own,
  copied into `width` just before `if (tex)` (where the original copies
  it, `addu $a3, $v0` in the branch's delay slot): the copy stays, but in
  a third register (`$t1`, then `$t0`), 13 aligned.
- `CModuleMr3::ProgressGaugeDraw` (156 aligned): the original's loop steps three pointers
  (`$t5` the racer, `$t4` its 0x14, `$t3` its 0x10, all `-0x568`) and
  reads 0x38 and 0x43 off the 0x10 one (`lw 0x28($t3)`, `lb 0x33($t3)`):
  loop combined those two address givs into the 0x10 giv. Ours has a
  giv per field (five pointers). `int *q = &r->m_10;` and the four reads
  through it: no change (CSE folds `q` back into the addresses, so loop
  sees the same address givs); `q` through an empty `asm` is worse.

## Group 5v

- `CModuleMr3::ProgressGaugeDraw` from 156 aligned to 94. The lap's two positions read
  into locals before the test (`at = r->m_10; int at2 = r->m_14;`, then
  `bit = 1 << -at; at = at2;` in the branch), as the original loads both
  there: 146. The second read as `f->m_2E8[i].m_14` instead of through
  `r`: 94 (the rest of the loop's saved registers line up), though it
  makes an index giv (`i * 0x568` stepped in `$t4`) where the original
  steps a pointer. The `-dL` dump shows why the original's `+0x10`
  pointer also serves 0x38 and 0x43 and ours doesn't: each field's
  address giv has `add (plus (plus f 744) off)`, and `express_from`
  can't relate two of those nested forms, so no address giv combines with
  another (only `r` itself with `m_00`). Not found: a form whose adds
  nest so that 0x38 and 0x43 are `m_10`'s plus a constant. A `Pos57 *q
  = (Pos57 *)&r->m_10;` (fields at 0, 4, 0x28, 0x33) or `u8 *q` is folded
  back by CSE (146) or, through `int *` with byte offsets, isn't a giv at
  all (171); every mix of `r`, `q` and `f->m_2E8[i]` for the five reads
  is 94 at best; reading all five into locals in any order (120 orders)
  is 138 at best.

## Group 5v, second batch

- `MapMarker::Draw`: `--fields` showed the original with twice the links
  (`lwl`/`swl 0x2` 4 and 8 against 2 and 4) and two `sw 0x14`: it links
  each marker's two packets in each arm of the triangle's `if` (the tails
  aren't cross-jumped), and stores the draw mode's tag before stepping the
  pointer (`SetDM57(q + 5, ...); q += 5;`). Written that way the fields
  are the same and it's 272 instructions (the original's 271), 165 to 164
  aligned. Left: the original keeps `a`, `me` and `s` in saved registers
  (`$fp`, `$s6`, `$s7`) and reaches the markers through three pointers off
  `gMapMarkers`, `+8` and `+0xC` (`D_800CBD70`, `D_800CBD74`); indexing
  `gMapMarkers[k]` instead of `m++` gives symbol-based pointers but more of
  them (204 aligned).
- `TrickMsg::Draw` from 48 aligned to 30, a greedy `tools/sweep.py` pass:
  the image's height added in its own statement (`y = y + 3; y +=
  *gRaceFont1;`), the stars' row read after their count, and their
  `gSpriteLevel = 0x80;` in a `do { } while (0)`.
- `TrickMsg::Place` from 50 aligned to 37 (greedy: `th = 0;` after `tw`,
  two `Put57`s in `do { } while (0)`, and the bottom's store after the
  left's in both placements). `RaceGap::Draw`: nothing better (23).

## Group 5v, third batch (greedy `tools/sweep.py` passes, each swap read)

- `CModuleMr3::ProgressGaugeDraw` 94 to 78 aligned: the mark's colour word and first
  corner stored after their neighbours, the second arm's colour word in a
  `do { } while (0)`. `RaceGap::Place`: nothing better (10).

## Group 5w

- `TrickMsg::Draw` matches. `tools/regprio.py` showed the copy of `i * 4`
  (the original's `$s3`) spilled, and `f` (`int f = 1;` at the top of the
  image's block) live across it; `f = 1;` moved into the branch that uses
  it (before `IntToStr`) let the copy have a register (30 aligned,
  but 144 to 32 by position). Then: `y += 3 + *gRaceFont1;` in one
  statement (two references fewer for `y`, so `f` comes before it and
  takes `$s3`, `y` `$s4`: 9 aligned); `D_800CC0A4` declared as an array
  and read as `[0]` (its address loaded split, `lui $a0` then `lw $s1`)
  with the stars' count read after the image (`x`, `y`, `img`, `n`): 1;
  the font as `*(int *)((char *)&gRaceFont0 + (f << 2))`, `f << 2`
  before the table's address: 0.
- `TrickMsg::Place` 37 to 32 aligned: the rows as byte offsets
  (`(u8 *)h + (i << 1) + 0x08`, as `RaceGap::Place`'s) give `h + 2i` in
  the original's operand order. The original stores in field order
  (`m_08`, `m_04`, `m_10`, `m_18`, `m_1C` when `c`; `m_08`, `m_04`,
  `m_18`, `m_1C` when not); written so, the stores come out in order but
  the registers move (61 aligned): the original copies `w` to `$t0`
  after `i * 4` (block-local, `$t0`) dies, ours keeps `w` out of `$t0`
  and `$t1` (its conflicts in `-dg` include both).
- `CModuleMr3::ProgressGaugeDraw` (78 aligned), the racers' loop read with `-dL`: the
  index's multiply by 0x568 is a chain of shift-and-add givs, and each
  field's address a giv of its own (`r`, `+0x10`, `+0x14`, `+0x38`,
  `+0x43`: five pointers; the original has three, with `+0x38` and
  `+0x43` as `0x28` and `0x33` off the `+0x10` one). With the racers'
  base in a local (`Rider57 *rs = f->m_2E8;`) the count drops to 257
  (the original's 255) but the registers move (133 aligned); the two
  fields through a `u8 *q = (u8 *)&r->m_10` are the same insns (CSE folds
  the offsets back). `q` as its own giv (`pos + i * sizeof(Rider57)`,
  `pos` the first racer's `m_10`) keeps `(plus (reg pos) 40)` but the
  giv isn't replaceable (used after the colour's branch) and doesn't
  combine. Not committed.
- Greedy `tools/sweep.py` passes (3 rounds each) on the big parked
  functions of chunks 58 to 64 found nothing better: `Anim::DrawKind1`
  (163 aligned), `Anim::DrawKind1Lit` (177; its only finds by position swap
  `GTE_AVSZ3_W()` after the `mfc2` of OTZ, which changes what it reads:
  rejected), `Backdrop::DrawFace` (122), `SceneLayer::Draw` (145),
  `StartLights::Draw` (119).

## Group 5x

- `CModuleMr3::ProgressGaugeDraw` (78 aligned) with `-dL`: the `+0x10`, `+0x38` and
  `+0x43` fields are three DEST_ADDR givs, and the racer pointer `r` the
  only DEST_REG one; loop.c's `combine_givs` won't combine others into a
  DEST_REG giv used once, so none combine (the original's `0x28` and
  `0x33` off the `+0x10` pointer look like a DEST_REG giv with three uses).
  `int *s = &r->m_10;` (or `&f->m_2E8[i].m_10`) with the three fields
  through it is the same code: CSE folds `s + 40` back into `r`'s
  address, and `s` is then a giv used once. `s` as a pointer of its own
  stepped by `sizeof(Rider57)` in the `for` (a biv): 137 aligned (257
  built); the fields then hang off the `+0x43` giv (`-0xB($t0)` for
  `m_38`). With `m_14` through it too (`s[1]`): 255 built, 166 aligned.
  A racer pointer decremented in the `for` (`r--`): 137, and with `m_14`
  through it 156. Not committed.
- `TrickMsg::Place` 32 to 23 aligned (111 built, one more than the
  original). The original loads `gRaceFont1` (`d`, `$t6`) and copies `w`
  before the first store; ours did both after it, so `d`'s life was
  shorter than the colour flag `c`'s (both global; `tools/regprio.py`:
  `d` 870 above `c` 652) and they swapped registers. Moving `d`'s read
  earlier changed nothing: as a scalar at a fixed address its load may
  move past the stores into the HUD (chunk_58's `StartLights::Init`, the
  techniques doc). Read as an array element (`extern u8 *D_800CBD5Ca[1]
  asm("gRaceFont1");`) it stays before them and the top block is the
  original's (26 aligned); `*d + 3` in a local of its own (`int e = *d +
  3; y = th + e;`) gives the sum's order (23). Left: the two arms' store
  order and the row pointer's copies. The field-order arms on this base
  are worse (49 to 51), and the greedy pass's two `do { } while (0)`s
  are still needed.
- `RaceGap::SetTime` (3 off): the original's `-0xFF` is in `$t0` with
  `col << 8` computed again after the block (the `sll` in the branch's
  delay slot is reorg's copy from the target in both). `col <<= 8;`
  before the test (or `int cw = col << 8;`) moves the shift into `$s1`
  (6 aligned); the constant in a local of its own changes nothing.

## Group 5y

- `RaceGap::Place` matches. The text's width from `Font::TextWidth` in a
  variable of its own (`sw`), used by the centring (`(tw - sw) >> 1`) and
  copied into `width` only after `m = w->m_4C;`, just before the max
  (`width = sw; if (width < tw) width = tw;`): 10 to 1 aligned, the width
  and the texture's width now in the original's registers (`$a3`,
  `$t0`). The copy just before `if (tex)` (wave 8) was 13. The last one,
  the two clears' order: `tw = 0; th = 0;` before `fh`'s read (as the
  original clears `$t0` then `$t1`).
- `TrickMsg::Place` (23 aligned, 111 built): the extra instruction is a
  load-delay `nop` in the `c` arm (`lw 0xC($t0)` then `nop` then the
  `+ 1`), where the original fills the slot with the row pointer's copy
  (`addu $a1, $a0`). All 120 orders of the `c` arm's last four stores,
  each with or without one `do { } while (0)`: none better than 23 (the
  original's field order 08, 04, 10, 18, 1C is 49 to 52; 08, 10, 04, 18,
  1C with the `do` on 04 is 110 built, 32 by position but 27 aligned);
  the row as one `short *r` 31 to 36. `swap`/`dowhile` sweeps: nothing.
- The aliasing sweep (each scalar global a parked function reads, read as
  an array element `G_a[0]`, one at a time and all together): no change
  in `TrickMsg::Place` (already done) or `MapMarker::Draw`; `RaceGap::Draw`'s
  `gPacketNext` 23 to 25.

## Group 5z

- `TrickMsg::Place` from 64 off by position (111 built) to 33 (110, the
  original's length), still 23 aligned: in the c arm the 0x18 and 0x1C
  stores go through an inline `Set57(short *p, int a, int b)` given the
  row (one pointer for both, the second store's a copy of it as the
  original's `addu $a2, $a1`), after the 0x08, 0x10 and 0x04 stores, and
  the c arm's `do { } while (0)` goes. Swept: `Set57` for each pair of
  the c arm's stores (0x04/0x1C, 0x04/0x18, 0x18/0x1C), given the row or
  the pair's first field, with the other stores in every order (144);
  a three-store inline (0x04, 0x18, 0x1C) in each order, with direct
  `p[k] = a` stores or a nested one-store inline (108 built: the copies
  are tied away). Left: the original's 0x04 and 0x18 through one copy of
  the row (`$a1`), ours 0x04 through a copy of the 0x10 store's pointer.
  The else arm: `Set57` (0x18, 0x1C) one instruction short (22 aligned),
  a `Pair57` for 0x04 and 0x1C or the plain stores in all 24 orders no
  better than the do-block (23).
- #701's pattern (a call's result in a variable of its own): no change
  in `RaceGap::SetTime` (the result of `TimeSplit` or each
  `IntToStrPad` in its own variable; the second's 3 to 31 off) or
  `MapMarker::Draw` (`MapMarker::Sort`'s result copied into `list`).

## Group 5aa

- `TrickMsg::Place` (23 aligned): #707's nested inlines tried, all worse.
  An outer inline storing 0x04 (and 0x10) and then calling `Set57` with
  the same row (31 aligned, 107 built); `T3(row, a, b, c)` storing 0x04
  and 0x18 directly and 0x1C through a one-store inline, or calling a
  two-store inline (32, 109 built); the values computed in the inline's
  body from `w`, `tw`, `fh` instead of passed in (37, 108 built); the row
  in a named local (32 to 36, 107 built); 0x04 through a one-store
  inline taking the row (33). The original computes each value after the
  previous store (an inline's arguments are all computed before its
  body), so the stores look like separate statements in the order 0x08,
  0x04, 0x10, 0x18, 0x1C; written so, the registers move everywhere (42).
- `RaceGap::SetTime` (3): the `-0xFF` in a local of its own, as `~0xFE`, or
  as a `UInt57` copied whole: no change (the copy is 27 aligned).

## Group 5ab: workarounds in matched functions

- `HudContext::Set`: the two volatile stores are gone. `gHudContext` is
  declared `extern int gHudContext[1];` (the six words, declared with one
  so they stay small and `$gp`-relative) and stored as `gHudContext[0] =
  a;`, `w = gHudContext`: an array element may alias the stores through
  `w`, so the scheduler keeps it first (a scalar at a fixed address it
  took for one they can't reach). `HudContext::Clear` and the gauge still
  match with the array.
- `TrickMsg::Draw`: the stars' `do { gSpriteLevel = 0x80; } while (0);` is
  gone: the store is in both arms with the other colour field
  (`gSpriteMode = 0; gSpriteLevel = 0x80;` / `= 4; ... = 0x80;`), the pair
  the file sets together elsewhere. Its two references weigh the constant
  as the `do` did. Bare after the `if`: 16 off; before it, or with
  `n >= k ? 0 : 4`: 19.
- Left: `gRaceFont0_far` (`HudLayout::Draw`'s `%hi`/`%lo` font table, a
  second linker name). The chunk's other functions read the same table
  small through `$gp`, and one translation unit can't declare it both
  ways. That looks like the original's file boundary, not a codegen trick.

## Group 5ac: the permuter at -j1

- `RaceGap::SetTime` (3 off; base score 15): 35 minutes, 28,000 iterations,
  nothing below the base.
- `TrickMsg::Place` (23 aligned; base 1990): 35 minutes, 20,000
  iterations; its best (1790) reads `w->m_28` once into a local for the
  c arm's two stores, but that is 38 aligned by try_func's count wherever
  the read goes (before `fh`, in the arm, at the top), so not kept.
- `RaceGap::Draw` from 23 aligned to 22 (39 to 30 by position): the
  permuter's best (935 to 775) used the packet pointer from before the
  first `ADD_PRIM57` instead of reading `gPacketNext` again after it (the
  asm doesn't change the global); written plainly, the second `p =
  (u32 *)gPacketNext;` goes. The rest of its change (a copy of `left`) is
  noise. 30 minutes, 20,000 iterations.

## Group 5ad: the permuter at -j1

- `RaceGap::Draw` from 22 aligned (30 by position) to 16 (23): a
  35-minute run from the Group 5ac base (26,000 iterations, base score 835 to 745)
  took the font's slot by address into a local first (`int *f =
  &(&gRaceFont0)[l->m_00[i]];`, then `*f` as the text call's first
  argument), which puts the call's arguments in the original's order.
  Reading the font itself into a local instead is no change (22).
- `RaceGap::Draw` (16 aligned): a second 35-minute run from that base
  (26,000 iterations, base score 745) found nothing below it; its only
  ties were noise (`r[2] = 2;` before the width's sum, a copy of the
  packet pointer).
- `RaceGap::SetTime` (3 off, `-0xFF` in `$v0` where the original has `$t0`):
  the constant in a variable (set at the top, at the block's start or
  just before the store) or written `(-1 << 8) | 1` is the same 3: GCC
  propagates it into the store. A variable `-1` shifted at the store is
  5 aligned.

## Group 5ae

- `RaceGap::Draw` (16 aligned), one more idea round by hand: the width's
  maximum with its sum in a local (before or after the copy), split
  (`n = m * 2; n += v;`), stored after the copy, or read as `w` first
  (with or without the dead store): 16 to 36; the box's bottom split,
  read first, or its height in a local before or after `left`: 16 to 38.
  No new base, so no permuter run.
- `TrickMsg::Place` (23 aligned): the products-in-stores and split ideas
  (`fh * 5` in a local in either arm, the 0x18 store's value split, `y`
  split), the else arm in field order (plain, or 0x18 and 0x1C through
  `Set57`: 22 aligned but one instruction short), and nested inlines for
  the row's copies (`Put57` of 0x04 then `Set57`, or a row pointer
  local): 22 to 44. Not committed.
- `CModuleMr3::ProgressGaugeDraw` (78 aligned; base score 4525): a 35-minute `-j1` run
  (16,200 iterations, best 3930) read the second lap position through a
  pointer to the racers' array (`(*rs)[i].m_14`, 133 aligned) and
  computed the default `y0 - (w >> 1)` before the side's tests; the
  default first in either arm or both (`y = y0 - (w >> 1); if (side &
  0x100) ... else if ...`) is 165 to 166. Nothing kept.

## Group 5af: siblings

- `TrickMsg::Place` (23 aligned): the sibling is `RaceGap::Place` (already
  ported). The original's else arm stores 0x08 through the row, 0x04
  through a copy of it, 0x1C through a copy of that copy and 0x18
  through a second copy, which looks like nested inline helpers; an
  inline for 0x04 then 0x1C (with or without 0x18), or the four stores
  in field order (0x08, 0x04, 0x18, 0x1C), all lose the copies (108 to
  109 built, 27 to 44 aligned).
- `CModuleMr3::ProgressGaugeDraw` (78 aligned): no matched sibling (`Display::PlaceProgressGauge`,
  its other half, is parked in chunk_56). The original's racer loop
  steps three pointers (+0, +0x10 also used for +0x38 and +0x43, +0x14);
  reading any of the fields through `f->m_2E8[i]` instead of `r` (all 63
  mixes) is unchanged or worse (CSE merges them), and a pointer loop
  (`r--` in chunk_33's style) is 137 to 156.
- `MapMarker::Draw` (164 aligned): the original's markers loop uses three
  bases (`gMapMarkers`, `+8`, `+0xC`, with `m_04` at -8 off the last), the
  shape of `gMapMarkers[k].field` indexing; written that way (fields
  through `gMapMarkers[k]` or `m = &gMapMarkers[k]`) GCC makes four bases
  and spills more: 204 to 216.
- `RaceGap::Draw` (16 aligned): no new sibling; its image call, font
  setup and packets are already in the shapes chunk_51 and the other
  chunk_57 text functions use.

## Group 5ag (long permuter runs)

90 minutes each at `-j4` (the last half of `TrickMsg::Place`'s at `-j3`):
45 with the default weights, 45 with the junk passes off and
reordering raised (`--keep-prob 0.4`).

- `RaceGap::SetTime` (3 aligned): 62.6k + 95.9k iterations, ties only: the
  colour code -0xFF through the dead time copy (`a = -0xFF;
  ((UInt57 *)p)->v = a;`) moves it to `$a0` (the original's `$t0`);
  through `mins` it's 3 too, `v` 5, `sec` or `cs` 65.
- `RaceGap::Draw` (16 aligned): 83.0k + 66.0k iterations. Better scores
  (645 to 705, base 745) from the image table read into a local, the
  packet pointer read into a local before the box's bottom or before the
  first `ADD_PRIM57`, `ot = D_800CBDC0; ot++;`: each written plainly is
  still 16; the best also drops the two stores to `D_800C8C70`, which
  isn't the same function.
- `TrickMsg::Place` (23 aligned): 33.1k + 62.9k iterations. Best 1790
  (base 1990): `w->m_28` read into a local before the font's height; as
  C, before or after that line, it's 38.

## Group D7: reading the dumps

- `RaceGap::SetTime` (3 aligned): `tools/localalloc_trace.py` shows the
  `-0xFF` as the only quantity of its block (`q=0 reg=106 life=[2,4)
  tried=[0,7) -> $v0`), the `' '` after it (tried [9,21)) not
  overlapping. Local alloc can only give it `$t0` with `$v0` to `$a3`
  all held in that block, and no hard register is live there; so in the
  original the constant was most likely a global pseudo (live outside
  the block), and global alloc's first pass takes a register already
  used in the function and not preferred by a conflicting pseudo, its
  second the first free one. Neither gives `$t0` unless `$v0` to `$a3`
  conflict with it, which needs a value live from the arguments' copies
  at the top (where `$a0` to `$a3` are live) to the block. CSE and GCSE
  fold a constant set at the top into the store (group 5ab), so it isn't
  a plain constant variable. Not found.

## Group D9

`MapMarker::Draw` (164 aligned, unchanged). #920's lead, `x` as a `u16`
(154, 153 with one `ADD_PRIM57` as a block), gives the same results,
since `x` only reaches the packets through `XY57`'s `& 0xFFFF`. It isn't
the original's shape, though. The original sign-extends the bitfield
(`sll 10`, `sra 22`) and masks each use separately (`andi` for `x - 6`
and again for `x`). A `u16` masks once, when it's read. `short x`: 164.

## Group D7b (tries, nothing kept)

- `RaceGap::SetTime` (3 aligned). Its `$t0` is the first call-clobbered
  register no other value of the function uses, as chunk_56's
  `RacePanel::SetLapTime`'s `$a3` is (group D7b there): both constants
  are global pseudos conflicting with every lower register. Not a reload
  of the constant: `order_regs_for_reload` ranks registers by the
  references of pseudos live at that insn, which puts `$v0` first in the
  block. A local `int w = -0xFF;` at the top is REG_EQUIV with one use,
  and `update_equiv_regs` (local-alloc.c) moves its set next to the
  store when the use isn't in a loop and REG_N_REFS is 2, which makes it
  local again (`$v0`, the same 3). With the store in a `do { } while
  (0)` the refs are 3, nothing moves it, and it crosses `TimeSplit`: a
  saved register (`$s2`, 20 aligned). For `$t0` it has to conflict with
  `$a0`-`$a3` without crossing the call, that is be live while the
  call's arguments are set and dead at the call, then set again in the
  block. Reusing a parameter doesn't do it: `v = -0xFF;` takes `$a2`
  (its copy's preference, 5), `i` and `c` cross calls (13, 12).

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`MapMarker::Draw`: 164 to 163 aligned, with `list = 0;` as the first statement inside `if (show)`. Moving `x2 = x - 6;` into `if (bit & 2)` gave 162, but it's wrong. As an if/else or a ternary it gives 163.

## Group D15 (tries, nothing kept)

- `RaceGap::SetTime` (3 aligned): `*const` on `t`, nested `do`s (2 and 3
  deep) around each statement: none better. The `-0xFF` stays a local
  quantity in `$v0`.

## Group D18

- `RaceGap::SetTime` matches, from 3 aligned, with a workaround: the
  `-0xFF` colour code in a register variable at its store, `register int
  w asm("$8") = -0xFF;`. Group D7's trace shows why plain C can't: the
  constant is the only quantity of its block, so local alloc gives it
  `$v0`; the original's `$t0` belongs to a global pseudo conflicting with
  `$v0` to `$a3`, which no source shape found gives.


## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `CModuleMr3::ProgressGaugeDraw`: two `sub`s, `MULSHIFT`'s (0x8008492C, 0x800849FC). The
  frame is GCC's: `$ra` in the top slot, then `$fp` and `$s7` down to
  `$s0`, stored in that order except for the registers the scheduler moves
  up to before their first write. (`$s0`, `$s4`, `$s1`, `$s2` first, each
  loaded from a `%gp_rel` short right after its store). `RaceGap::Draw`,
  `TrickMsg::Place` and `MapMarker::Draw` (not marked) have nothing.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D22

`MapMarker::Draw`: 163 to 93 aligned (126 by position from 257), its
opcodes and frame now the original's. In order:

- `gMapMarkers` and `gRacerColours` through small `__asm__` aliases
  (`extern int D_800CBD68_la __asm__("gMapMarkers");`): each use is its own
  `la`, so the markers' field bases are `gMapMarkers+8` and `+0xC` as
  constants (the symbols the disassembly calls `D_800CBD70` and
  `D_800CBD74`) instead of offsets from a pointer kept in a saved register.
- Each arm's draw mode written as chunk_68's (`q = gPacketNext; q[5] =
  0x01000000; q += 5; q[1] = 0xE1000200;`), `gOt + 1` read into a local
  before the store of `gPacketNext` (chunk_68's block), and the first
  `ADD_PRIM57` given `gPacketNext` itself (270 instructions).
- Arm 2's `x2 = x - 4` set before `y` is read, and both offsets in locals.
- The count's loop on its own pointer (`e`, from `&m_2E8[4]` down to `b`),
  so the markers' loop walks `b` from the first without a copy; the list
  walked through its own pointer (`for (p = list; ...)`), so `list` stays in
  `$a1` until the call and is copied after it.
- `*bp++ = b->m_30;` after the bitfield stores (`m_04`, `place`, `who`):
  the load's short life leaves `$a2` free for 0xFF0000, so -0xF1 loses its
  register and is rematerialised in `$s4` in the loop, and `a` gets `$fp`,
  `me` `$s6` and `s` `$s7`, as the original's (123 to 99).
- `fl` pinned to `$v1` (99 to 95), the colour table's alias (93).

Left: `edge` computed before `show` into `$t0`; the markers' base and
`b + 0x43` in each other's registers; the `m_30` load and `*bp` store
scheduled later than the original's (every order of the six statements was
tried; this one is best); arm 1's `y + 4` computed earlier; and the arms'
last pointer copied to `$v0` before the join's `+ 8` (`r = q` in each arm
gave 144, a separate join pointer nothing). A `$t0` pin on `edge` and pins
on `n` and `list` made it worse (128, 134).

## Group D22b

`MapMarker::Draw`: 93 to 92 aligned. `b = f->m_2E8;` is now set before the
count loop's `e`, so the two `addiu`s come out in the original's order
(`$a3` first).

Tried, none better:
- `show` computed before `edge`, or both assigned after their
  declarations (93). The scheduler still puts `show`'s `srl` first, and
  `edge` gets `$v0`.
- The markers' pointer pinned to `$t2` (145; 144 with `b` first). It makes
  the loop's address pseudos worse.
- `*bp++ = b->m_30;` right after `m->m_04` (98), or first (118).
- The join written as `gPacketNext += 8` (94). It reloads the global,
  because the asm's stores in `ADD_PRIM57` hide nothing from CSE, but the
  store before them does.
- An `r = q;` after each arm's `ADD_PRIM57` (123), or inside its block
  (93, the copy coalesced away).

So the copy to `$v0` before the join's `+ 8` is still open. chunk_68 has
the same copy-then-step (`STEP_FROM_COPY68`, an asm there).

## Group D26: `CModuleMr3::ProgressGaugeDraw` (78 aligned, unchanged), the loop pass read again

Why the original's `+0x10` pointer serves 0x28 and 0x33 and ours makes a
pointer per field: egcs's `express_from` (used by `combine_givs`) gives
up unless the first giv's add value is a constant. With the racers
indexed (`&f->m_2E8[i]`) every field's address is `f + const + i *
0x568`, an add value with a register in it, so nothing combines.
- A pointer to the first racer's `m_10` behind `OPAQUE` and `q = pos + i
  * sizeof(Rider57)` set at the top of the body (so the giv is
  replaceable, set every iteration): `q` is a giv, but its add value is
  `pos`, so the fields still don't combine (118 aligned).
- With `r` a pointer stepped by the `for` (`r--`, `i` kept as the counter,
  `m_14` through a second pointer stepped the same way) the fields are
  givs of a biv with constant offsets, and the first loop pass does what
  the original shows: `+0x38` and `+0x43` combined into the `+0x10` giv
  (with `m_10` read after `m_38` and `m_43`, that giv comes first in the
  list and takes the others). 255 instructions, the original's length.
  But the second pass (`-frerun-loop-opt`) finds `+0x28` and `+0x33` as
  givs of the new pointer and reduces them again, combined (a combined
  giv's benefit and lifetime add up; alone each is "not worth while"):
  `+0x33` becomes a pointer of its own with `m_38` at `-0xB` (167 aligned,
  the registers all moved). A third pointer for `m_10` as its own biv:
  the same.
So the original's form keeps those two from being reduced in the second
pass; not found.

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`CModuleMr3::ProgressGaugeDraw`: still 78 aligned without the `do` around the tile's `p[1] = col | 0x30000000`, its only one.

## Group D28

`RaceGap::Draw` matches (16 aligned before). Its tail is chunk_44's
`HudFeed::Draw`'s (the draw mode packet after a POLY_F4), and the shape
that matched that one matched this: both links as `ADD_PRIM57_E` (the
statement expression, moved up the file so both functions can use it),
the mode packet through a pointer of its own copied from the reloaded
`gPacketNext` (`q[6] = 0x01000000; q += 6; q[1] = 0xE1000240;`), its last
bump in a `do { } while (0)` (19 aligned without). That fixed r[3]'s
load order as well, leaving the width's sum and test, which read the
copy `w` where the original reads `v`: `OPAQUE(v)` after `w = v;` (the
chunk now includes `match.h`). The dead `v = 0;` at the end is still
needed (2 aligned without it, the load then in `w`'s register). The
earlier tail's `do`s around the draw mode and `ot` went.

`TrickMsg::Place` 23 to 12 aligned, from the row's copies: they are
loop.c's reduced givs, so the stores are grouped in `do { } while (0)`s
(matching_techniques.md, "Stores through copies of one pointer"). A
script tried each nesting of up to four loops in the else arm (best
`do { 08; do { 04; do { 18; 1C; } } }`, 20), then up to three in the c
arm on top of it (`do { 08; 04; } do { 10; do { 18; 1C; } }`, 12; the
same inside an outer `do`, 12). Left: the c arm's 0x10 and the else
arm's 0x18 are stored through a copy of the row made before the first
store, where ours copy another copy later. Loops around single stores
inside the first (`do { 04; do { 10; } 18; do { 1C; } }`), `OPAQUE(w)`, a
copy of `w`, and `w` pinned to `$t0` (where the original moves it) are
all worse (17 to 60).


## Group D28b

`TrickMsg::Place` (12 aligned), not changed. The `do { } while (0)`s are
not loop.c's (`-dL`: every one is "phony"); what they do is in
matching_techniques.md, "Stores through copies of one pointer" (now
corrected): the inline parameters are set twice so CSE keeps each
store's `h + 2i`, `reload_cse_regs` turns each into a copy of a register
still holding it, and the loop notes are sched1's barriers, deciding
which register that is. In the c arm the 0x10 parameter's sum (insn 220)
comes after its value's load into `$a0` (216), so it copies `$a1`, and
local alloc gives it `$v1` (the shift `tw >> 1` takes `$a3`); the
original has `$a3` for the parameter and `$v0` for the shift. Tried:
- the 0x10 store's pointer pinned to `$a3`, its value or the shift in a
  pinned or plain local, a reversed-argument inline (`PutV57(v, d)`: no
  change), `KEEP_LIVE` on the row or on `tw`, a row local declared at the
  arm's top (CSE merges every store into it): 12 to 61;
- the 0x10 pointer as a twice-set local `q = h + 2i; q += 8;` set in
  the first `do` after the 0x08 store: the original's shape (the copy
  right after the first load, 0x08 through the row and 0x10 through the
  copy), but `q` gets `$t0` from local alloc, and `w`, `fh`, `i` and the
  rest move one register up (55 aligned, 111 built); the value computed
  next to `q`, before the first store or after the 0x04 store: 47 to
  56.

## Group D28c

`TrickMsg::Place` (12 aligned), not changed.
- Every nesting of up to four `do { } while (0)`s over the c arm's five
  stores (2375 forms, the else arm as it is): none better than 12
  (five forms tie with the current one).
- A pointer local `q` for the 0x10 store, set once (`h + 2i + 0x10`) or
  twice (`q = h + 2i; q += 8;`), before or after the 0x08 store in the
  first `do`, plain or pinned to `$a3`: 42 to 55 aligned (109 to 111
  built). Pinned to `$a3` it's the same as plain: the copy's place, not
  its register, is what goes wrong.
- What the original's order says: its copies (`addu $a3, $a0, $zero`
  right after the first load, `$a1` after the second, `$a2` after the
  last) each fill a load's delay slot in sched2. So in sched2 the 0x10
  copy is in the same scheduling region as the first load, and it ranks
  below the 0x04 copy by luid (later in sched1's output), so sched2 puts
  the 0x04 copy in the second load's slot. In sched1, an unraised sum
  (each parameter set twice) with a low luid floats to the earliest
  place its dependences allow, so that order needs the 0x10 sum ahead of
  the 0x04 one's in sched1's output but behind it in the source. No `do`
  nesting does that.

## Group D30 (not changed)

`TrickMsg::Place` (12 aligned). Group D28c's call-crossing rule can't
apply: the function makes no call, so no set has an anti-dependence on
a call to lose. The c arm still needs the 0x10 sum's luid below the
0x04 sum's with its store after the 0x04 store, which is what group
D28b's twice-set pointer forms do; they move the registers (42-55).

## Group D32

`MapMarker::Draw` matches (92 aligned before). Each step, in the order
taken (aligned counts by `tools/try_func.py --aligned`):

- The first packet's tag stored before its colour in arm 1 (`q[0] =
  0x4000000;` then `q[1] = col | 0x22000000;`): the loop pass hoists the
  two constants in that order, so 0x4000000 lives longer and takes `$t8`,
  0x22000000 `$t7`, as the original's (92 to 86).
- One pointer, `m`, for the markers and then the list (`for (m = list;
  ...)`): the original has both in `$t2` (variable reuse; 85). With it,
  `gMapDistanceShifts[s]`'s hoisted address outranked `gRacerColours`'s by a few
  insns of life and took `$t9`, moving every constant down a register;
  reading the shift through a pointer (`int *sh = &gMapDistanceShifts[s];`, a
  local of the `if (show & bit)` block) puts it back in `$s1` after the
  `1` (74 with the pointer before the loop, 21 in the block).
- `*bp++ = b->m_30;` first in the marker's block, before the bitfield
  stores (74 to 66): the original loads `m_30` first. (Group D22 tried
  every order of those statements with two pointers; with one, first is
  right.)
- Each arm's packets through pointers of their own (`u32 *t` for the
  POLY_F3, `u32 *r` for the draw mode, the join's `q = r;` at each arm's
  end): the original's first packet is in `$a2` in arm 1 and `$a1` in
  arm 2, so they are not one variable (66 to 48).
- In arm 2 the triangle's top y in `y2` and its bottom (`y2 + 6`) in `y`:
  the original keeps the two y values in the same pair of registers in
  both arms, arm 1's centre in `y`'s and arm 2's top in `y2`'s (36 to
  23, with the pin below).
- `edge = fl >> 1; edge &= 1;` in two statements: sched1 then computes
  `edge` before `show` (as the original, `edge` in `$t0` while `show`'s
  shift has `$v0`), and the pin of `fl` to `$v1` from group D22 is no
  longer needed (21 to 17; without the split, every order of the two
  declarations gave the same schedule).
- Two pins, `r` to `$a0` and `q` to `$v0` (48 to 36 for `r`, 17 to 0
  for `q`). The original copies the draw mode's pointer (`$a0`) into the
  join's (`$v0`) in each arm and steps the copy at the join (`addu $v0,
  $a0, $zero` in arm 1's `j` delay slot, `addiu $v0, $v0, 8` at the
  join). Plain, `q` and `r` share `$v1` and the step is folded into each
  arm; `r` pinned alone still has the step folded (`addiu $v0, $a0, 8`)
  and the second `ADD_PRIM57`'s `ot` in `$v0` where the original has
  `$v1`. With `q` pinned to `$v0` too, `ot` can't have `$v0`, the copy
  stays, and it matches. Without the `r` pin it is 62 aligned.
  Copying `q = r` before the second link (inside its block, before or after
  the `gPacketNext` store) put `q` in the asm's input instead (37-51).

## Group D36: `CModuleMr3::ProgressGaugeDraw` (78 aligned, unchanged)

- The racers' three pointers stepped by the `for` (`r`, `u8 *q =
  (u8 *)&r->m_10`, `int *s = &r->m_14`, each `-= sizeof(Rider57)`), the
  fields read off them at the original's offsets (`q + 0x28`, `q + 0x33`,
  `*q`, `*s`): 167 aligned (255 built), the second loop pass again
  reducing `q + 0x28`/`q + 0x33`. The three pinned to the original's
  `$t5`/`$t3`/`$t4` (hard registers aren't bivs, so the loop pass leaves
  them alone): 152, 251 built; `q` alone pinned 153; `m_14` off `r`
  with `q` pinned 138 (249 built). Long-lived pins take three registers
  out of the loop's allocation and everything else moves.
- The side tests as the original lays them out (`w >> 1` shared: the
  0x200 arm `addu` in the `bnez`'s slot and the else's `subu` after it,
  i.e. `y = y0 + h; if (!(side & 0x200)) y = y0 - h;`): the branches come
  out as the original's, but `h` is one more global pseudo and the loop's
  registers spill (143 to 165 aligned, 262 to 266 built), in either arm
  or both, as a block-local `h`, a ternary or a comma expression.

## Group D38 (tries, nothing kept)

`TrickMsg::Place` (12 aligned, unchanged). Group D28c says the c arm needs
the 0x10 store's row (the original's `addu $a3, $a0, $zero`, in the
first load's delay slot) set before the 0x04 one in sched1's output, so
the 0x10 pointer was tried as its own variable `q`, set from the row
(`(u8 *)h + (i << 1)`, stored through `q + 8`) before the 0x08 store,
after it or after the 0x04 store, in the c arm alone or in both arms (the
else arm's 0x18 copy is in `$a3` too):

- pinned to `$a3` (`register short *q asm("$7")`): CSE reads the row's
  pseudo at every use of `q`, the copy into `$a3` is dead and goes, and
  `w` then stays in `$a3` (41-63 aligned, 107-110 built);
- pinned and behind `OPAQUE(q)`: the copy stays and comes out as the
  original's (`addu $a3, $a2, $zero` right after the first load), but
  the row's pseudo it is copied from is now set once, so CSE uses it for
  every other store's `h + 2i`: the stores' copies (`$a1`, `$a2`) go
  and the loads lose their delay-slot fillers (30-69 aligned, 111-114
  built); `q` set in two steps (`q = (short *)h; q += i;`, the `OPAQUE`
  between or after) or as `(short *)h + i`: 23-66;
- set through an inline (`Row57(d) { return d; }`, or the 0x08 store's
  own inline returning its pointer, `q = Put57r(...)`, stored through
  `q + 4`), plain or pinned: 22-62.

Each of the c arm's five stores written plainly (`*(short *)... = v;`) in
place of `Put57`, every subset: 13 at best (the 0x1C store); a plain
0x04 store narrows its load to `lhu` and the later rows reuse its
pointer (42).

## Group D43: `CModuleMr3::ProgressGaugeDraw` (78 aligned, unchanged)

The lap's bit computed after the second position's test (`int b = -at;
at = at2; if (at < 0) continue; bit = 1 << b;`, as the original's `sllv`
in the `bltz`'s delay slot suggests): 83; the first position read into
its own local and copied (`at = at1`, the original's `addu $v1, $v0,
$zero`), the bit after the test or before it: 81 and 78. The original
also builds the colour table's address and the `-1` inside the loop
(`lui $s7`/`addiu $s7`, `addiu $t7, $zero, -1`) where GCC hoists them;
with every saved register taken that is a register-pressure effect of
the five reduced pointers (Group D26), not something to write.

## Group D48 (tries, nothing kept)

`TrickMsg::Place` (12 aligned, unchanged). `-fno-gcse`,
`-fno-cse-follow-jumps` and `-fno-strength-reduce` change nothing (12),
so the copies are not GCSE's copy propagation (#1082's pin case does not
apply: there is no pseudo-to-pseudo copy for cprop to remove; the copies
are `reload_cse_regs`' and their place is sched1's). Tried for the 0x10
sum's place: the 0x04 and 0x10 stores through one inline taking both
pointers (`Two57(p04, v04, p10, v10)` or the pointers first), so both
sums come before either store, in the second `do`, the first, or
between them (33-51); the 0x10 store through an inline with its own
`do` inside, so that its parameter is set before the loop note (41-53);
a reversed-argument inline (12).

## Group D49 (tries, nothing kept)

`CModuleMr3::ProgressGaugeDraw` (78 aligned, unchanged). #1077's check, each cached
local written as a plain read at every use: `f` (`g->m_race` cast at
each read) 157, `r` (`&f->m_2E8[i]`) 78, `side` (`r->m_38` at its three
tests) 81, combined 81-162 (`f` plain builds 250-254 instructions for 255: the
loop's registers all move); the gauge's four ends as their globals at
each use (any subset) 161-188, 264-271 built (reloaded after the
packets' stores, which may alias them).

## Group D54

`TrickMsg::Place` 12 to 11 aligned (25 to 16 off, 110 built). Group
D51's set-twice search (`tools/try_func.py --aligned`, a script) on the
c arm's half width: `hw = tw >> 1` (set once) or `hw = tw; hw >>= 1;`
(set twice), each statement before each of the arm's lines (one
inside the first `do`, before the 0x08 store, kept). The 0x10 store
then copies the row as the original's, but the shift is computed too
early and takes the copy's `$a3` (the original's `sra $v0` sits after
the 0x08 store). Every set-twice placement ties or is worse; a greedy
`tools/sweep.py` pass from there finds nothing. The else arm's 0x18
copy is as before.

The permuter from there (the `hw` form), stopped after 20 minutes at
`-j8` (31,600 iterations): base score 1145, best 890, the c arm's inner
`do` opened before the 0x10 store instead of after it (`do { do { 10;
18; 1C; } }`), which is 22 aligned by try_func (25 off): not kept.

## Group D58 (read only)

`CModuleMr3::ProgressGaugeDraw` (78 aligned, unchanged): reread groups 5v, 5x and 5af;
nothing new tried within the time. What blocks it is still loop.c: the
original's `+0x10` pointer looks like a DEST_REG giv with three uses
(`0x0`, `0x28`, `0x33` off it), and every source form tried makes the
three fields separate DEST_ADDR givs or lets CSE fold the pointer back
into `r`'s addresses.

## Group D66 (tries, nothing kept)

`TrickMsg::Place` (11 aligned, unchanged). What the c arm's 0x10 store
lacks: the original copies the row (`addu $a3, $a0, $zero`) before the
0x08 store and stores 0x10 through that copy, with the shift (`sra $v0,
$t4, 1`) after the 0x28 load; ours has `hw`'s shift in that place and
stores 0x10 through a copy of the 0x04 store's copy (`addu $v1, $a1`,
where the original shifts).

- `hw`'s statement, set once (`hw = tw >> 1;`), set twice (`hw = tw;
  hw >>= 1;`, `hw = 0; hw = tw >> 1;`), or split (`hw = tw;` at the arm's
  top, `hw >>= 1;` at each line), before each of the arm's lines: 11 at
  best (the current place, or before either store of the first `do`).
- `hw` before each line of the function's top (from `tw = 0;` to the
  `if (c)`, inside the `if (t)` after `th`): 15 to 16.
- Every nesting of `do { } while (0)`s over the arm's five stores in
  their order (716 forests, two levels, the shift written in the 0x10
  store): `(AB)(C(DE))` and `((AB)C(DE))` 12, the rest 14 and up.
- The row copied into a pointer `r` for the 0x10 store (`u8 *r = (u8 *)h
  + (i << 1);`, behind `OPAQUE` once or twice, or plain), at the arm's
  top: 41 and up.

## Group D68 (tries, nothing kept)

`TrickMsg::Place` (11 aligned, unchanged). Read from the `-dS -dR
-fsched-verbose=5` dumps: the c arm is one basic block (the `do`s'
notes sit inside it). In sched1's output `hw`'s shift (insn 157, raised
to `7f000001`, set once) is placed last before the second `do`, right
above that `do`'s first insn, the 0x28 load (219), which every later
insn of the arm depends on. The 0x10 store's sum (223) depends on 219,
so it can only come after the load into `$a0`, and `reload_cse_regs`
then copies the row from `$a1` (the 0x04 store's copy). For the
original's `addu $a3, $a0` the sum has to be in sched1's output before
the 0x28 load, that is in the first `do`'s region, while the shift
stays after the load (it is in the 0x10 statement in the original).

- The 0x10 store's pointer as a local `q` set in the first `do` (set
  twice `q = h + 2i; q += 8;` or `q = (short *)h; q += i; q += 8;`, once,
  or once behind `OPAQUE`; plain or pinned to `$a3`; before the 0x08
  store, after it or after the 0x04 store), the shift written in the
  0x10 statement: 22 to 66 aligned. With `q` set before the 0x08 store,
  its sum is the row itself (`addu $t0, $t2, $a3`) and the 0x08 store
  goes through a copy of it; `q` lives to the 0x10 store, so local alloc
  gives it `$t0` and `w`, `i` and the rest move a register.

## Group D70: `CModuleMr3::ProgressGaugeDraw` (78 to 55 aligned)

Still parked, 254 instructions for 255 (260 before), 151 off by position.

**Why the second loop pass reduced `+0x28`/`+0x33` again (group D26),
read from `-dL` and loop.c.** With the racer as a pointer stepped by the
`for` (`r--`), the first pass combines `m_38` and `m_43` into `m_10`'s
giv (benefit 3 each, combined 9, lifetime 3), as the original. In the
second pass the new pointer is a biv and `+0x28`/`+0x33` are givs of it
(benefit 3, lifetime 1 each); combined, 6 and 2. strength_reduce takes
`add_cost` (4) off a giv's benefit for each increment of its biv
(`benefit -= add_cost * bl->biv_count`) and reduces it if `lifetime *
threshold * benefit >= insn_count` (threshold 62 here): alone each is
`-62 vs 132` (not worth while), combined `2 * 62 * 2 = 248` (reduced),
so `+0x33` becomes a pointer of its own.

With the racer's pointer stepped in **two** places, `biv_count` is 2:
the first pass's combined giv is `3 * 62 * (9 - 8) = 186 >= 134`,
reduced, and the second pass's `2 * 62 * (6 - 8) = -248`, left alone. The
loop's tail is cross-jumped back into one, so the original shows one
step per pointer. Written as the racer drawn going through
`skip: r--; continue;` (the two early outs `goto skip`) and an `r--`
after the `if` for the racer not in the race: the original's three
pointers (`f + 0x1888` for `m_00`, `+0x189C` for `m_14`, `+0x1898` with
`m_38` at `0x28` and `m_43` at `0x33` off it), set up in the original's
order. `m_14` read through `r` keeps its own pointer (it isn't combined
into `m_10`'s); through `f->m_2E8[i]` it is an index giv (the `0x15A0`
offset and an `addu` at each read). With three steps (`r--` at each of
the three early outs and at the end) nothing is reduced (`-558 vs 136`).
156 aligned at first (251 built): every register had moved.

Then the registers, from `tools/regprio.py`:
- the side's half width as a variable set before the side test (`int h
  = w >> 1;`, the original's `sra $v1` in the `0x100` test's delay slot)
  and the `0x200` arm as `y = y0 + h; if (!(side & 0x200)) y = y0 - h;`
  (the original's `bnez` with the `addu` in its slot): 131, in both arms;
- the original copies `y0` into `$a1` (`addu $a1, $s1, $zero`) between
  `b` and `w` in the first arm, and computes the three ends from the
  copy. `int c = y0; OPAQUE(c);` there (a plain copy is folded by CSE):
  `c` takes `$a1`, and the first arm's `w`, `y` and the rest move to the
  original's registers; every saved register, the loop's constants, the
  spilled `x0 & 0xFFFF` (0x10) and the colour table's and `-1`'s
  rematerialisation in the loop are the original's (131 to 55). Set
  after `w` instead: 129.

Left: the lap's first position: the original loads it into `$v0`,
copies it to `$v1` for the test and negates `$v0` (`int at1 = r->m_10;
at = at1;`, `bit = 1 << -at1`: no change, CSE folds the copy), the one
instruction short; and in the first arm `w` (`$a1`, the original's
`$a2`), `c` (`$a2`/`$a1`), `h` (`$t0`/`$v1`), `b` (`$v1`/`$t1`) and
`col` (`$t1`/`$t0`): global alloc takes `w` (24000) before `c` (21818).
`c`'s copy before `a` or with `w` declared apart: 55.

## Group D73: `CModuleMr3::ProgressGaugeDraw` (55 to 46 aligned)

Still parked, now the original's 255 instructions (254 before), 50 off
by position (151).

- **The lap's first position copied.** `int at1 = r->m_10; ... at =
  at1; OPAQUE(at);` with the bit `1 << -at1`: the original's `addu $v1,
  $v0, $zero` before the `bgez`, the `negu` of the load in its slot.
  `OPAQUE(at1)` before the copy (#1071's form) changes nothing (CSE
  still folds the copy), nor does `KEEP_LIVE(at1)` (60). The copy behind
  `OPAQUE` is the one that stays (55 to 52 aligned).
- **The first arm's `h`, `b`, `y`, `c`, `w` and `col`.** From the
  `.greg` dump: `h` (17143) is allocated before `b` (4615) but skips
  `$v1`, as `b` prefers `$v1` (its `andi` into `$v1`) and conflicts with
  `h`: pass 0 of `find_reg` leaves out the registers a lower-priority
  conflicting pseudo prefers (`regs_someone_prefers`, prune_preferences).
  The product's copy as a variable (`int m = MULSHIFT(...); int a = x0 +
  m;`) kept live past `w` (`KEEP_LIVE(m)`) makes `$v1` a hard conflict
  of `b`, and prune_preferences drops `b`'s preference for it. `c`, `w`
  and `col` then take the original's `$a1`, `$a2`, `$t0` (51), and
  `KEEP_LIVE(w)` after the side's arms (so `y` conflicts with `w`'s
  `$a2`) gives `h` `$v1` and `y` `$a3` (47). The same `KEEP_LIVE(m)` in
  the second arm gives its `h` `$v1` and `b` `$a3` (46). `KEEP_LIVE(m)`
  right after `b` instead: 131 (the frame changes); `h` declared before
  `y`: 126 (one saved register fewer).
- Tried, no change: a block-local packet pointer in either arm or both
  (`u32 *q = (u32 *)gPacketNext;`): local alloc still gives it `$a1`.

Left: `b` and `side` swapped (`$t2`/`$t1` for `$t1`/`$t2`); each arm's
stores, where ours loads the packet pointer first (into `$a1`) and the
original after the halves (`$a2` in the first arm, `$a0` in the
second), so the halves' registers differ; the second arm's `a` and `w`
(`$a0`/`$a1` for `$a1`/`$a0`: `a` prefers `$a0`, its `sll`'s, and `w`
skips it) and `x` (`$a2` for `$t1`).

## Group D75: `CModuleMr3::ProgressGaugeDraw` (46 to 38 aligned)

Still parked, 255 instructions, 49 off by position (50).

- **`b` and `side`.** From `tools/regprio.py`: `side` (prio 7692) is
  allocated before the first arm's `b` (4286) and takes `$t1`. For the
  original's `b` `$t1`, `side` `$t2`, `side` must sit between `b` and
  the racer's `+0x10` pointer (3879-3913, `$t3`). `KEEP_LIVE(side)` at
  `skip:` makes it live over both arms (12 refs, 94 insns: 3830, just
  below the pointer, so `side` gets `$t3`, 47 aligned); read after the
  colour's `if (r->m_43 != -1)` instead of before it, its life is 90
  (4000) and the three take the original's registers (40). The read is
  then one block late (the original's `lw $t2, 0x28($t3)` before the
  `beq`). Tried: a second `KEEP_LIVE(side)` after the clock test or the
  lap test (14 refs: 4421, above `b`), at the end of either arm or both
  (5122-7826), `c43 = r->m_43` read first (94); where the read sits in
  its block makes no difference (sched1 places it).
- **The second arm's `w`.** `a` prefers `$a0` (its `sll` into `$a0`), so
  `w`, allocated first, skips it. `CLOBBER_REG("$4")` right after `b =
  a - 20` makes `$a0` a hard conflict of `a`, which prunes the
  preference: `w` takes `$a0` (39). `a` then takes `$a2` (the original
  `$a1`, which the shared packet pointer `p` holds there).
- **The second arm's `h`.** `KEEP_LIVE(h)` after `x`'s arms (`h` then
  conflicts with `x`): `h` takes `$v1` (38), `x` `$a0` (the original
  `$t1`). The packet as a block-local `q` in that arm changes nothing
  (local alloc gives it `$a1`).
- Tried for the first arm's stores: the three halves computed into
  locals before the packet's load (49), `p[2]` before `p[4]` (64): the
  load stays first (sched1).

Left: `side`'s read placement, each arm's stores (packet pointer loaded
first), the second arm's `a` and `x`.

## Group D76: `TrickMsg::Place` (11 aligned, unchanged)

The c arm's 0x10 store through an inline that takes the row's pointer
and computes the value inside its own `do { } while (0)`
(`PutL57(short *d, Box57 *w, int tw) { do { Put57(d, w->m_28 - (tw >>
1)); } while (0); }`), called in the first `do` after the 0x04 store:
the parameter's sum is then set before the second region's 0x28 load,
and the original's copies come out (`addu` of the row right after the
first load, the 0x10 store through it), but `y`, `i` and `tw` move a
register and the 0x28 load's delay slot stays empty: 111 built, 39
aligned. Its value as `int v = w->m_28; int s = tw >> 1;` gives the
original's `lw`, `sra`, `subu` order there but moves more registers
(46-51); `hw` passed in, 26-31; the inline without its own `do`, 13-23;
called in the second `do`, 31; the parameter pinned to `$a3` inside the
inline changes nothing.

## Group D81: `CModuleMr3::ProgressGaugeDraw` (34 to 16 aligned)

Still parked, 255 instructions (32 off by position).

- **Each arm's packet pointer pinned to the original's register**, in a
  block of its own (`register u32 *pp asm("$6") = (u32 *)gPacketNext;`
  in the first arm, `$4` in the second). Free, the pointer took `$a1`
  in both. In the first arm the halves are then computed around it as
  in the original (34 to 27). In the second, `a` takes `$a1` and its
  half is shifted in place (`sll $a1, $a1, 16`), as the original's
  (27 to 16). Group D75's `CLOBBER_REG("$4")` in the second arm is no
  longer needed (the same count without it, so it was dropped).
- Tried on top, none better: the first arm's `a & 0xFFFF` in a
  variable pinned to `$a1` (37), the halves computed before the pointer
  (37-56), `p[2]` stored before `p[4]` (32), the second arm's `x` pinned
  to `$t1` (20: `w` then takes it too), the first arm's `y` pinned to
  `$a3` (121).

Left: side's read (the original's before the colour's test), the first
arm's `a & 0xFFFF` tied to `a`'s `$a0` (the original's in `$a1`, with
`y << 16` in `$a0`) and so its two halves' registers and order, and the
second arm's `x` (`$a2` for `$t1`) and the order of its last stores.

## Group D82 (tries, nothing kept)

`TrickMsg::Place` (11 aligned, unchanged). #1158's `OPAQUE` on the c arm's
half width, to keep its shift out of the first `do` (D68: sched1 puts the
set-once shift last before the second `do`):
- `hw = tw; OPAQUE(hw);` in the first `do` and `w->m_28 - (hw >> 1)` in
  the 0x10 store: 19 aligned, 113 built.
- The same two lines in the second `do`, right before the 0x10 store:
  14 aligned, 111 built.
- `hw = tw >> 1; OPAQUE(hw);` in its current place: 47.

What blocks it is still D68's: the second `do`'s loop note makes the
0x28 load (the first insn after the note) a sched barrier. The 0x10
store's sum can't be scheduled above that load, so it can't come out as
the original's early copy of the row. chunk_69's and chunk_52's matches
(issue-70, issue-53, group D82) used the same barrier fact the other way
round: removing a `do` cleared it. Here the `do`s are what make loop.c's
row copies.

## Group D81b: `CModuleMr3::ProgressGaugeDraw` (16 to 10 aligned)

Still parked, 255 instructions (15 off by position, 2 runs out of place).

- **The second arm's `p[2]` stored before `p[4]`** (found by
  `tools/sweep.py greedy`'s swap): `x0 | a << 16`'s half is then the
  shorter-lived local, and the arm's halves and stores are the
  original's (16 to 12).
- **`side` pinned to `$t2` and read before the colour's test**, as the
  original (`lw $t2, 0x28($t3)` before the `beq`): read there free, it
  outranks `b` in global alloc and the two swap `$t1`/`$t2` (group D75);
  pinned, `b` keeps `$t1` and the read goes back into the block
  (12 to 10). `KEEP_LIVE(side)` at `skip:` is still needed (14 without).
- Tried on top, none kept:
  - the first arm's `p[2]` before `p[4]` as well (15 aligned, 0 runs out
    of place): the final block is then the original's, `a & 0xFFFF` in
    `$a1` and `y << 16` in `$a0`, but `a` (which now prefers that local's
    `$a1`) moves the arm's globals round by one: `a` `$a1`, `c` `$a2`,
    `w` `$a3`, `y` `$a0` for the original's `$a0`, `$a1`, `$a2`, `$a3`.
    `c` skips `$a0`/`$a1` in find_reg's pass 0 because `y` (via
    `y << 16`'s `$a0`) and `a` (via `$a1`) prefer them. `c` pinned to
    `$a1` on top: 11 (`y` takes its preferred `$a0`, `a` `$a3`: in the
    original `a` must be allocated before `y`, prio 10435 against 16000
    here). `a` pinned to `$a0` as well: 10, the halves swap again (the
    hard register becomes `a & 0xFFFF`'s suggestion). `y` pinned to
    `$a3`: 12. The halves as variables in either order, with or without
    `KEEP_LIVE`: no change.
  - the second arm's `x` pinned to `$t1`: 20 (the arm's locals follow the
    pin's suggestion).

## Group D83 (tries, nothing kept)

`TrickMsg::Place` (11 aligned, unchanged). D82's lead: the second `do`'s
loop note makes the c arm's 0x28 load a sched barrier, so the 0x10
store's sum can't come before it. Tried: the 0x10 store through a
pointer set in the first `do`, between the 0x08 and 0x04 stores (`q =
(short *)((u8 *)h + (i << 1)); q += 8;`, `q` declared at the arm's
top), then `DELAY_SLOT_BARRIER()` (match.h) where the second `do` began,
and the 0x10, 0x18 and 0x1C stores after it with no `do`. The barrier
keeps `q`'s sum above the 0x28 load, so `reload_cse_regs` copies the
row into `$a3` right after its first load (`addu $a3, $a0, $zero` in
the original's place, the 0x10 store through it), and the 0x04 copy is
the original's too: the c arm's shape is the original's. But local
alloc gives the row `$a1`, and `y` (global) then gets `$a0`, the
original's other way round, and after the barrier the shift and
`fh * 5` are scheduled above the 0x28 load: 20 aligned (base 11).
`tools/localalloc_trace.py`: the row's quantity skips `$a0` because
the 0x04 copy's quantity, allocated first (shorter life), took it over
the row's stretched (`fake_birth`) lifetime.
- The same with `q` set before the 0x08 store (29), after the 0x04
  store (30), at the arm's top (29), once as `h + 2i + 0x10` (42-44),
  as `(short *)h + i` or `(short *)h; += i` (31), with the inner `do
  {18; 1C}` kept (31), `KEEP_LIVE(q)` or `OPAQUE(q)` for the barrier
  (31-32), an empty `do { } while (0)` for it (33), a `do` instead of
  the barrier (47-55), the 0x28 value in a block-local (20). `y`
  pinned to `$a1` (the original's register in both arms): 111 built,
  52-58 (17 on the current code).
- The else arm the same way (the 0x18 store through `q = row; q += 12;`
  set between the 0x08 and 0x04 stores in a `do`, a barrier, then the
  0x18 and 0x1C stores): the original's early 0x18 copy (`addu $a3,
  $v1`) comes out and the count stays 11 aligned (15 off by position,
  16 before). What is left there is local alloc too: the row takes
  `$a1`, the 0x08 value `$v1` and the 0x04 copy `$a0` (the original's
  `$v1`, `$a0`, `$a1`). The value's quantity (life 4) outranks the
  row's (life 6). With the value read before a barrier the row gets
  `$v1`, but the load can't then be scheduled under the row's sum (14).
  Other forms (`q` set at the `do`'s start 16, after the 0x04 store 15,
  through an `r` row pointer 16-20, `OPAQUE(q)` 15-22): none under 11.
  Not kept, since neither arm got below 11; both arms together 20.

## Group D84: `CModuleMr3::ProgressGaugeDraw` (10 aligned, unchanged)

Tries on the first arm's halves and the second arm's `x`. None kept.

- **`y` pinned to `$a3`, with `KEEP_LIVE(y)` after the packet's
  stores, and the first arm's `p[2]` stored before `p[4]`**: the halves
  are the original's (`andi $a1, $a0, 0xFFFF`, `sll $a0, $a3, 16`): 13
  aligned, 0 runs out of place. With `y` a hard register it is no longer
  an allocno, so nothing prefers `$a0` for it. Left: `a` and `c` swap
  (`$a1`/`$a0`). `c` is allocated first and skips `$a1`, which `a`
  prefers (the `andi`'s `$a1`). The `w >> 2` temporary also takes `$a3`
  (the hard `y`'s suggestion in `combine_regs`). `KEEP_LIVE` on that
  temporary after `y`'s `subu` gives it `$v0`, but the `subu` leaves the
  `j`'s delay slot (256 built). `c` pinned to `$a1` on top: 107-108, the
  frame's registers all move. With `c` pinned and no `KEEP_LIVE(y)`,
  12: `y << 16` takes `$a3`. With it inside the packet's block, 13-14.
- **The second arm's `x` through a pinned copy at its use**
  (`register int xx asm("$9") = x;`): folded by CSE (13). With
  `OPAQUE(xx)`, `x` takes the original's `$t1`, but the `andi` then
  goes in place into `$t1` (the hard copy's suggestion) and the stores
  move (15).
- What the original's first arm needs, from global.c's `find_reg` and
  `prune_preferences`. `a` prefers `$a1` (`a & 0xFFFF`'s) and `y`
  prefers `$a0` (`y << 16`'s). For the original's `c` `$a1`, `a` `$a0`
  and `y` `$a3`, `c` must not exclude `$a1`, and `a` must also prefer
  `$a0` (or `y` must not prefer it). The C hasn't produced those
  preferences yet.

## Group D87: `CModuleMr3::ProgressGaugeDraw` (10 to 6 aligned)

Still parked, 255 instructions (11 off by position, 2 runs out of place).

- **The marker's other corner in two variables shared by both arms**
  (`int px, py;` at the racer's block, before the arms): the first
  arm's far end `b` and the second's tip `x` are now `px`, the first
  arm's tip `y` and the second's far end `b` are `py`. Each is one
  allocno across both arms, so the conflicts of one arm count in the
  other. The original's registers fit that: `$t1` for the first arm's
  `b` and the second's `x`, `$a3` for the first arm's `y` and the
  second's `b`. `px` alone shared: 9; `py` alone: 10; both: 6. Sharing
  the arms' other locals as well (the first's `a` with the second's
  `w`, both `$a0`; the first's `c` with the second's `a`, both `$a1`):
  still 6, so they stay separate.
- The second arm is then the original's. Three of its workarounds are
  no longer needed and were dropped: `KEEP_LIVE(w)` in the first arm
  (group D73), `KEEP_LIVE(h)` in the second (D75) and the second arm's
  packet pointer pinned to `$a0` (D81). The others are still needed:
  without `OPAQUE(c)` 24, the first arm's `KEEP_LIVE(m)` 24, the
  second's 11, the first arm's pointer pin 13, `KEEP_LIVE(side)` 10.
- Left: the first arm's `a & 0xFFFF` and `py << 16` (`$a0`/`$a1`
  swapped, and their order). The first arm's `p[2]` before `p[4]`
  (also the permuter's best on this base) gives the original's halves
  and 0 runs out of place, but 20 aligned: `a`/`c` swap `$a0`/`$a1`
  and `py`/`col` swap `$a3`/`$t0`. On top of that, `py` pinned to
  `$a3`: 13; `px` to `$t1` as well: 38; the first's `c` shared with
  the second's `a`: 108 (the prologue's registers move); the first's
  `a` shared with the second's `w`: 24.

## Group D87b: `CModuleMr3::ProgressGaugeDraw` (6 to 1 aligned)

Still parked, 255 instructions (2 off by position: two instructions
swapped).

- **The first arm's `p[2]` before `p[4]`** gives the original's halves
  (0 runs out of place) but 20 aligned: `a`/`c` swap `$a0`/`$a1` and
  `py`/`col` swap `$a3`/`$t0` (group D87).
- **`col` pinned to `$t0`** on top: only `a`/`c` left, 8 aligned, 0 runs
  out of place.
- **`a` pinned to `$a0`** on top: `c` takes `$a1`, but `a & 0xFFFF` is
  then made in place in `$a0` (the hard register is the `andi`'s
  suggestion) and `py << 16` takes `$a1`: 5.
- **`a & 0xFFFF` in a variable pinned to `$a1`** (`register int al
  asm("$5") = a & 0xFFFF;`, used by `p[2]` and `p[4]`): the registers
  are all the original's, 1 aligned. Each of the three pins is still
  needed (without `col`'s 15, without `a`'s 8, without `al`'s 5).
- Left: the `andi` into `$a1` is scheduled before the colour's `or $v0,
  $t0, $s5`; the original has it after. Through a pseudo (the
  permuter's `p[2] = al; p[2] = p[2] | (y0 << 16);`, which drops the
  pin's effect) the `andi` goes after the `or`, as the original's, but
  into `$a0` again (5). Tried, none better: `al` declared first, after
  `p[5]`, or before the pointer; `p[1]` before `p[0]` or through a
  variable (6); `0x30000000 | col`; `(y0 << 16) | al` (2); `py << 16`
  pinned to `$a0` instead of `a` (9-11); `c` pinned to `$a1` or
  `KEEP_LIVE(a)` after the stores (106-108: the prologue's registers
  move).
- `tools/permuter_setup.py` missed a register-asm declaration right
  after another one (or right after any statement it had just hidden):
  it went on from after the `;` it had handled, so the next
  statement's `;` check was skipped. It now looks again from that `;`.

## Group D94: `CModuleMr3::ProgressGaugeDraw` (1 aligned to matching)

- **What was left**: the pinned `al` (`a & 0xFFFF` in `$a1`) went
  above the colour's `or $v0, $t0, $s5`. Read in `-fsched-verbose=5`:
  sched1 raises the `or` (a pseudo set once) when it becomes ready and
  places it right above its store, while the `andi` (a hard register's
  set, priority 1, never raised) loses every cycle to the stores'
  priority 2 and is placed second in the block, right after the
  packet pointer's load. sched2 then has the two ready together at
  equal priority and keeps sched1's order (the larger luid wins), so
  the `andi` stays first. Moving `al`'s declaration after `p[1]` or
  `p[5]` changes nothing: sched1's order is what counts.
- **The colour's word computed before a `DELAY_SLOT_BARRIER()`**
  (`u32 cc = col | 0x30000000; DELAY_SLOT_BARRIER();` before the
  pointer's load, `pp[1] = cc`): the `or` is the block's first insn,
  the rest (halves, pointer, stores) scheduled after the barrier as the
  original's. 6 aligned on its own: the hoisted 0x30000000 and
  0x6000000 swapped `$s5`/`$s6`. The constants' pseudos are numbered
  in expand's order and the loop hoists them in that order, so the
  first one made lives two insns longer and gets the later saved
  register; with `cc` first, 0x30000000 was made first. **0x6000000 in
  a variable before it** (`u32 hd = 0x6000000;`, `pp[0] = hd`) puts the
  original's order back: matched.
- With `OPAQUE(cc)` in place of the barrier: 8; the barrier without
  `hd`: 6; `hd` without the barrier: 1. Each of D87b's three pins is
  still needed (without `al`'s 15, `a`'s 5, `col`'s 8).

## Group D96 (tries, nothing kept)

`TrickMsg::Place` (11 aligned, unchanged). Measured on D83's c-arm form
(the 0x10 store through `q`, set in the first `do`, then
`DELAY_SLOT_BARRIER()` and the 0x10, 0x18 and 0x1C stores with no
`do`: 20 aligned, the row and `y` in `$a1`/`$a0` where the original has
`$a0`/`$a1`):

- **What differs is where the later stores go.** In the original the
  row dies at the 0x04 store's copy (`addu $a1, $a0`; `$a0` is reused
  for the 0x28 load right after), and the 0x18 store and the 0x1C
  store's copy (`addu $a2, $a1`) go through that copy, so the copy
  lives to the arm's end and the row's quantity is the shorter one. In
  ours the 0x18 and 0x1C stores go through the row, the 0x04 copy dies
  at its store, and local alloc gives that short quantity `$a0` first.
  The else arm has the same pattern (0x1C through `$a2`, a copy of the
  0x04 store's `$a1`).
- **Pointers shared by both arms** (#1176's lever: `short *p, *q, *r;`
  before the `if`, `p = row` for the 0x04 store and the ones after it,
  `q` for the 0x10 (c) / 0x18 (else) store, `r = p` for the 0x1C):
  CSE folds the copies into the row's expressions and the function
  comes out shorter (107-109 built, 40-51 aligned). With `p` set in
  the c arm only and the 0x04 and 0x18 stores through it, the c arm's
  row takes `$a0`, the 0x04 copy `$a1` and the 0x18 store goes through
  it, as in the original. But the 0x1C copy and `w`'s copy into `$t0`
  disappear (40).
- **Parameter copies** (#1184) on this base, all 63 subsets of `h, i,
  k, w, flags, c`: none under 20. `y` copied into the arm
  (`int yy = y;`): 20.
- **The row in a block-local** (`u8 *rw = (u8 *)h + (i << 1);`, every
  store through it), with `KEEP_LIVE(rw)` at the top, after either
  store, after the barrier, before the 0x1C store or at the end: the
  loops' copies go and the arm is shorter (39-42).

Lead: the 0x18 and 0x1C stores have to address the 0x04 store's copy,
not the row, while the copy itself survives. That points at the giv
the first `do` reduces (Group D28) being used past the loop. A `p` that
is set in the loop and used after it gave the right registers, but CSE
removed the copies.

## Group D100: `TrickMsg::Place` (11 aligned to matching)

The row's copies were never the `Put57` inlines' or the `do { } while
(0)`s': plain stores (`h->m_08[i] = w->m_24 - y - 10;`, no inline, no
`do`) give every copy of the original by themselves, in both arms. What
kept that form from being tried is the narrowing: a plain int read
stored into a short loads with `lhu` (16 aligned, the else arm then
differs only in `lhu`/`lw`). Read through a volatile box (the parameter
declared `volatile Box57 *w`, in the prototype too; chunk_32's caller
has its own `void *` declaration), the loads stay `lw` and the else arm
matches (5 aligned). The c arm's half width written in the 0x10 store
(`w->m_28 - (tw >> 1)`, no `hw`) matches the rest. Tried on the way: the
stores through `PutI57(h->m_08, i, v)` or a member `Set(i, v)` of a
`short[2]` struct (50-51), `Put57(&h->m_08[i], v)` without the `do`s
(55), an int temporary per store or an `(int)`/`(short)` cast (still
`lhu`, 16-50), a `volatile Box57 *vw = w;` local (matches too; the
parameter is plainer). The top's two workarounds (`D_800CBD5Ca[0]`, `*d
+ 3` in a local) are still needed (2 to 7 aligned without either). The
unused `Set57` inline went.

