# The game's chunk_25: a list of six, a class keeping five globals (#26)

A list of six 20-byte entries, each with a flags word of bitfields (a
20-bit key at bit 12 and six 2-bit fields), added to and searched; a
class that saves five globals in its fields and sets them back before
its calls; an object holding eight 0x50-byte items, claimed and set up
from varargs by kind; and their constructors and destructor. One file,
`src/langimg/chunk_25.cpp`, 0x8004316C-0x800452BC.

25 functions: 24 match, 1 is parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals; `-fmove-all-movables` (group 2f, wave 4: every matched function
still matches with it).

## Notes

- **Bitfields cleared in three stores.** `GameMenuKeys::Init` resets each
  entry's flags with three stores: two fields at a time, one, then two;
  the statements in that grouping (with the entry's other fields set
  between them) matched.
- **Loops that aren't rotated.** `ModuleRunner::Post` searches its eight items
  with the bound tested at the top and the result at the bottom: `while
  (!t) { if (i >= 8) break; ... }` (the result known 0 on entry, so GCC
  drops the first test). Its varargs list is read with a `goto` loop
  after the array's address taken into a local (the original hoists it).
- **An empty `case 0`** makes the item's kinds a jump table from 0.

## Second pass

- `ModuleRunner::Post`: the list's index as a byte offset (`(char *)q + (n << 2)`); the word after its jump table, which its `.s` carried, spelled out in `.rodata` (`D_800B74B0`).
- `GameMenuKeys::Find`: the found entry returned out of line (`goto found`), the counter set before the pointer.
- `GameMenuKeys::FindCurrent`: the search with its test at the top (a `goto`), the pointer set right after the count.
- `CModuleKeep::Start`: `CobjetAngles::Clear` declared as defined, without arguments (passing `k` kept it in another register).

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleGameMenu::FillResultPages` | matches | the results' screens filled in by their definition's name (group D65) |
| `GameMenuKeys::Init` | matches | the list reset |
| `GameMenuKeys::Add` | matches | an entry added |
| `GameMenuKeys::FindFrom` | matches | entries searched |
| `GameMenuKeys::FindCurrent`, `GameMenuKeys::Find` | match | entries searched |
| `GameMenuKeys::FindNext`, `GameMenuKeys::Current` | match | the next entry, the current one |
| `CModuleGameMenuEntry13`, `CModuleKeep::Detach` | match | return 1 |
| `CModuleKeep::CModuleKeep` | matches | the class's constructor |
| `CModuleKeep::Start` | matches | the globals cleared, then the base's calls |
| `CModuleKeep::Create` to `CModuleKeep::Destroy` | match | the five globals cleared or set back, around the base's calls |
| `CModuleKeep::SetLayoutV`, `CModuleKeep::SetLayout`, `CModuleKeepDelete` | match | a message formatted through a `va_list` |
| `ModuleRunner::ModuleRunner`, `ModuleRunner::~ModuleRunner`, `ModuleMsg::ModuleMsg` | match | the items' constructor and destructor, an item's |
| `ModuleRunner::Tick` | matches | the timer's tick and the frame's time |
| `ModuleRunner::Post` | matches | an item claimed and set up from varargs |

## Near-misses pass

- `CModuleKeep::CModuleKeep` and `ModuleRunner::Tick` match: both matched with
  `-mno-split-addresses`, which the chunk can't take (it shortens the
  matched `ModuleRunner::Post`), so the one symbol each needs as an `la` is
  declared small instead (`extern int gCModuleKeepVtable;` and `extern int
  gTimer;`, used through `&`), each used only in that function.

## Group 2, wave 2

`GameMenuKeys::FindFrom` (the first entry from `i` on that is on and set) matches
with the count read from the list each time, `l->m_80`, in the range test
and the loop's: with the count in a local GCC copied the list and the
result into other registers first (33 of 35 off). The permuter found it;
every one of its 28 zero-score results read the field in the loop.

`GameMenuKeys::Add` (an entry added) matches too. The original stores the
entry's packed word three times: after its first three fields, after the
fourth, and at the end. GCC drops a store to the word when the next
bitfield's store follows with nothing between; the plain fields' stores
written between them keep it: `m_00`, then three bitfields, `m_04 = b`,
the flag from `b`, `m_0C = c`, then the last three. A script trying the
two plain stores at every place (90 orders) found the one.

## Group 2f, wave 4

`CModuleGameMenu::FillResultPages` (1551 instructions) written and parked: 934 instructions
differ, 25 short runs out of place. It fills one of seven results'
screens, chosen by `strcmp` of the shown definition's name: the player's
best lap and place, a race's places and total times (sorted with `qsort`
and chunk_24's `GameMenuCompareTotals`), a duel's two bikes and time, a bike's
best lap, team and place, the run's best lap and course, a bike's best
lap of the first eight, and the five racers' names. The types are
chunk_24's (`Named24`, `Run24`, `Bike24`, `Entry24`), again with a 25.

- **`-fmove-all-movables` for the chunk.** Without it the frame was 0x20
  short: the original hoists the four arrays' addresses out of the first
  loop and spills them. With the flag 1440 off went to 1205, and the
  chunk's 24 matched functions still match.
- **Two ways to clear a bit.** The original clears an entry's bit 1 as
  `addiu $v1, $zero, -3; and $v1, $v1, $v0` in most places and as `and
  $v0, $v0, $v1` (the value first) after the `m_158` tests. The first is
  the 11-bit field's `m_04f.m_flags &= ~2` where GCC has no `-0x800` in a
  register to `ori` (it folds the mask whole); the second is the word's
  `m_04 &= ~2`. Each written as the original's order says.
- **A lap not run counts 200000.** `addu $v0, $s1, $a0; addiu $s1, $v0,
  -1` is `sum += 200000 + t` with `t` known to be -1 there; `sum = sum +
  200000 + t` and `sum += 199999` both folded to one add.
- **The laps loop is a `do`/`while`** (no test before the first lap), its
  start `k = last` set at the top of each bike's iteration, `last = laps
  - 1` computed with `laps`; the race's total and the sorted entry's time
  are one variable (`$s1` across the calls).
- **A bike's kind compared whole.** `sll 26; sra 27; bne 1`: through a
  local (`int kind = b->m_00f.m_kind;`), as GCC otherwise compares the
  masked bits (`andi 0x3E; bne 2`); a bike's flag at bit 6 as `(b->m_00
  >> 6) & 1` (`srl; andi`, not `andi 0x40`). The name's entry is re-read
  in each call (a macro, not an inline taking it).
- **Still off:** registers in most branches (the duel's second slot's
  `c * 8` and the table's base kept in saved registers by the original,
  re-read here; the second sub-screen's `&gTextWork` kept in `$s2` on
  every path by the original); the race's `n = 0`; the `-0x800` constant
  re-made in the sorted loop where it's reused here; the arguments of the
  bike's name call scheduled in another order.

## Group 2h, wave 4

`CModuleGameMenu::FillResultPages` from 934 to 540 off: the cards' state declared 8 bytes
long as well (`extern Slot25 D_800D4898s[1] __asm__("gGameState");`, the
slots read through `((Slot25 *)((u8 *)D_800D4898s + 0x15B0))[i]`), so GCC
adds the slot's index before the table's address as the original. Left
there: the original's base is the table itself with 0x15B1 folded into
each `lb`; GCC folds 0x15B0 into the base whatever the form (an index from
the alias, a cast through `Card25`, an inline returning the slot).


## Group 2j

`CModuleGameMenu::FillResultPages`: 540/183 -> 499/141 (position / aligned), three
statements in `do { } while (0)`s (the name's `strcpy(p + 1, ...)`, the
flag `|= 2` on `e4[i]` and the `CModuleGameMenu::SetListText` call), a greedy
`tools/sweep.py` pass ranked by aligned count.

## Group 2l, wave 4

`CModuleGameMenu::FillResultPages` (`--fields`: `lb 0x1` 8 here, 1 in the original; `lb
0x15B1` 0 here, 7 in the original). The original keeps `&gGameState` in
a saved register and folds 0x15B1 into each load. Results:

| Form | Loads at 0x15B1 | Aligned |
|---|---|---|
| Current source | 0 | 115 |
| `gGameState.m_15B0[a].m_01` through `Card25` | 2 | 136 |
| The same, with the `sa`/`sl` pointers written out too | 2 | 138 |
| A function-scope `Card25 *cards = &gGameState;` | 1 | 163 |
| `D_800D4898s[a + 0x2B6]` | 0 | 138 |

In the third form the other loads go through `D + 0x15B1` held in a
register and loaded at 0. CSE takes the larger constant as the common
part.

## Group 2n, wave 4

`CModuleGameMenu::FillResultPages`: 499/115 -> 497/113. Each slot is read as the first slot
of the state taken 8 bytes on per index (`CARDS25(i)->m_15B0[0].m_01`,
with `CARDS25(i)` `(Card25 *)&D_800D4898s[i]`), and the `sa` and `sl`
pointers are `Card25 *` taken the same way. GCC then folds 0x15B1 into
each load off the indexed base, as the original does (`--fields`: `lb
0x15B1` 7/7, from 0/7). The same through `(u8 *)&gGameState + i * 8` is
worse (132 aligned). What's left is spread over 82 hunks. One `sb 0x0`
is missing, and the frame's slots for the spilled pointers are in
another order.

## Group D48

`CModuleGameMenu::FillResultPages` 113 to 108 aligned, 1551 built (the
original's count, from 1554), still parked. Read by opcodes first (the
aligned diff with registers ignored: 21 hunks), the one structural
difference left in the lap count's arm was `IntToStr(&gTextWork, ...)`
and `gTextWork = 0`: the original passes `$s2` (already holding the
buffer's address for a later call's stack argument) and stores through
it, where GCC built the address again for each (`lui`/`addiu` into
`$a0`, `lui $at` for the store). The address is a constant loaded
straight into the argument register, so nothing finds it in `$s2`.
`char *buf = &gTextWork;` at the arm's top, used by those two, puts
it in a pseudo, which is then the one in `$s2`; the call after them
keeps `&gTextWork` as written (the original's `lui $a3` there).

Left, by opcodes: the lap card's `e4` in the `TimeSplit` arm builds
`-0x800` again (`addiu $t6`) where GCC reuses the `e1` store's `$s5`
(a `do` around that store, or `dt` set in an `else`: 113 aligned;
the `do` around the `TimeSplit` block, 232); the stack arguments'
`sw` before the `lui $a3` of the format in four calls; the
`gGameState` base in `$s1` for `$s0` after the duel's arm.

## Group D52

`CModuleGameMenu::FillResultPages` 108 to 101 aligned (1551 built), still
parked: `gGameMenuIntStrFormat` (`"%d %s"`) declared with its size,
`extern char gGameMenuIntStrFormat[6];`. At 6 bytes it is small to cc1 (the
target's `-G8`), so its address costs one instruction, and the call
using it schedules as the original's. Each of the other strings of 8
bytes or less (`gGameMenuEndMenuName`, `gGameMenuIntFormat`, `gGameMenuNameParenFormat`, `gGameMenuTwoStrFormat`,
`gGameMenuParenFormat`) sized alone, or in any combination with it: 101 to 174.
Every string sized: 174. chunk_24's other use of the same string
doesn't need the size.

## Group D58 (read only)

`CModuleGameMenu::FillResultPages` (101 aligned, unchanged): read against the
original only, within the time. The aligned diff has 70 hunks: the
cards' four spill slots (`0xF0`-`0xFC`) rotated by one, `$fp`'s `0` set
after the slots' stores, the `TimeSplit` arm's `-0x800` rebuilt, the
four `gGameMenuNameParenFormat` calls' `lui` before the stack argument's `sw`, and
from 0xA24 on the duel's arm with `gGameState` in `$s1` and the slot in
`$s0` (the original's `$s0`/`$s2`), its `addu $s1, $v0` copy in `$a3`.

## Group D61: `CModuleGameMenu::FillResultPages` (101 to 56 aligned)

Still parked, still 1551 instructions (the original's); by opcodes (the
aligned diff with registers ignored) 5 left.

- **The spill slots.** The laps arm's `first` declared where it's set,
  after the first loop (`u32 first = -1;`): its pseudo comes after the
  loop's three hoisted addresses, so its slot is 0xFC and theirs
  0xF0-0xF8, as the original's (92).
- **The four `gGameMenuNameParenFormat` calls.** `BIKENAME25` reads the name and the
  number into locals before the call: the format's `lui` and both loads
  come before the stack stores, as the original's (85). Through casts
  or an `int *` the loads stay where they were.
- **The sprites' entries.** The duel arm's two sprite blocks and the
  bike arm's one with their own `Entry25 *e`: those don't cross a call
  and stay in `$a3` as the original's, while `e` (the names and the
  time, which crosses `TimeSplit`) keeps its saved register; the `do`
  around the first `CModuleGameMenu::SetListText` call dropped, so the arm's argument
  moves come before the slot's address (57). The bike arm's last
  entries in their own `en` (56).
- Left: the duel and bike arms have `$s0`/`$s1` swapped throughout (the
  original's `b0` and `i` in `$s0`, the entries and slots in `$s1`); `e`
  declared first or the bikes read later change nothing. The
  `TimeSplit` arm's `-0x800` (CSE's path takes the `done[k]` arm where
  the original takes the `else`), `n = 0` scheduled two insns early,
  `gGameMenuIntStrFormat`'s `lui`, and `-0x800` in `$s2`/`$s4` in the bike arm.


## Group D63: `CModuleGameMenu::FillResultPages` (56 to 1 aligned)

Still parked, 1551 instructions; 2 differ (one pair in the other order).

- **One `e` for the whole function.** The original's `e` is in `$s1` in
  every arm. The four arms' `Entry25 *e` (the best lap's, the duel's,
  the bike's and the course's) declared once at the top are one pseudo
  with all their references and lives. Its priority then falls under
  `b0`'s in the duel's arm and `i`'s in the bike's, which take `$s0` as
  the original's; `$s0`/`$s1` are right in both arms, and so is the bike
  arm's `-0x800` in `$s4` (56 to 15). The sprites' entries keep their
  block locals (`$a3`). Two or three of the duel's `e` uses split into
  locals instead: 57 to 81.
- **The bike-best sprite's slot.** `GameState *g = CARDS25(i);` before
  `e->m_04 |= 2`: the address takes `$v1` and is computed first (15 to 6).
- **The `TimeSplit` arm's `-0x800`.** `dt` set in an if/else (`dt =
  sum;` / `dt = sum - first;`) instead of set before the if: the
  `done[k]` arm builds its own `-0x800` (`$t6`) and the format's `lui`
  moves to `$t6` (6 to 11, with `$s4`/`$s5` swapped between the e4
  pointer and the `-0x800`). The D48 `do { } while (0)` around the else
  arm's store dropped fixed the swap (11 to 2). The arms inverted
  (`if (!done[k])`): the blocks change order, 34.
- **`n = 0`** written after `strupr`, just before its loop: the
  scheduler puts `$fp`'s zero after the first call's arguments, as the
  original's (2 to 1). Anywhere before the first call it came first.
- Left: in the bike arm's team line, `lui $a3, %hi(gGameMenuIntStrFormat)` comes
  after the count's `lw $t1, 0x10($v1)` (the original's has it before).
  Tried: the text or the count in locals first, the format in a local,
  `&gGameMenuIntStrFormat[0]`, the count through `(gTeams + b->m_50)`, the
  format sized 2 or 8 (the same), unsized or sized 9 (the whole address
  moves first, 9), `b->m_50` in a local (31). Without `sched1` the
  registers change, so the order comes from sched2's tie between the
  two (both ready after the address's `addu`).

## Group D65: `CModuleGameMenu::FillResultPages` (1 aligned to a match)

The last pair, the team line's `lui $a3, %hi(gGameMenuIntStrFormat)` before the
count's `lw $t1, 0x10($v1)` in the original, came from sched1, not
sched2. The original's address is split (`lui`, the count's `lw`,
`addiu`), so the D52 size (one `la`) could never give it. Unsized, the
`-dS` dump showed the format's `high` raised (`7f000001`) like every
insn of the count's chain, and losing each tie to them, since it was
expanded before the count's `lw` of `b->m_50`: it went to the block's
top and took `$a3` from the index. `CModuleMr3::Text`'s result and the count read
into locals first (`s8 *t = CModuleMr3::Text(o->m_138, 4); int c =
gTeams[b->m_50].m_10;`), with `gGameMenuIntStrFormat[]` unsized: a match.
Of the six orders tried (count, format, text in locals), only the text
then the count gave it; the format in a local after them, the same;
count first, or the format first, 30-40 aligned. No workarounds.

