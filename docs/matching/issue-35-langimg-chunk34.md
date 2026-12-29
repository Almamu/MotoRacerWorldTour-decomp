# The game's chunk_34: the race's steps, laps and gates (#35)

More of the race (`Own34`, chunk_36's `Own36`), its run (`Run34`) and
the run's bikes (`Bike34`, 0x568 bytes):
- the race's state at the run's 0x1E08 set to 2, chunk_51's
  `DisplayTable::GetDisplay` with the race's value at 0x18, the two objects at 0x43C
  given the positions of the bikes indexed at 0x470, two fields of the
  current step's word set and bit 0 of 0x490 set (`CModuleMr3::StartCountdown`); the
  state set to 4 or 3 by the race's value at 0x304, then `CModuleMr3::RaceStart`
  (`CModuleMr3::StartRacing`);
- a bike's place handled: 24 at 0x327 from the second place on for the
  bikes of kind 1, `SfxPlay(70, 127)`, a count per racer in
  `gGameWins` for the winners in some modes, then chunk_37's
  `CModuleMr3::ShowFinish` when two or more bikes are in the race (`CModuleMr3::EntryFinished`);
- the race's steps (`Cur34`, its index in the word's top 5 bits): the next
  one started through `SeqSet::Start`, with chunk_24's `CModuleGameMenu::ShowCaption` for
  the steps 2 and 7, recursively until one starts or the index runs out
  (`CModuleMr3::NextIntroSeq`); the step checked each frame (`CModuleMr3::IntroUpdate`);
- the race's clock (`gTimerFrameMs` added to the run's 0x1DF4, the start's
  step at -999, the time at 0x1DF0 counted down), and at its end the bikes
  of kind 1 in the race given 3 or 4 by the mode, with the places of the
  two bikes indexed at 0x1E24 and 0x1E25 (`CModuleMr3::ClockUpdate`, parked);
- a bike's time and lap time added to (kept under 0x36EE7F), then
  `RaceEntry::SetMode(b, 3)` past `gGameDemoTime` (`CModuleMr3::EntryAddTime`);
- a bike passing the track's next gate (`Track34` at the run's 0x1E40: the
  section and point, 4 bytes per gate at 0xE4): the gate's counter, a time
  added in mode 4, `CModuleMr3::EntryGateTime`, the lap done at gate 0
  (`CModuleMr3::EntryPassGate`);
- a lap done (`CModuleMr3::EntryLapDone`): its time corrected by how far past
  the line the bike is, a text when it beats the earlier laps, the next
  lap's time cleared, a text and `SfxPlay(56, 127)` at the last lap,
  or the bike's finish and place.

One file, `src/langimg/chunk_34.cpp`, 0x800554E0-0x800574EC.

10 functions: 8 match, 2 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **The step re-read for its store.** `CModuleMr3::NextIntroSeq` sets the step's
  index to -1 through `o->m_498` read again, as the original reloads the
  word; through the local copy GCC reused the word it had read for the
  index (15 off, the permuter's find).
- **A bitfield read into a local** (chunk_24's note): `CModuleMr3::IntroUpdate`
  tests a sequence's 2-bit state with `sll 30` through `int st =
  q->m_state;`, with a `goto` past the call; tested in place, GCC used
  `andi`.
- **A count table indexed by bytes** (chunk_37's case): `CModuleMr3::EntryFinished`'s
  `gGameWins` is declared `extern int` and incremented through
  `*(int *)((u8 *)&gGameWins + (k << 2))`, the shift before the table's
  `lui`.
- **The bikes counted down to the first** (chunk_48's note): `do { ... }
  while (p-- != first);` with `first = r->m_2E8;` taken first, and the
  in-race bit tested as `(p->m_00 >> 6) & 1`.
- **The run read through the race each time.** `CModuleMr3::ClockUpdate` reads
  `o->m_378` in each test instead of a local, which put it in `$a2` where
  the original has it, except for the time's test (5 off, parked).
- **Values read before the tests that use them.** `CModuleMr3::EntryPassGate` reads
  the gate's time (`int v = e[gGameDifficulty];`) and its value at 3 into
  locals before testing the mode and its sign; `CModuleMr3::EntryLapDone` reads the
  distance past the line before testing the lap's length, and the bike's
  index before setting 0x490.
- **One result, one exit.** `CModuleMr3::EntryPassGate` keeps its result in a saved
  register across the calls and returns it at the end; written with
  early returns, GCC kept no saved register for it (a smaller frame).
- **A post-increment's old value, unsigned.** `CModuleMr3::EntryLapDone` tests the
  lap before its increment as a byte: `(u8)b->m_40++ < 7` gave the
  original's `andi 0xFF`.
- **The laps compared unsigned.** The same function tests the run's laps
  against 2 with `sltiu`: `(u32)o->m_378->m_04 >= 2`, the word read again
  for each use; the field is also read as a byte for another compare (a
  union).
- **Parked.**
  - `CModuleMr3::ClockUpdate`: the run read for the time at 0x1DF0 in `$a0` where
    the original has `$a2` (and copies it to `$a0` for the loop), 5 off.
- **Matched (group D34b).** `CModuleMr3::RaceOver` (926 instructions): see below.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::StartCountdown` | matches | the race's state set to 2, the objects placed |
| `CModuleMr3::StartRacing` | matches | the state set to 4 or 3 |
| `CModuleMr3::EntryFinished` | matches | a bike's place handled |
| `CModuleMr3::RaceOver` | matches | the race ended: results, records, menu (group D34b) |
| `CModuleMr3::NextIntroSeq` | matches | the next step started |
| `CModuleMr3::IntroUpdate` | matches | the step checked |
| `CModuleMr3::ClockUpdate` | matches | the race's clock |
| `CModuleMr3::EntryAddTime` | matches | a bike's times added to |
| `CModuleMr3::EntryPassGate` | matches | a bike passing a gate |
| `CModuleMr3::EntryLapDone` | matches | a lap done |

## Group B large functions, third pass

`CModuleMr3::EntryLapDone` matches. The index in `$a1` was an argument: the
original passes the bike's index to `CModuleMr3::PlayerHudLayout`, whose definition
takes `(Own34 *o, int i)`, but the prototype here declared only the
first. With the second argument declared and passed, the function
matches with no other change.

## Group B, large functions

`CModuleMr3::RaceOver` (the race's end: times saved, records checked, the end
menu built) is written in the original's shape, with two inline counts
(bikes in the race, players among them) and the record's position copied
through a helper that checks its source. The chunk is now built with
`-fmove-all-movables`, which every matched function survives; it put the
loop's constants in saved registers as the original does (890 to 793
off). Left: the original saves `$s7` too, walks `gGamePlaces` with its own
pointer, tests `gGameMode == 8` with `xori`, and stores an entry's flags
twice (three fields cleared, then `m_d` set) where GCC here merges them.

## Fourth wave, group 3

- **`CModuleMr3::ClockUpdate`** (the race's clock) matches with the run's kind tested
  and the bikes walked through `o->m_378` again instead of a local `q`
  taken after the time's test. CSE gives the kind's tests the run it loaded
  for the test (`$a2`); the loop's start, past a label, keeps its own copy
  (`$a0`), the copy the original makes in the branch's delay slot. With the
  local, both were the one register (5 off).

### Wave 8 (group 3l), third batch

The safe sweep kept: `CModuleMr3::RaceOver` (258 to 236 aligned).

## Group 3y (greedy sweep, aligned)

`CModuleMr3::RaceOver`: 220 to 215 aligned, a `do { } while (0)` around the
lap's `D_800CB190` store and the entry's `m_04 = 3000` after its
`m_10` clears.

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`CModuleMr3::RaceOver`: 215 to 170 aligned with `gGameBonus` and `gPlacePoints` read as one-element tables (`D_800D5FC8Arr[0]`, `D_800C9EF4Arr[0][lap]`): the original loads both with `lui`/`lw`, never `$gp`-relative, though `gGameBonus` is an `int`. Still 703 off by position (923 built, 926 in the original).

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`CModuleMr3::RaceOver`: 170 to 153 aligned. `i` is declared in each of the three blocks that use it (155), and the entries' flag loop steps a pointer (`RaceEntry *e = r->m_entries; ... i++, e++`, 153).

## Group D14

`CModuleMr3::RaceOver` from 170 to 151 aligned (691 off by position, 922 built
for 926); with group X2's per-block `i` (#957) 134 (680 off):

- The players' check (`ok`): one entry pointer stepped by the loop with a
  block-local counter (`for (j = 0; j < 5; j++, e++)`). Indexed, loop.c
  made a pointer for `m_flags` and another for `m_flagBytes[1]` (0x2E8,
  0x2E9) where the original reads both off one (`lw 0($v1)`, `lbu
  1($v1)`); the function's `i` put the counter in a saved register (170 to
  167).
- `int champ = gGameMode == 8; if (champ && ...)`: the original's `xori
  $v0, $v0, 8; bnez` is the `seq`'s `xori`/`sltiu` with the `sltiu` folded
  into the branch. `!(gGameMode ^ 8)` is folded into `== 8` (`li 8; bne`).
- The ranks' `Bike34At(r, r->m_1E24[i])` (no pointer): the original adds
  the race first now (`addu $v0, $t0, $s0`).
- The bonus loop: its own counter `j`, and the time read whole into an
  int before the add (`int t = gPlacePoints[lap]; b->m_0C += t;`) with
  `gPlacePoints` the plain `int *` again: `m_0C` is a `u16`, so `m_0C +=
  table[lap]` narrows the table's load to `lhu`; the original's is `lw`,
  and its pointer's `lui`/`lw` pair is one macro in the loop (the table
  form hoisted the `%hi`). Each alone is worse; together 160 to 151.

Tried, no better: the record's position copied as a struct, by an inline
on `Record`, through locals, or written out in place (`PosCopy34`: the
original stores its first two words at the race's 0x1DF8/0x1DFC and the
shorts through the pointers).

## Group D21: counters of their own and a pinned count

`CModuleMr3::RaceOver` 134 to 110 aligned (680 to 660 off), still parked.

- The `m_0C` loop and the `m_194` loop each with a counter of its own
  (`int j`): with `i` shared with the record loop (which crosses calls)
  they were one pseudo in `$s0`; now the original's `$a3` (124).
- The entry pointers stepped before the counters (`e++, j++`, `b++, j++`),
  as the original's `addiu` order (120).
- The record loop's player count through `CountPlayers34b`, a copy of the
  inline with its count pinned to the original's `$a1` (`register int n
  asm("$5") = 0;`, the pin on the inline's own local): 110. Pinning its
  `first`, `p` or the flags word as well doesn't help (110-113), and
  `Bike34At`'s pointer pinned to `$a0` is worse (119-121: the original's
  `$a0` dies into the call's argument).
- Left: that count's constant 1 and pointers in other registers, the
  champion block's -1 and `D_800CB190`'s store scheduled otherwise.

## Group D32

`CModuleMr3::RaceOver` 110 to 74 aligned (660 to 665 off by position, 924
built for 926), still parked.

- The lap times' copy (`D_800CB194[j] = ...`) and the bikes' `m_F4`
  loop (`CountIn34`) each with a counter of its own: they shared the
  record loop's `i`, which crosses calls and lives in `$s0`; the
  original has `$a2` and `$a0` (110 to 93).
- One `do { } while (0)` around `D_800CB190`'s store instead of the two
  nested ones from an earlier sweep (no change; the store needs one).
- `gGameBonus` read plain (`extern int gGameBonus;`) in the two later
  tests: the original's `lui $v1` / `lw $v1, %lo($v1)` through one
  register is maspsx's expansion of a `$gp`-relative read (the chunk
  has no small externs), where the table form (`D_800D5FC8Arr[0]`,
  group X1) splits the address. With the load one insn, its `-1` is
  loaded first, into `$v0`, as the original's (93 to 74). The champion
  block's first test still wants the table form (179 plain).

Tried, no better: `D_800CB190`'s store with no `do`, after the loop, or
through an entry pointer; the lap times through a stepped pointer; `-1 ==
D_800D5FC8Arr[0]` (93-108). Left: the record's position copy (the
original reads its first two words off `rec` and the race, the shorts
off the two pointers), `D_800CB190`'s store scheduled earlier than the
original's, and the scheduling ties at the inline counts' starts (the
`1` before `n = 0`, `j = 0` before the entry pointer).

## Group D34

`CModuleMr3::RaceOver` 74 to 15 aligned (665 to 662 off by position, 925
built for 926), still parked.

- The record's position copy: the second word through pointers of its
  own (`int *dn = &d->m_04; int *sn = &s->m_04; *dn = *sn;` in
  `PosCopy34`), so CSE folds both words' addresses into the record's and
  the race's (`0x44(rec)`, `0x1DFC(race)`) as the original's (74 to 69).
  As an 8-byte struct copy the addresses are right but both words are
  loaded before either is stored (77).
- The menu's finds for keys 4, 1, 3 and 5 through one variable `f`: the
  count loop between them (`CountIn34`, `$a0`/`$a1`) leaves it the
  original's `$a2` (61, then 53). One local per find gave each `$a0`.
- The first key's `m_04 = 3000` between the cleared bits and `m_d`: the
  original stores the bitfield word twice, which flow keeps only with a
  store between (49).
- The 0xA8 arm's own `Mr3Script::Set(..., 2, 8, 1000, 0, 0)` with `i = 3`,
  and the other arm's `(i++, 0, 1000)`: the original's arm jumps into the
  other's call (cross-jumped) where one shared call after the `if` took a
  `k` (46; the instruction count one closer).
- The `w` loop's own counter `j` (it shared the function's `i`, in
  `$s0`; the original's `$a1`: 37). `gGamePlaces` and `D_800CB194` read
  through small aliases (one `la`, 35 and 34), and `D_800CB190`'s store
  without its `do` (26).
- `RecordTable::Insert`'s last three arguments read into locals in the
  original's order (`m_43`, `m_4C`, `m_08`): `b` then dies at the third
  load and takes `$a0` (18). Pinning `b` to `$a0` read `m_4C` off the
  table pointer loaded into `$a0` first (a miscompile), so not that.
- `j = 0` set before the entry pointer in the players' check and the
  champion loop (`int j = 0; RaceEntry *e = ...; for (; j < 5; ...)`):
  the original's order in the block (15).

Left (15): the hoisted `1` of both player counts after `n = 0` (the
original has it first; `n` declared last, set apart, `1 == x`, `one` in a
local: no change), the champion test's `-1` after the table's load
(`-1 == x`, the plain read (138: the race pointer moves to `$a0`), the
read in a local: no better), the `m_F4` loop's `-1` after its entry test,
the record copy's source pointer in `$a0` where the original has `$a2`,
and `gGameFlagPtrs`'s `la` ahead of the index's `sll`.

## Group D34b

`CModuleMr3::RaceOver` matches (15 aligned, 925 built for 926, to 0).

- Both player counts: the `1` set first in a local of its own (`int one =
  1; int n = 0; ... == one`). CSE still folds it to the constant and loop
  still hoists it, but its insn is now the block's first, so its hoisted
  copy goes ahead of `n = 0` (15 to 13). With that the record loop's
  count no longer needs its pin to `$a1` (CountPlayers34b dropped).
- The record copy (`PosCopy34`): the source pointer pinned to `$a2` and
  behind `OPAQUE` (pinned alone, CSE read the shorts off the record,
  `0x48(rec)`), the two words read through the plain pointer so they still
  fold into `0x40(rec)`/`0x44(rec)`, and the first short's temporary
  pinned to `$a0` (in `$v0`, it left `$a0` to the pointer). Without the
  `OPAQUE` 16, without the temporary's pin 5 more. With the pointer in
  `$a2`, the `m_F4` loop's `-1` (`li $a2`) went into its entry test's
  delay slot by itself: reorg had kept it out because `$a2` was live at
  the branch's target (13 to 6).
- `gGameFlagPtrs` through a small alias with the index written first
  (`**(int **)((s << 2) + (char *)&gGameFlagPtrs_s)`): one `la`, after the
  `sll` (6 to 5). Either alone is worse (10, 11).
- The champion test's `gGameBonus` read plain (one `lw` macro: the `-1`
  goes into the slot of the `gGameMode` test's `bnez`, the load's delay
  gets its `nop`, 926 built). Plain, the race pointer (a global pseudo
  over 229 insns, allocated first) took `$a0` all through the function:
  the table form had kept it from `$a0` only because its load went to
  `$a0`. `CLOBBER_REG("$4")` at the top of the champion block, where the
  pointer is live, makes it conflict with `$a0`, and it takes the
  original's `$t0` (5 to 0). Placed before the test or before `j = 0`, the
  barrier moves code (2, 1).
