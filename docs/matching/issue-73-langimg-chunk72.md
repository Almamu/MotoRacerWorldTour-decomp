# The game's chunk_72: memory cards and the CD loader (#73)

The memory cards' state (two ports, their slots sorted by what's in
them, the files of a directory), the card events' handlers and counters,
and the loader the game reads its packs with: a CD reader with retries,
a pack's header and blocks found by a hash of their names, a CRC check.
Also a glyph lookup for text and a fast fill. `src/langimg/chunk_72.cpp`,
0x800A1110-0x800A32A0, cut in three since Group 5, wave 7: chunk_72 to
`MemFill`, chunk_72b (`CharToSjis` alone, built with
`-fno-cse-follow-jumps -fno-cse-skip-blocks`) and chunk_72c from
`CardSwOnIoe` on.

59 functions: 56 match, 3 are parked, none is still asm (after group 5, wave 7).

## The settings

GCC 2.91.66 (2.95.2 gave the same so far), `-G8`, split addresses,
divisions without checks, four small globals (`langimg.chunk_72_*`).

`-G8` matters here as in chunk_45: most of the globals this file reads
are split into `lui`/`lw %lo`, so GCC can't have thought them small;
they're declared as arrays of unknown size (`extern int gCardSwResult[];`,
used as `gCardSwResult[0]`). Declared as `int`s they came out as one `lw`
macro.

## The types

- `Card72` (`gGameState`): the cards' state. The directories' positions
  (0x40) and the current one (0x7C), flags, two lists of 0x4C-byte
  objects, five slots of 8 bytes, a table of pointers into itself
  (0x1630), the file to start at, the state (0x16A8), the slots in use
  (0x1700) and their counts (0x1714).
- `Pack72`: a pack's header: the blocks' count, flags (8: sorted by
  hash), the blocks' size, the blocks from 0x10. `Blk72`: a block's CRC,
  size, position on the CD and name hash.

## The functions

| Function | State | Notes |
|---|---|---|
| `GameState::SeriesStart`, `GameState::SeriesNext` | parked | the file to start at; the next one: registers (14 and 32 off) |
| `GameState::ClearPoints` to `GameState::Rank` | match | the slots cleared, sorted by their counts (`qsort`) |
| `GameState::RankOf` | matches | a slot's index |
| `GameState::SetFlagPtrs` to `RaceFlagsClear` | match | pointers, positions, the cards' first user |
| `LoadingSpinnerDraw`, `ShowPicture` | match | the loading spinner; a picture shown |
| `GameInit` | matches | the game started (group 5, wave 2) |
| `GameStartHook` | matches | |
| `VrmTableFill` | matches | the sounds' data by id (the data pointer declared small) |
| `CdReadingBegin` to `CdFindFile` | match | the CD's start, a file searched for twice |
| `CdReadSectors` | matches | the CD reader |
| `Archive::FindEntry` | matches | a block by its name's hash |
| `OpenArchive` | matches | a file's header, its entries' positions |
| `Archive::LoadEntryData`, `Archive::LoadEntry` | match | a block read with a CRC check; a block by name |
| `CdMusicPlay` to `MemFill` | match | wrappers, a fast fill |
| `CharToSjis` | matches | a character's glyph (chunk_72b, with its own flags; wave 7) |
| `CardSwOnIoe` to `CardEventsClear` | match | the card events' handlers and counters |
| `CardEventsOpen` | matches | the card's events opened |
| `CardEventsClose` to `CardHwResult` | match | the events closed and tested |
| `CardFileRead`, `CardFileWrite` | match | a card file read and written a sector at a time |

- **`volatile` for what the card's events change.** The handlers' event
  codes and counters are written from the events: declared `volatile`,
  the clear (`CardEventsClear`) reloads each counter after zeroing it as
  the original does, and the handlers keep their stores in order.
- **Arguments evaluated in order.** `ChampCurrentAtLastRace` calls `ChampProgressCurrent`
  first, though its result is the second argument: it was read into a
  local first.
- **A second counter for a second loop.** `GameStateInit`'s two
  count-down loops matched with a counter each.
- **A test the other way.** `if (!f()) return -1; return 1;` and the
  reverse lay their branches out differently (`CdStart`).

## Second pass

- `GameState::RankOf`: the search walks a pointer down with a post-decrement in
  the test (`if (*p-- == x)`), which puts the decrement in the compare's
  delay slot.
- `Archive::LoadEntryData`: chunk_74's `CrcTableReset` is `void` (it was declared
  `u32` here), and the CRC test is `b->m_crc != crc`.
- `Archive::LoadEntry` matched as it was, once `Archive::LoadEntryData` did.

## Group C follow-up

- `LoadingSpinnerDraw`: the loading spinner, 32 three-point lines (`LINE_G3`,
  written as words) out from (460, 425) through the sine table, their
  length swinging between 11 and 16. The next angle is computed after the
  first point's products, as the original's `addiu`.
- `ShowPicture`: a picture shown full screen (the named one, else the
  default `gDefaultPicture`) through chunk_58's buffer functions. The rectangle
  is set field by field (`w`, `h`, `x`, `y`); `setRECT` is a function in
  this build's headers.

## Group C, continued

- `CardEventsOpen` (the card's eight events opened, then enabled) matches,
  with the events' globals indexed `[0]` as `CardEventsClose` has them.
- `GameInit` (the game started: the cards, the GTE, the sound, the
  spinner, the display and its 49-argument layout call) is parked one
  instruction off: the original sets the 1 it keeps in `$s0` in the delay
  slot of `GameState::Reset`'s call; GCC puts it in `ResetCallback`'s, which
  shifts the rest.

## Inline helpers and small symbols

- `VrmTableFill` (the 163 sounds' data found by their ids) matches. The
  data pointer `gVrmData` is read with its own `lui` inside the loop in
  the original; declared as a plain pointer (`extern char *gVrmData;`,
  small by size, not one of the chunk's small globals) GCC addresses it
  `$gp`-relative and maspsx expands each read into `lui`/`lw`, which loop
  optimisation can't hoist. The counter first, then the output pointer,
  then the ids gave the original's saved registers.
- `CdReadSectors` stays 2 off (the hook's address's high half in `$v1`);
  not tried with these changes.

## Group C: more functions

- `CdReadSectors` (the CD reader) matches, from 2 off. The hook it calls at
  the end is a global pointer read once: declared as a 4-byte object, GCC
  reads it `$gp`-relative and maspsx expands that into a `lui` and a `lw`
  through the same register, where the original builds the high half in
  `$v1` and loads into `$v0`. Declared unsized (`extern Hook72
  *gCdReadHook[];`, read as `gCdReadHook[0]`), GCC builds the address itself
  and picks the original's registers.

## Group 5

- `CardFileRead` and `CardFileWrite` match: a file on the memory card read
  and written in 0x800-byte sectors whose last word is the running sum of
  what came before (`Crc32`), the write read back to check it. Both
  are two steps (flags 0 opens and starts, flags 1 polls the card's event,
  retries up to four times and gives the progress), the shape of chunk_73's
  `CardFileReadAll`; their tails are `goto`s into the retry and the next
  sector's read, which the original has (`next:`, `again:`, `rewrite:`).
- **They divide with checks.** Both divide the event count by a variable
  (the progress), and the original has ASPSX's divide-by-zero and overflow
  checks there. No matched function of the chunk divides, so the chunk's
  `--div-no-checks` came from the defaults: it's gone from chunk_72's
  (and chunk_73's) maspsx flags.
- **The file's handle through a pointer.** The original builds the
  handle's `%hi` before `open` (in the delay slot of the call before) and
  keeps it in a saved register: `fd = gCardRdFd; if ((*fd = open(...)) >=
  0)`. Stored directly, the `lui` came after the call.
- **A stored count read back.** `CardFileWrite` stores the block count and
  then 33 times it; the `lui`s of the two came out in the original's order
  with `gCardWrLeft[0] = (size + 0x7F8) / 0x7FC; gCardWrEvents[0] =
  gCardWrLeft[0] * 33;`, not through a local.
- The slots' buffer (at 0x26BC, chunk_73's `m_3C[16]`) is a `CardSlot72`
  here: 0x7FC bytes and the sum after them.

## Group 5, wave 2

- `GameInit` (the game started) matches. The cards' state goes to
  `GameState::Reset` as one `la` through a second, small declaration of the
  symbol (`extern int D_800D4898_s asm("gGameState");`, passed as `(Card72
  *)&D_800D4898_s`): a macro of two instructions can't go into the call's
  delay slot, so reorg takes the `1` kept in `$s0` from after the call, and
  `ResetCallback`'s slot stays a `nop`. As the struct, GCC split the address
  and put its `addiu` in the slot. The last difference was `$v1` for
  `g->m_04` after `DisplayBase::MakeScreens`'s call: declared returning `int` (it ends
  with `ScreenList::Make`'s call, whose result it leaves in `$v0`), it matched.
- `GameState::SeriesStart` (the file to start at) is still parked: the original copies
  the clamp's upper bound (`*gSeriesTable - 1`, in `$v1`) to the result's
  register before the compare; GCC compares the result itself. A ternary,
  `if`/`else`, a `d` local for `gSeriesStartEntry[0]`, the compare's operands either
  way and a 10-minute permuter run kept it at 14 or worse.

## Group 5, wave 4

- Tried and failed: wave 3 went back to `GameState::SeriesStart` (14 off, the clamp's
  bound copied to the result's register before the compare) and
  `CharToSjis` (a character's glyph, 23 off, the endings' order) and got
  neither closer. Both are left for a fresh idea.

## Group 5, wave 5

- `GameState::SeriesStart` (14 off): the original keeps the minimum's two values
  apart (`v` in `$v0`, set from `m` before the test, which then overwrites
  `m`'s `$v1`); GCC merges them. Ternaries (24), the minimum's branches
  either way round, `v` assigned first or the limit read once (all 14), and
  a permuter run: no closer.

## Wave 4g: register priorities from the dumps

- `GameState::SeriesStart` (14 off): the original keeps the copy `v = m` (`$v0`
  from `$v1`); here cse retargets `m`'s set to `v` and the copy goes
  (the `-da` dumps: it's there in `.jump`, gone in `.cse`). Written as
  `if (!(m < gSeriesStartEntry[0])) v = gSeriesStartEntry[0]; else v = m;` the copy and
  the original's shape come back, but the argument isn't copied to `$a2`
  (the original needs `$a0` for the count's pointer) and every register
  after moves (24 off), so it stays parked as it was.

## Wave 4h

- `CharToSjis` (23 off): with `if (punct == 0) return ...; punct +=
  0x1F; return gSjisPunct[ch - punct];` the two endings come out in the
  original's order and `punct + 0x1F` is its own `addiu`, but cse then
  follows the digits' jump (`punct` is known to be 0 there) straight to
  the range's ending, which drops the digits' `range = 0` and its jump
  (58 off). The same happens with a result variable and an if/else, or
  `goto`. The original keeps that jump, so the test it jumps to isn't
  one cse could fold.
- `GameState::SeriesStart` and `GameState::SeriesNext` match. Both load the file count
  through `gSeriesTable` split (`lui $v0`, then `lw $a0, %lo(...)($v0)`),
  which GCC does for an array, not for the `int *` it was declared as:
  with `extern int *gSeriesTable[];` read as `*gSeriesTable[0]`,
  `GameState::SeriesNext` matched as it was written, and `GameState::SeriesStart` with the
  copy in an else arm (`if (!(m < x)) v = x; else v = m;`, the form that
  was 24 off before). chunk_36b reads the same global (`CModuleMr3::EndMenuRanked`,
  `CModuleMr3::RaceReset`).

## Group 5, wave 6

- `CharToSjis` (23 off): with `-fno-cse-follow-jumps
  -fno-cse-skip-blocks` both (either alone changes nothing), the shape
  that ends `if (punct == 0) return <range>; punct += 0x1F; return
  gSjisPunct[ch - punct];` keeps the digits' `range = 0` and its jump (18
  off, from 58: what's left is `punct` in `$v1` and `range` in `$a1`, where
  the original has `$a1` and `$a2`), so it's cse's path following that
  takes the digits' jump straight to the range's ending. The flags break
  three of the chunk's matched functions (`LoadingSpinnerDraw`,
  `CardFileRead`, `CardFileWrite`), and the committed shape gets no closer
  with them (23), so nothing was committed. `range` left uninitialized:
  64 to 66.
- `Archive::FindEntry` (a block by its name's hash) from 74 off to 40: the
  probed entry through a pointer `p` (`p = (Blk72 *)(e + mid * step); x =
  p->m_hash;`, then `r = p;` when found, the original's `addu $s3, $v1`:
  57), the five early `return r;`s as `goto out;` to one `return r;` at
  the end (they returned a constant 0: 51), and the linear walk's `e +=
  step;` in `do { } while (0)` (a `tools/sweep.py dowhile` find: 40). Left,
  registers: the step and the result in each other's saved registers
  (`$s5` and `$s3`), and the binary search's hash in `$t0` in the
  original, with each probe's hash loaded into `$v0` and copied into `x`
  in the loop's delay slot (a temporary for the load, the loop as
  `do { } while`, or the last entry's address computed before the first
  test: 40 to 58).

## Group 5, wave 7

- `CharToSjis` matches, in chunk_72b. Compiling chunk_72 with and
  without `-fno-cse-follow-jumps -fno-cse-skip-blocks` (each function's
  words compared, relocated fields and `j`/`jal` targets masked, the parked
  ones with `-D NON_MATCHING`) changes `LoadingSpinnerDraw`, `CardFileRead` and
  `CardFileWrite` only, none of them next to `CharToSjis`, so the chunk
  is cut on both sides of it (chunk_72c from `CardSwOnIoe`, its strings
  `.rodata` cut with it at 0x800B7B48 and 0x800B7B60). With the flags, two
  changes from wave 6's 18-off shape: the endings as one result `r` set in
  an `if (punct != 0) ... else ...` and returned (`punct` and `range` take
  `$a1` and `$a2`, the index chain `$v0`, the table `$v1`: the original's),
  and the index as `ch - (short)(punct + 0x1F)`: without the cast, fold
  turns `ch - (punct + 0x1F)` into `ch - 0x1F - punct` before the RTL is
  made (2 off); as `punct += 0x1F` or a temporary the sum shares `punct`'s
  register (4 and 14 off). Without the flags this C is 55 off.

## Group 5n

- `Archive::FindEntry` from 34 off aligned (40 by position) to 12, registers
  only. The probe's copy (`lw $v0`, then `addu $a0, $v0` in the loop's
  delay slot, with the exit test on `$v0`) comes from reading each probe
  into a variable of its own, copying it into `x` and testing the read
  value after the copy: `y = p->m_hash; x = y; if (hash == y) break;`,
  the loop an `if (hash != x)` around a `for (;;)`. `y` is used after the
  copy, so it doesn't die there and combine can't fold the load into `x`;
  CSE keeps `y` for the test as it is the later-used register. The first
  probe goes straight into `x` (`lw $a0`, as the original's). The last
  entry's address is taken into a local before the first test (`Blk72
  *last = ...;`), so the multiply comes first as in the original; a
  `do { } while (0)` around the first probe's address (a `tools/sweep.py`
  find) took it from 31 to 20 aligned. Left: the step and the result in
  `$s3`/`$s5` swapped. `tools/regprio.py`: the step (9 refs over 58
  insns) goes before `h` (6 over 48) and the result (4 over 69); the
  original has them in the other order (result, `h`, step). A `do { }
  while (0)` around the result's sets or the return, or none around the
  linear search's `e += step`, doesn't reorder them.

## Group 2t, wave 4

- `Archive::FindEntry` matches, from 12 off aligned (the step and the result
  swapped in `$s3`/`$s5`). The result is set where each search finds its
  block: in the binary search's loop (`if (hash == y) { r = p; break;
  }`), in an `else` for its first probe, and in the linear search,
  written as `for (;;) { if (hash == e->m_hash) { r = e; break; } if
  (!--n) goto out; e += step; }`. Set in the loops, the result's
  references count at their depth (matching_techniques.md, "A result set
  inside the loop"): 4 refs to 8, ahead of `h`. That alone left the step
  first; the two `do { } while (0)` from earlier sweeps (the first probe's
  address and `e += step`) weighed the step's references as in a loop,
  and without them it drops below `h` (9 refs to 7): result, `h`, step,
  as the original.
