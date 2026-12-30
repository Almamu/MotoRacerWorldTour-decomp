# The game's chunk_24: chunk_23's named objects filling in screens (#25)

More of chunk_23's named objects (`Named24`, chunk_23's `Named`, its
vtable at 0x68):
- a definition looked up by name in the object's scene and set up
  (`CModuleGameMenu::OpenPage`): two entries' flag 2 set or cleared by the game mode
  `gGameMode`, two objects' fields by the value `gGameRetries`, the
  object's call with an index (`CModuleGameMenu::SetMr3TextNamed`), the scene's state at
  0xA90-0xA94 cleared, `Rumble::s_motorsOn` cleared, then three of the object's
  virtual functions (the vtable's entries 24, 22 and 23) called with 1;
  `CModuleGameMenu::OpenMenu` does that, then sets 0x13C to 1;
- the same lookup from outside (`CModuleGameMenu::ShowCaption`): unless the object's
  bit 1 is set, it's busy (0x13C), or (unless forced) it was used less
  than 2000 ticks ago, with its own arguments stored at 0x148-0x158;
- the scene's current definition (0xA80, or 0xA84 in the modes 1 and 4)
  compared by name with four and passed to the screen it fills
  (`CModuleGameMenu::FillScore`);
- screens filled per racer (`sprintf`'s names `gGameMenuNameItemFormat`, `gGameMenuNumberItemFormat`,
  `gGameMenuScoreItemFormat`, `gGameMenuOvItemFormat`, and `CobjetList::Find` for the entries):
  three-letter names from the run's slots at 0x1E3C (`CModuleGameMenu::FillTop5`),
  the lines for the run's bikes by place (`CModuleGameMenu::FillChamp`,
  `CModuleGameMenu::FillEndRace`: their names, place, time from `TimeSplit` or a
  state's text, and colour by kind);
- `GameMenuCompareTotals`, a comparison of two words without their low three bits
  (passed as a function by chunk_25), and two functions returning 1.

One file, `src/langimg/chunk_24.cpp`, 0x8004184C-0x8004316C.

12 functions: 10 match, 2 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **Arguments passed through.** `CModuleGameMenu::OpenMenu` calls `CModuleGameMenu::OpenPage`
  with its own second and third arguments untouched: declared with them
  (`CModuleGameMenu::OpenMenu(o, name, idx)` passing them on), it matched as before.
- **A pointer to the field, tested.** `CModuleGameMenu::FillTop5` tests a slot's id
  through a pointer to it (`int *id = &base->m_04; if (id && *id != -1)`),
  stepped by 12 bytes like the name's pointer; the two pointers declared
  name first.
- **A 1-bit field read into a local.** `CModuleGameMenu::ShowCaption` tests bit 1 of the
  object's flags with `sll 30; bltz`: read into an `int` first (`b =
  o->m_b1; if (b)`), with the field signed; tested in place, GCC used
  `andi` ("Bitfields as the original reads them" in the techniques).
- **Flags cleared one `and` at a time.** The scene's flags at 0xA94 are
  cleared bit by bit through an `int` local (`f &= ~1; f &= ~2; ...`),
  as in chunk_15.
- **An 11-bit field's bit.** The entries' flags are an 11-bit field at 4
  (chunk_23's `NamedEntry`): `|= 2` and `&= ~2` on it gave the
  original's `and` with `0xFFFFF800`, `andi 0x7FF`, `ori` and `or`.
- **Parked.**
  - `CModuleGameMenu::ShowCaption`: the original loads its fifth argument before
    storing the third, and branches on the fourth with a jump to its
    `else`; GCC loads it after and lays the `else` first (4 off).
    Matched in wave 2 (below).
  - `CModuleGameMenu::FillChamp`: the original keeps -1 and the table's address as
    loop constants rematerialised through `$t1`, and computes a bike's
    kind before a call without passing it; GCC does neither (142 off).
  - `CModuleGameMenu::FillEndRace`: the original hoists 0xFFFFFF and the run's address
    plus 0x194 out of the loop and spills them (a frame of 0x70); GCC
    computes them in place (0x68), which shifts everything after.
- **Set flags cross-jumped.** `CModuleGameMenu::FillResults` and `CModuleGameMenu::ShowResults` set
  the flag on whatever `CModuleGameMenu::SetText` and `CModuleGameMenu::SetMr3Text` return
  (`CModuleGameMenu::SetText(...)->m_04f.m_flags |= 2;` in each branch): GCC merges
  the copies into one block on `$v0`, as the original. Through a local it
  is copied to a saved register first.
- **A loop from the last bike back.** `CModuleGameMenu::FillResults` counts the bikes
  with bit 6 set from the fifth back to the first, comparing the pointer
  before stepping it: `do { ... } while (p-- != e0);` with the first
  bike's address in a local declared before `p` (`Bike24 *e0 =
  r->m_2E8; Bike24 *p = e0 + 4;`), which puts the end in `$a1` first. The
  bit is `(p->m_00 >> 6) & 1` (`srl; andi`); as a 1-bit field GCC tested
  `andi 0x40`.
- **The 11-bit field cleared alone.** Where no other flag change shares
  the `0xFFFFF800` constant, `&= ~2` on the field is `addiu -3; and` with
  the constant first, as the original; on the whole word it is the other
  way round.
- **Names copied whole.** `CModuleGameMenu::ShowResults` copies 9 and 8 bytes of a name
  to its buffer with `lw`, `lw`, `lb`: `memcpy(buf, gGameMenuBtnameItem, 9)` with
  the data declared `int[]` (word-aligned). As a struct of `char[8]` GCC
  used `lwl`/`lwr`, and as a 12-byte struct it copied three words.
- **The callee's return type.** `CModuleGameMenu::ShowResults` (the results screen) was
  parked 2 off, the best lap's name address (`s1 + 4`) built in `$v0`
  where the original uses `$v1`. chunk_20 defines `ScenePage::WidgetTextSelect`, the
  call just after, returning `int`; declared so here, it matched (wave 2).

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleGameMenuAttach` | matches | returns 1 |
| `CModuleGameMenuDetach` | matches | returns 1 |
| `CModuleGameMenu::ShowResults` | matches | the results screen |
| `CModuleGameMenu::FillScore` | matches | the screen for the scene's definition |
| `CModuleGameMenu::FillResults` | matches | the race's summary: place, time, best lap |
| `CModuleGameMenu::FillEndRace` | matches | the bikes' lines |
| `CModuleGameMenu::FillTop5` | matches | the slots' names |
| `CModuleGameMenu::FillChamp` | matches | the bikes' lines by place (Group 2e, wave 4) |
| `CModuleGameMenu::OpenPage` | matches | a definition set up |
| `CModuleGameMenu::OpenMenu` | matches | the same, then busy |
| `CModuleGameMenu::ShowCaption` | matches | the same from outside |
| `GameMenuCompareTotals` | matches | two words compared |

## Group 2, wave 2

`CModuleGameMenu::ShowResults` matches: the permuter changed `ScenePage::WidgetTextSelect`'s declared
return type, and chunk_20's definition returns `int`. Nothing else in the
chunk calls it.

`CModuleGameMenu::ShowCaption` matches, with two changes:

- The fifth argument stored before the third, `o->m_148 = e; o->m_150 =
  x;`. GCC can't move the argument's load (from the caller's frame) above
  a store through `o`, but it can swap two stores to different fields of
  `o`: the load comes first and the stores in the original's order.
- The second virtual call's 1 in a variable (`on = 1;` just before the
  call, passed as `on`). With the literal, GCC rewrote `o->m_141 = y ? -1
  : 1;` as 1 then -1 over it on one side (no `j`); with the 1 already in
  a register it keeps the two arms, the original's `beqz`, `j` and the
  argument's store in the delay slot. The permuter's find.

## Group 2e, wave 4

`CModuleGameMenu::FillChamp` matches (from 143 off, 11 runs). Three changes:

- **The kind's leftover `sll`/`sra` is a deleted test.** The original
  computes the bike's kind before the first `CModuleGameMenu::SetText` call and never
  uses it. That is the test of two identical calls, `if (kind == 1)
  CModuleGameMenu::SetText(o, d, e, b->m_48); else CModuleGameMenu::SetText(o, d, e, b->m_48);`,
  merged by cross-jumping after reload, which leaves the test's inputs
  behind. On the bitfield, `b->m_00f.m_kind == 1` became a mask
  (`andi 0x3E`). Written on the word, `((int)b->m_00 << 26 >> 27) == 1`,
  it gives the shifts, and the 1 becomes a loop constant reloaded through
  `$t1` like the -1 (the `addiu $t1, $zero, 0x1` the note above called
  unexplained). The call also takes four arguments, not five. 143 to 140,
  1 run.
- **The bike pointer through a temporary set to 0 after the table
  pointer.** `Bike24 *x; t = &gGameSeats[k]; x = 0; if (k >= 0) x =
  &r->m_2E8[k]; b = x;` gives the original's `$v1` and its copy into
  `$s3`, and the on flag and the bike in their saved registers. The
  permuter found the temporary; setting it to 0 after `t` fixed the last
  five.

## Group 2j

`CModuleGameMenu::FillEndRace` matches (166 off by position, 60 aligned, before). Three
changes, none of them about the loop's constants the old note blamed:

- The kind's two tests through a cast, `(short)b->m_00f.m_kind == 1`.
  Compared as the `int m_kind : 5` field, GCC's fold turns the test into
  a mask (`andi 0x3E`, compared with 2); the original extracts the field
  (`sll 26`, `sra 27`). The field declared `short` or `char` doesn't
  change it; the cast does (60 to 53 aligned).
- The state's `switch` as an `if`/`else` chain in the original's test
  order (3, 2, 1, 4; the inner one 0, 1, 2, else): GCC made a binary
  tree of the switch (53 to 16).
- The time's two sources as one test with a ternary on the same flag:
  `if (w->m_304 || b->m_00b[1] == 3) { t = w->m_304 ? r->m_194[k] :
  b->m_04; ... }`. The original tests `m_304`, then the state, then jumps
  to the saved time's load or the bike's; jump threading turns the second
  `m_304` test into those jumps. With a `goto` into the state-3 branch
  the blocks came out in another order (16 to 0).
