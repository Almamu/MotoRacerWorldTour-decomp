# The game's chunk_71: the memory card menus (#72)

The menus around the memory cards and the sound options: their key
handlers (the volumes up and down), the menu music, the sprites drawn in
pairs of frames, the cards' state reset and updated, a data file's name
(`Data\DB_D_n.sdf` from `Data\DB_X_X.sdf`, built on first use) looked for, the
sound settings applied, groups of named entries, an LZ unpacker and the
open of `\MR3.DAT`. One file, `src/langimg/chunk_71.cpp`,
0x8009F180-0x800A1110.

57 functions: 55 match, 2 are parked (after group 5, wave 3), none is still asm (`MenuSaveOpen`
matched during chunk_70, #71, once `CardInit` was declared `int`).

## The settings

As chunk_72: GCC 2.91.66, `-G8`, split addresses, divisions without
checks, seven small globals (`langimg.chunk_71_*`).

Here the pointer globals (`gDisplay`, `gBootInfo`, `gGameStatePtr`) are
loaded with `lui $a0` and `lw $a0, %lo(...)($a0)`, in one register: the
assembler's expansion of a one-instruction `lw`, so GCC thought them
small and they're declared as scalars. chunk_72's split loads (`lui $v1`,
`lw $v0, %lo(...)($v1)`) came from arrays. The registers tell which.

## The types

- `Menu71`: a menu, with its sound objects (0xA80, 0xA84, whose sprite at
  0x60 is a `Spr71`), its mode (0xA90), flags, the sound options
  (0xA98) and the saved settings (0xA9C).
- `Spr71`: four arrays of 18 frames (0x00, 0x48, 0x90, 0xD8), drawn two
  at a time, and the frame drawn and to draw.
- `Card71`: the cards' state as chunk_72's `Card72`, with a word of flags
  at 0x158 cleared through bitfields.
- `E71`: an entry with a value, a name of 3 characters, two shorts;
  `Group71` five of them and one more.

## Group C, continued

- `GameState::ChampRaceDone` (a file loaded from the card: its flags, the next
  directory tried, the slot marked) is written and parked, 14 off. The
  current directory read once into a local for its two calls, and
  `gRaceVarBonusTrack` declared unsized (so its address is built as the
  original's), took it from 169 to 14; left are two saved registers
  swapped and one bit's test (`xori` where the original has `andi` then
  `bnez`). `Card71` now names 0x80, 0x84, 0x150, 0x162C and 0x1630.

## The functions

| Function | State | Notes |
|---|---|---|
| `MenuSaveOpen` | matches | a menu's sound started (with `CardInit` returning `int`) |
| `MenuSaveClose` | matches | a menu's sound stopped (group 5, wave 2) |
| `MenuSaveHandle` to `MenuOptionHandle` | match | the sound options' keys, the menu music, saving the options |
| `MenuOptionClose` | matches | seven words saved or restored (wave 3) |
| `MenuWorldEndDraw` | matches | a line drawn between two picked points (group 5, wave 2) |
| `MenuWorldDisp` to `MenuTrafficOpen` | match | the sprites' frames |
| `GameSetup` | matches | the game set up once (wave 3) |
| `DbFileName` to `RecordTable::ClearRacers` | match | the data file's name, names, entries, groups |
| `RecordTable::Insert` | matched | a name added to a group |
| `RecordTable::SetOne` to `MemCopyBack` | match | an entry offered a value, the data file looked for, a backward copy |
| `LzssDecompress` | matches | the LZ unpacker (group 5, wave 2) |
| `OpenMainArchive` | matches | `\MR3.DAT` read |
| `LoadFile` | matches | a file loaded, unpacked if LZSS |
| `ChampProgress::Init` to `SoundSettingsApply` | match | constructors, the sound settings applied |
| `GameStateCurrentName` | parked | the current cell's name: a register (third pass) |
| `GameSettingsDefaults` | matches | the settings' defaults |
| `GameSettingsInit` to `GameState::ChampChoose` | match | the cards' state set up, reset, updated, a directory chosen |
| `GameState::ChampRaceDone` | matches | a file loaded from the card |

- **Locals read first.** The four volume handlers matched with the menu
  and the key's code read into locals before anything else.
- **Callees returning `int`.** The sprite draws (`WorkBuf::DecodePicture`) and the
  key bindings' registers after the calls came right with `int`
  returns, as the techniques say to try first.
- **A stack array's address kept.** `DbLoad` passes a local table
  of eleven pointers through a saved register, `void **p = t;`: here the
  original does keep it (the open problem's opposite).
- **Four arrays, not two.** The sprite's frame tables were first two
  arrays of 36; indexing the second half with `[18 + i]` added the 18
  before the index, where the original adds 0x48 to the address: they're
  four arrays of 18.
- **Items, not bytes.** `&r->m_28[k - 1]` over 32-byte items matched
  where `r->m_28 + k * 32 - 32` didn't (`MenuWorldOpen`).
- **A variable reused.** The LZ unpacker keeps its copy's length in the
  same variable as the packed word it came from.

## Third pass

- `GameStateCurrentName` written and parked (35 off): the card's current cell
  name, from `m_36C[row][col]` or from `m_15C`, through a local `int t[3]
  = {2, 1, 0}` (GCC copies its initializer from `.rodata`, as the
  original's `D_800B7B14`). The tests came out right with a `goto` to a
  shared `return 0`; the card stays in `$a3` where the original has
  `$a2`, so the copy uses `$t0`-`$t2` rather than `$a3`-`$t1`.
- `GameSetup` written and parked (21 off): the game's state set up
  once (the cards' counter object built with `__builtin_new` and its
  constructor `HudList::HudList`, the tracks' laps copied to `gTrackTypes`,
  `ModuleRunner::Post` started). The original computes `gDisplayTable`'s address
  again for its second call; GCC keeps it in `$s0`.

## Group C follow-up

- `LoadFile`: a file of the pack loaded into the caller's buffer or
  near the end of the largest free block, unpacked in place when it
  starts with `LZSS` (`MemCopyBack` moves it up, `LzssDecompress`
  unpacks), the block shrunk to fit. The packed offset is computed with a
  temporary (`int k = len - 0x1400; ... (n - k) & ~3`), and the flag for
  the own buffer is declared after the length: with `own` first, the
  name and the pack's address came out in swapped saved registers.
- `GameSettingsDefaults`: the settings' defaults, words of the block written
  through an `int *` (the block reaches past `Three71`'s fields into the
  card's), the three blocks of five reset between them. The stores are in
  address order except three pairs, and the loop's counter is `unsigned`.

## Inline helpers and small symbols

- `GameState::ChampRaceDone` (a file loaded from the card) matches. The test of the
  flags' bit 1 is an empty `if` with the work in its `else` (`if ((f >> 1) &
  1) {} else if (k < 2) ...`), which gives the original's `andi`, `bnez`
  and both saved registers; written `if (!(...))`, GCC used `xori` and
  swapped the card's area and the saved slot. The flags word at 0x1628 is a
  `u32`, for the `srl`.
- `GameSetup` (the game set up once): 21 off to 12, with `gDisplayTable`
  and `gGameState` declared small so each address is one `la` at its use.
  Left: the last call's stack arguments stored in another order.

## Group C, more functions

- `MenuWorldEndDraw` (a line between two points picked on the camera's
  view, packed as a LINE primitive): 7 off. The two points are one
  `Pt71 pt[2]` so they sit at 0x10 and 0x14 (two locals are 8-aligned),
  with their pointers declared in late blocks; `(x - 2) & 0xFFFF` gives
  `lh` where `(u16)(x - 2)` doesn't. `ADD_PRIM(gOt + 1,
  gPacketNext)` called directly gives the original's loads. Left: the
  macro's registers, `$a0`/`$v1` where the original has `$a1`/`$a0`; with
  the macro's outputs swapped it's 5 off, but that breaks other matched
  packets, so `ui.h` stays.
- `RecordTable::Insert` (a name added to the 5-entry group): 80 off. The copy
  loop is right through a pointer stepped down (`E71 *q = &g->m_e[j];
  q->f = q[-1].f`), which gives the original's strength-reduced field
  pointers; indexed directly, GCC expands the multiply by 12 into shifts.
  Left: GCC rotates the two search loops, where the original keeps each
  test at its loop's top (`for (;;)`, a `goto` out and a single loop
  tried).

## Group 5, wave 2

- `LzssDecompress` (the LZ unpacker) matches: the word loop's store is
  `STORE_UNALIGNED` (`include/match.h`), as the boot executable's
  `LzssDecompress`, the same loop; through the packed `U32P` struct GCC
  scheduled the count's decrement before the `swl`/`swr`.
- `MenuWorldEndDraw` (a line between two picked points) matches with the link
  as `ADD_PRIM_E`, the statement-expression form: `ADD_PRIM`'s `do { } while
  (0)` counts as a loop and weighs its operands more, which gave the link's
  temporaries `$a0` and `$v1` (the original's are `$a1` and `$a0`).
- `MenuSaveClose` (a menu's sound stopped) matches with the sprite read into
  a local before the flag's store (`Spr71 *p = s->m_60; m->m_A94 &= ~0x200;
  CardTask::Free(p);`): the menu is then live while the argument is loaded, so
  GCC copies it to `$a1` and the sound takes `$a0`, as in the original.
- `MenuOptionClose` (seven words saved or restored) is one instruction off, from
  49. The block's address is one `la` in each branch through a small alias of
  `gGameSound` (`gGameSoundSmall`, an `asm` label), which also keeps the branch's
  delay slot empty, as the original's. Left: the original passes
  `gGameSettings + 0xE0` as an `la` of the symbol and an `addiu` of 0xE0 in the
  call's delay slot; GCC folds the offset into the `la` (through a small
  alias, a local pointer, an index or the cards' block at `gGameState`
  alike), which leaves the slot empty.
- `GameSetup` stays 12 off (the last call's stack arguments stored in
  another order); `ModuleRunner::Post` is already variadic here.

## Group 5, wave 3

- `MenuOptionClose` (seven words saved or restored) matches. The address passed
  to `SoundSettingsApply` is a pointer set to `gGameSettings` in both branches (`q =
  (u8 *)&gGameSettingsSmall;` at the end of each) and `q + 0xE0` passed. The two
  sets are the branches' same last instruction, so cross-jumping merges them
  into one `la` after the join; that happens after combine, so the 0xE0 is
  never folded into it and stays an `addiu` of its own, which reorg puts in
  the call's delay slot, as the original's. Set once after the `if`, or
  written as `gGameSettings + 0xE0`, GCC folds the offset.
- `GameSetup` (the game's state set up once) matches, from 12 off. The
  counter's result is held in a local (`int t = DisplayTable::Find(...)`), the two
  flags stored next (`gGameDemo = 0;` first, then `gGameBonus = -1;`) and
  `gCardPagesDisplay = t;` last before the call. Stored straight from the call, the
  last call's stack arguments were computed after the store and took `$v0`
  and `$v1` in another order; with the store last, `0x11` is loaded while
  `$v0` still holds the result, into `$a3`, as in the original.

## Group 5, wave 5

- `RecordTable::Insert`: 80 to 72 off, the new entry's `m_08` stored last (a
  greedy `tools/sweep.py swap` run). No `-fno-*` flag helps.

## Wave 4h

- `GameStateCurrentName` matches, from 35 off. The level pointer `gTrackList` is
  loaded split here (`lui $a0`, `lw $v1, %lo(gTrackList)($a0)`), so it's
  read through a third declaration as an array (`extern Lvl71
  *D_800C6710a[] asm("D_800C6710")`, `D_800C6710a[0]->m_04[k]`; now `gTrackListArr`); that
  alone was 32 off. A permuter run then found the rest: the lookup into
  the local table in a variable of its own (`int j = t[...];`) before the
  cell's address. The card then gets `$a2` and the table's copy
  `$a3`-`$t1`.
- `RecordTable::Insert` from 72 off (14 aligned) to 2, with `-fno-cse-follow-jumps`
  for the chunk (no other function in it changes; `-fno-cse-skip-blocks`
  too would break `GameState::ChampRaceDone`, so not chunk_72b's pair). The search
  loops are written with gotos: the ascending one as `x = p->m_00; up: if
  (x < a) { p++; if (++i >= 5) goto out; x = p->m_00; if (!~x) goto end;
  goto up; }` (the compare computed before the jump back, as the
  original's `j`), the descending one as `if (a < (u32)p->m_00) do { p++;
  if (++i >= 5) goto out; x = p->m_00; } while (~x && a < x);`, and the
  `-1` test reading memory (`if (~p->m_00)`), not `x`. `p++` before the
  count's test puts it in the `goto out` branch's delay slot, and the new
  entry's `m_08` is stored before its name again. Without the flag the
  descending loop compares the `-1` test's register: CSE follows the jump
  into the `else` and reuses that load, where the original reads the
  entry again (`lw $v0, 0($t0)`); 5 off aligned. Left: `r = 1` before the
  copy loop's guard, the original's in the guard branch's delay slot (no
  placement of `r = 1`, `r++` or `r = i < 5` moves it).

## Group 5n

- `RecordTable::Insert` matches, from 2 off: the copy loop gets an `if (i < 4)`
  of its own around the `for`. With only the `for`'s guard, `j = 4` is
  set in the guard's block, just before its branch, and reorg fills the
  branch's delay slot with it (the nearest insn it can move); in the
  original `j = 4` is in the loop's preheader, so the slot gets `r = 1`.

## Group 2ac, wave 4

- `RecordTable::Insert`: the ascending search's `goto up` loop stays; as a
  `for (;;)` with the two tests as `break`s, about 75 off.
