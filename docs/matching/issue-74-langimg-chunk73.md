# The game's chunk_73: the memory card slots (#74)

The memory card code's slots (`Card73`, 0x46CC bytes each, through the
pointer `gCardSlots`; the loop that sets them up runs over one). A slot's
first word is its state, 0x12 when it's idle. The small functions:
- the slots made idle, then two of the card functions called;
- a request put on an idle slot (states 0, 9, 10 and 13, with up to four
  values);
- a slot's state read (8 and 9 read as 9, 10 and 12 as 10) and its last
  result;
- a slot made idle again;
- three settings and one more global stored.

Two of the larger functions (`CardDirRead`, still asm, and the parked
`CardUpdate`) use the device name format `"bu%02x:"`.

One file, `src/langimg/chunk_73.cpp`, 0x800A32A0-0x800A54F0.

17 functions: 14 match, 1 is parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **A pointer reloaded for every store.** Each field written through
  `gCardSlots[0][n]` reloads the pointer (a store through an `int *` may
  change it), and the slot's offset (`n * 0x46CC`, by shifts) is kept.
  The pointer is read split, so it's declared as an array of unknown size
  and used as `[0]` (the techniques doc's rule).
- **Which way the test goes.** Three of the requests branch to their work
  when the slot is idle and return 0 inline: `if (state == 0x12) { ...;
  return 1; } return 0;`. Written the other way round (`if (state !=
  0x12) return 0;`), their blocks came out swapped. `CardRequestSave`
  (whose fifth argument comes from the stack) matched the same way.

## The functions

| Function | State | Notes |
|---|---|---|
| `CardFileSave` | match | a save file's header written: its title in Shift-JIS, its icon, then the file created |
| `CardFileReadAll` | matches | a file read from the card in one go, polled |
| `CardFileErase` | matches | a file erased |
| `CardDirRead` | parked | the directory read: registers |
| `CardInit` | matches | the slots made idle |
| `CardQuit` | matches | a call, then 1 |
| `CardSetup` | matches | three settings stored |
| `CardRequestCheck`, `CardRequestLoad`, `CardRequestSave`, `CardRequestFormat` | match | requests on an idle slot |
| `CardErase` | matches | a call |
| `CardFreeSpace` | matches | a slot's last result |
| `CardState` | matches | a slot's state |
| `CardCancel` | matches | a slot made idle |
| `CardSetGameOnly` | matches | a global stored |
| `CardUpdate` | matches | the slots' state machine |

## Group C, continued

`CardFileErase` (a file erased from card n and taken out of its
directory, its space given back) matches, with `CardErase` passing its
two arguments through. The directory loop steps `p++, i++` in that order;
the result is set after the free space's update. `"%s%s%s"` is
`gCardPathFormat`, defined in `.rodata` after the function (a literal that
short would go to `.sdata` under `-G8`), then the unused `"bu%02x:%s"`.

## Group C, more functions

- `CardFileSave` (a save's header: `SC`, the icon's frame count, the
  blocks, the title converted to Shift-JIS by `CharToSjis`, the clut
  and frames copied, the file created unless flag 0x20) matches. The
  header is reached a second time through a `Head73 *` (for the clut's
  copy), which gives the original's extra saved register; the block count
  is computed before the header's stores, and rounded in two steps
  (`blocks *= 0x2000; hdr[3] = blocks / 0x2000;`); the title is read as
  `s8` for the `lb`. Its three strings (`"%s :%s"`, `"%s"` and the
  printf's) are defined after it in `.rodata`, as `gCardPathFormat`.

## Group C, the state machine

`CardUpdate` steps a slot's request: a 19-state switch (info, clear,
load, read, write, format and the idle poll), each state reading a
`CardSwResult`/`CardHwResult` status and moving on. It's parked with the
right shape: each state ends `r = gCardSlots[0][n].m_04; break;`, the
status stored and tested in one expression (`if ((... .m_08 = f()) !=
-1)`), and the five debug strings defined in `.rodata` before it. Still
different: `n` and `r` swap `$s2` and `$s1` (and the base's two copies
`$s5`/`$s3`), and ours is about 60 instructions longer, where the
original shares more tails (`m_00 = x; goto tail`).

Wave 4 (412 to 109 aligned, most of what's left the `j` targets after the
four extra instructions; every register now the original's). Measured state
by state (instructions from each jump-table label to the next, ours against
the original's), the 60 were in five states:

- **States 3 and 5: the same arm written twice.** The original keeps the
  slot pointer it read `m_08` through for `case 0`'s stores and recomputes
  it for `case 1`. `case 0: case 2:` gives the arm a label with two jumps
  to it, where CSE stops following, so every store recomputed the pointer;
  written as two identical arms (`case 0: ... break; case 2: ... break;`),
  each is reached by one jump, keeps the pointer, and cross-jumping merges
  the two afterwards. Where the original recomputes (state 3's `case 1:
  case 3:`), the shared label stays.
- **States 8 to 12: the status tested as it's stored.** `m_04 = f(...); if
  (!m_04)` reloads the field; `if ((m_04 = f(...)) == 0)` tests `$v0`, and
  states 8 and 12, 10 and 11 then cross-jump from the call on.
- **State 13: `gCardHwCounts` is volatile** (as chunk_72c declares it), read
  again for each of the two tests; and its inner switch has `case 2: case
  3:` before `case 0:`, so the range test falls into it.

Left (4 instructions): state 6's `r = m_04` after `if (m_04 == 0xE) m_00 =
0x12;` reloads the slots' base where the original reuses the register it
tested with, and state 17's `m_04 = 0; m_00 = 1;` reloads it too where the
original stores `m_00` through a copy of the tested pointer (`addu $v0,
$a0, $zero` in the test's delay slot) to jump into state 0's tail. A local
pointer for the arm, the case, the test or the read (8 forms) didn't do it.

Wave 5 matched it, with three more things:

- **The base read through a cast pointer.** `gCardSlots[0]` is an array
  element, which GCC 2.91 marks as in a struct (`MEM_IN_STRUCT_P`), so a
  store to a slot's field may alias it and the base is loaded again after
  it. `(*(Card73 **)gCardSlots)[n]` (an `INDIRECT_REF` of a cast, not of
  the array's address) is a scalar at a fixed address, which a field store
  through a varying address can't change: written so for state 6's test,
  its 0x12 store and the read of `r`, and for state 17's test and its two
  stores, the base is kept as in the original, and state 17's stores then
  go through the tested pointer into state 0's tail. An `__asm__` alias of
  the symbol did the alias part too, but with a `lui` of its own (a
  different symbol to CSE).
- **Block order.** Case 9 is written before case 8 (the original's code
  for 9 comes first, the jump table's entries unchanged), and state 15's
  cases in their code's order (`case 2: case 3:`, `case 0`, `case 1: case
  5:`).
- **The literals.** The four debug strings are literals in the calls
  (as `const` arrays defined before the function, C++ copied them into
  literals of its own, so each string came out twice); `"%d %d\n"` (8
  bytes, a literal that short goes to `.sdata`) is an array defined before
  them and read through an unsized `__asm__` alias (`D_800B7BFC_r`), since
  through the 8-byte array GCC reads it with `$gp`. The three jump tables
  are each 8-aligned in the original file, which `--jtbl-align=2` gets
  right only for tables that fall 4 bytes past an 8-byte boundary of this
  object's `.rodata`: `--jtbl-bias=4` (new in `tools/maspsx_plus.py`, in
  place of it in chunk_73's flags) pads each table to an 8-byte boundary
  counted from 4 bytes before the object's `.rodata`, which is the
  original file's.

## Group 5

- `CardFileReadAll` matches: a file read in one request (flags 0 opens it,
  rounds the size to 128-byte sectors and starts the read; flags 1 polls the
  event, retries up to four times and gives the progress in thousandths).
  As chunk_72's reads, the handle goes through a pointer (`fd =
  gCardAllFd; if ((*fd = open(...)) >= 0)`) and the poll's cases are
  written in the order of their code (-1, 3, 1, 2, 0).
- **Its jump table was 4 bytes late.** The chunk's `.rodata` starts at
  0x800B7B9C, 4 bytes into the original file's (which starts in chunk_72's,
  at 0x800B7B20). GCC emits a jump table with `.align 3`, which the
  assembler counts from the start of the object's section, so the table
  came out at 0x800B7BC4 and everything after it moved. `--jtbl-align=2`
  (a `tools/maspsx_plus.py` option, in chunk_73's flags) aligns the tables
  to 4 instead, which is where the original's fall. `tools/try_func.py`
  doesn't see it; `make` does.
- `CardDirRead` (a card's directory: the files listed with
  `firstfile`/`nextfile`, only the game's if `gCardGameOnly` is set, the free
  space counted, then each file's header read with `CardFileReadAll` and its
  title kept) is written and parked, 48 off in registers. It gave the
  directory entries their layout: the title at 0x28 (its first byte cleared
  when listed) and the header read at 0x68, 0x200 bytes up to the end of
  the entry, its title at 0x6C copied to 0x28 (`Title73`). The two branches
  for the flag are written out twice each, as the original's are (cross-
  jumped into one call); the "no files" and "done" results nested (`if
  (count) { if (!mode) {...} else r = 0x12; } else r = 0xE;`). What's left:
  in the polls, the original copies the count it just stored to another
  register for the compare, and every temporary after it is one register
  up from ours. No variant of the compare, and no permuter run, moved
  it.
- Both divide with checks; `--div-no-checks` is gone from the chunk's
  flags (no matched function of it divides).

## Group 5, wave 4i

- `CardDirRead` (48 off): the original keeps only the high halves of
  `gCardDirCount`, `gCardDirIndex` and `gCardSlots` in its registers (`sw $a0,
  %lo(gCardDirCount)($s4)`); ours keeps their full addresses there, which
  shifts every temporary after them by one register. Declared as
  scalars, these globals are 238 to 260 off. Sized arrays (`[4]`, `[16]`)
  change nothing. The card name `gCardDirPath` declared small comes out
  37 off, but only because it changes the register numbering; the
  original splits it, so this isn't it.

## Group 5, wave 8

- `CardDirRead` from 48 off to 45: `gCardDirCount[0] =
  gCardSlots[0][n].m_46C4;` in `do { } while (0)` (a greedy
  `tools/sweep.py` pass; nothing else). The copy it misses (the count
  loaded into `$a0`, stored, compared through a copy in `$v0`) is the one
  chunk_67's and chunk_68's normalisers miss: see "Open problems" in the
  techniques.

## Group 2x, wave 4

- Cast-pointer sweep (#679's `(*(T **)D_x)` for `D_x[0]`): in chunks
  66-74 and 15-29 only chunk_73's `CardDirRead` reads a base pointer
  as an array element (`gCardSlots[0][n]`); the cast form, with or without
  `gCardDirIndex`/`gCardDirCount` read the same way, leaves it at 45 aligned.

## Group 2ag, wave 4

- `CardDirRead` (45 aligned). A 35-minute `-j1` permuter run (17,100
  iterations, 625 to 455): every candidate compares the poll's count
  against a variable set by a statement before the switch's first case,
  never run (uninitialised), so none means the same. The natural form of
  the idea, a pointer to `gCardDirCount` set at the top or at the poll and
  the compare through it, in one or both polls: 50 to 63. The count
  stored in the compare (`gCardDirIndex[0] != (gCardDirCount[0] = ...)`) stores
  it only when `r == 1`, and is 47 anyway.

## Group 2ai, wave 4

- `CardDirRead` (45 aligned). A 90-minute `-j4` permuter run (88,600
  iterations, its score 625 to 430): five candidates, 10, 14, 21, 21 and
  76 aligned by `tools/try_func.py`, none valid. The 10 reads the count
  compared in case 1 (`gCardDirIndex[0] != new_var`) from a variable whose
  only store is dead code after case 0's `break`: an uninitialised pseudo
  live through the whole function, which takes `$s1` and moves the case's
  temporaries to the original's registers (its own compares are then
  wrong: `beq $v1, $s1` for the original's copy `addu $v0, $a0, $zero;
  beq $v1, $v0`). The 14 assigns `r = gCardDirCount[0]` inside the first
  compare and compares the second branch's with `r` (1): different
  results. Natural forms of the idea, the count stored to `gCardDirCount`
  kept in a local `c` and compared (set apart or chained `gCardDirCount[0]
  = c = ...`, with or without the store's `do { } while (0)`, `int` or
  `u32`, the compare against `c` or the global; 16): 45 to 48; with `c`
  also the divisor of `*out` (so it lives to the end, as the junk pseudo
  does), 65 to 73.

## Group D13

`CardDirRead` (45 aligned), X2's lead checked and not taken:
`gCardDirCount` read through a `const` alias at the two `!=` tests is 12
aligned, but 482 instructions for 478. The alias turns each test into a
reload (`lui`/`lw`) where the original compares against a copy of the
value just stored (`addu $v0, $a0, $zero` before the `beq`), so the count
is no sign of the right shape there.

## Group D20

`CardDirRead`: 45 to 15 aligned. In the game-only arm of the polls the
count pinned to `$a0` (`register int c asm("$4") =
gCardSlots[0][n].m_gameCount;`, stored to `gCardDirCount`), which puts
every temporary after it in the original's register (the `do { } while
(0)` around the store is no longer needed). Left:

- the comparison of `gCardDirIndex` against a copy of the count in
  `$v0` (`addu $v0, $a0, $zero` in the load's delay slot): with the
  count pinned, CSE compares `$a0` itself. A local copy of the pinned
  count (plain or in a `do`), the comparison the other way round, and
  `gCardDirCount` read through a volatile cast: no copy (the last one
  reloads).
- the other arm's count (`m_count`): pinned the same way, or with that
  arm's store in a `do { } while (0)`, `n`'s multiply comes out longer
  (481 to 485 instructions, 27 to 41 aligned), so it still takes `$v0`
  and the temporaries after it one register lower.

## Group D20b

`CardDirRead`: 15 aligned to a match.

- **The compare's copy.** Each arm's test is `DIR_MORE73()`, a statement
  expression: the index in a variable pinned to `$v1`, `gCardDirCount[0]`
  read into one pinned to `$v0` and passed through `OPAQUE`, then `i !=
  v`. Without the `OPAQUE`, CSE gives the re-read the count's register
  and combine folds the copy into the branch (16 off); without the
  index's pin, sched1 boosts its load (a pseudo set once) to just above
  the branch and the copy comes out first (4 aligned, 2 longer); without
  the copy's pin, 12 aligned.
- **The other arm's count** pinned to `$a0` as the first arm's: with the
  test written this way it no longer lengthens `n`'s multiply, and it
  fixes the temporaries after it.
- Tried on the way: a variable shared by both arms' tests (`cnt =
  gCardDirCount[0]` before the `if`: CSE keeps it as the class's first
  register, so the copy stays, but in the block before the `r == 1`
  test, 4 aligned with the registers right); the same assignment inside
  the condition (combine folds the copy, 48); the shared variable reused
  from case 0 (57).
