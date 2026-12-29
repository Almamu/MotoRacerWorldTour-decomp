# The game's chunk_45: sound banks, slots and a settings stream (#46)

The sound side of the game's objects: a channel set (`gSndWorld`) and
two banks of 16 lists of nodes; a set of slots, each holding a
0x50-byte object with a vtable, kept in a list and updated by its state;
a table of packed entries with settings read from and written to a bit
stream; a value eased towards its target. One file,
`src/langimg/chunk_45.cpp`, 0x8006B3B0-0x8006D388.

66 functions: 64 match, 2 are parked.

The slots and their 0x50-byte objects turned out to be the HUD's feeds and
their texts (include/langimg/hud.h: `HudFeed`, `HudFeedSlot`, `HudText`).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, and eleven
small globals (`langimg.chunk_45_*`), as chunk_23: 2.91.66 code goes on
this far. `ReplayInput::Event` told the compiler (its registers only came out
right with 2.91.66), the first wrapper of the channel set the address
mode (its `lui` before the call, `addiu` in the delay slot).

## The types

- `Table45`: 256 packed entries (`Packed45`: 13, 5 and 14 bits) with a
  cursor and a count; two copies of a 12-byte `Settings45`, the current
  one at 0x414 and the last one written or read at 0x420; a bit stream
  at 0x42C.
- `Bank45`: 16 nodes of 0x40 bytes, then 16 list heads. A head holds the
  context it was started for (`Ctx45`, also the sound with its entry's
  index at 0x3F), the entry and the first node. `Banks45` is two banks,
  the entries they share and a table of handles.
- `Slots45`: slots of 0x24 bytes in a list (`m_first`, `m_last`), each
  with an object (`Virt45`) and a state: 0 free, 1 to 3 the states
  `HudFeed::Update` dispatches on.
- `Ease45`: a value, its target, a rate, and where the current ease
  started.

## The functions

| Function | State | Notes |
|---|---|---|
| `HudFeed::SlotShown` to `HudFeed::Clear`, `HudFeed::FirstFree`, `HudStaticFini` | match | a slot finished, added, unlinked; virtual calls; the first free slot; the bank's last user |
| `HudText::FirstUnused` | parked | the first object whose virtual call fails: the call as the loop's test, registers (8 off) |
| `HudStaticInit` | matches | the bank's first user |
| `HudSprite::IsUsed` to `Ease::Reset` | match | flags; an animation channel's constructor |
| `Ease::Step` | matches | a value eased towards its target (chunk_45b, `-fno-gcse`; group 4u) |
| `ReplayEvent::Set` to `ReplayInput::SetFrameTime` | match | a word packed through bitfields, the table's destructor, reset, cursor and entries |
| `ReplayInput::SetControls` | matches | the settings set from a description |
| `ReplayInput::Record` to `SfxUpdate` | match | the settings written to and read from the stream, a parity, the channel set |
| `SfxLoadMenu` | matches | a bank loaded |
| `SfxUnloadMenu` | matches | |
| `SfxFindBank`, `SfxLoadRace` | matches | a sound's settings looked up; a scene's sounds and music |
| `SfxUnloadRace` to `SceneSoundSet::Stop` | match | sounds started, one at random; the lists' contexts and nodes |
| `SceneSoundSet::Start` | parked | an entry's nodes given to an empty list: a second pointer for a halfword (44 off) |
| `SceneSoundSet::FreeFor` to `SceneSounds::Start` | match | the banks' lists |

- **An address as one `la`.** `gHudTextObjects` declared as an `int` (8 bytes
  or less, so possibly small) comes out as one `la`, with a `nop` in the
  branch's delay slot (`HudStaticFini`); `gSndWorld` declared as an
  array of unknown size is split, its `addiu` in a call's delay slot
  (`SfxQuit`). One file, both forms.
- **Bitfields for a word's bits.** `D_800D5FD8 &= ~2` and the bitfield
  store `D_800D5FD8.m_b1 = 0` give the same instructions in another
  order; only the bitfield matched (`ReplayInput::Rewind`). `ReplayEvent::Set`
  packs three values with stores to three bitfields of `*out`, where the
  shifts and masks written out were scheduled differently.
- **A virtual call through a function returning `void`.** With the
  result ignored, the original's registers came from a cast to a `void`
  function (`VCALLV`, `VCALLV1`: `HudFeed::Clear`, `HudFeed::SlotOut`).
- **A switch with an empty `case 0`.** `HudFeed::Update` tests 1 first,
  then below 2: the decision tree of a switch on 0 to 3 with `case 0:
  break;` (a free slot), not of one on 1 to 3.
- **The callee's result returned.** `ReplayInput::Record` increments a field in
  `$v1`, `$v0` being live: it returns what `ReplayInput::Write` returned.
- **A word copy of a 12-byte struct of bytes.** The settings (shorts and
  bytes, 2-aligned) are copied with three `lw`/`sw`; written as a struct
  copy GCC used halfwords. Copied through a `Words3` cast
  (`ReplayInput::Read`, `ReplayInput::Write`). The same three bytes are compared
  as a word masked to 24 bits (`ReplayInput::Write`).
- **`x - (10 + y)`.** `x - 10 - y` folds to `x - (y + 10)`; the original's
  `addiu -10` then `subu` came from `x - (10 + y)` (`HudFeed::SlotShown`).
- **The entry after the cursor.** `(&t->m_items[c])[1]` folds the `+ 1`
  into the load's offset; `t->m_items[c + 1]` adds it first
  (`ReplayInput::Play`).
- **Loops from 0 over a global table** (`SfxFindBank`,
  `SfxLoadRace`): the open problem of
  [matching_techniques.md](../matching_techniques.md), with each field's
  address from the symbol in the original. `-fno-rerun-cse-after-loop`
  doesn't change these two.

chunk_23's constructor (`__7CModule`, #24) matched during this pass:
the permuter wrote its zeros as one chained assignment,
`o->m_04 = o->m_10 = *(int *)o = 0;`, before the -1 stores.

## Second pass

- `HudText::FirstUnused` matches: its arguments copied into locals and the call as a plain `while` test (`while (VCALL(p, 6)) {...}`).

## Group B near-misses

Four functions matched with per-symbol aliases of the same global, declared
through `__asm__("D_…")` so the chunk's other functions keep the original
declaration:
- **A small alias** (`extern int D_800CB498_la __asm__("gHudSprites");`,
  used as `(Unit4C *)&D_800CB498_la`) makes the address one `la`, which the
  scheduler leaves in place and CSE doesn't share: `HudStaticInit` and
  `SfxLoadMenu` (from 3 off), `SfxFindBank` (from 27: each field's
  address built from the symbol, the "loops from 0 over a global table"
  problem above) and `SfxLoadRace`'s music table.
- **An array alias** (`extern int D_800D13D8_a[] __asm__("D_800D13D8");`)
  does the opposite for a 4-byte global that isn't one of the chunk's small
  globals: its store becomes a split `lui`/`sw %lo` instead of maspsx's
  `$at` form. With it, the small aliases for its two tables and the
  comparisons written `c == t[i].m_02 || a == t[i].m_01`, `SfxLoadRace`
  matched from 54 off.

## Group B near-misses, continued

`ReplayInput::SetControls` (from 22 off) matched with its stores in the original's
order: `m_00 = a` after the second byte, and `t->m_08 = 1` after the last
field. With the field's store last, its 1 and the result's 1 come out as
two loads, as in the original; stored earlier, GCC shared one register for
both.

## Second wave, group 3

- **`SceneSoundSet::Start`** (an entry's nodes taken from the free ones into the
  first empty list; parked at 44 off) matches. The node's halfword at
  0x0C is cleared before `prev = nd;` (after it, GCC made a second
  pointer for the halfword, stepped with the node's), and the node
  pointer is declared before `prev` (the two initial moves swapped
  otherwise). The permuter's output pointed at the store (it took `nd`'s
  address, which no plain code would); the order was found by hand.

## Wave 4, group 4k

- `Ease::Step` from 81 to 25 off. Its start copies both parameters
  (`o` to `$t1`, `dt` to `$a2`) because the target takes `$a0` (it
  conflicts with locals there, so `o`'s preference for `$a0` is dropped):
  GCC does that as written. The rest: the target read again before the
  last test (`tgt = o->m_18;`, as `Font::DrawEditing`'s flags) gives the
  original's copy of it into `$t2` in the first test's delay slot; the
  `MULSHIFT` and the division as two statements (`step = MULSHIFT(...);
  step /= (o->m_14 - tgt) * 38;`) the copy of the product into `$a0`; the
  clamp as `v = cur < -0x1000 ? -0x1000 : cur > 0x1000 ? 0x1000 : cur;
  o->m_00 = v; cur = v;` its `$v1` and store order. Left: the last test
  reads `$t0` and `$t2` the other way round, and the original adds `cur +
  step` after the join where GCC folds `cur + (tgt - cur)` to `tgt`. A
  second variable for either half of the test, the read inside the test
  or the test split into `if`s don't fix it.

## Group 4, wave 4l

- `Ease::Step` (25 off, unchanged): the target's second name for the
  last test, used in each of its five places in every combination (32
  variants), all give the same code (CSE canonicalises them); a copy of
  the target through an empty asm (`__asm__("" : "+r"(t2))`), early or
  late, is worse (35), as is the subtraction kept from folding that way
  (42). A greedy sweep found nothing.


## Group 4, wave 4n

- `Ease::Step` from 13 to 3 aligned (25 to 29 off by position, two
  instructions longer). The target read again into a variable of its own
  (`int t2 = o->m_18;`) used in all but the last test's first comparison
  and the step (`step = tgt - cur`): every comparison and the step then
  read the original's registers (`$t0` for the first and the step, `$t2`
  for the rest), and so do the zero step's tests (10 aligned). Written
  with `||` (`(cur < tgt && t2 < cur + step) || (t2 < cur && ...)`), GCC
  folds the step's block into the sum (`v = tgt`) where the original
  subtracts and then adds; as a `?:` (`cur < tgt ? t2 < cur + step : t2 <
  cur && cur + step < t2`) the two stay apart (3 aligned). Left: from
  the first half's second test the original falls into the second half's
  tests (the `||` form) where the `?:` jumps to the join. `if`/`else if`
  arms, `step = tgt; step -= cur;`, the sum in a `do { } while (0)`, `cur
  += step`, the `||` inside a `?:`, and `-fno-*` switches for cse, gcse
  and jump threading don't keep the `||` form from folding.

## Group 4, wave 4o (tries, nothing kept)

- `Ease::Step` (3 aligned): with the `||` form of the last test,
  sixteen ways of writing the step (`tgt - cur`, `-(cur - tgt)`, `step =
  tgt; step -= cur;`, `(tgt - cur) * 1`) and the sum (`cur + step`,
  `step + cur`, `cur += step`, `v = cur; v += step;`) all fold to the
  target (10 aligned, 108 instructions for 109). CSE follows the
  fallthrough into the sum's block and folds `cur + (tgt - cur)` there.

## Group 4u

- **`Ease::Step` matches, cut into chunk_45b (`-fno-gcse`).** With the
  `||` form of the last test and `-fno-gcse` the shape is the original's:
  GCSE was what merged the test's `cur + step` with the sum after the
  join (and so folded `cur + (tgt - cur)` to `tgt`); CSE's switches had
  been tried alone, GCSE's not with the `||` form. What was left were
  registers: the second target read into a variable of its own before
  the test that reads it (`int tg = o->m_18; int t2 = tg; if (o->m_14 !=
  tg)`), so the first target (`o->m_04`) keeps `$a0` and the second gets
  `$t0`, its copy `$t2`. Compiling chunk_45 with and without the flag
  (the objects compared function by function), it changes
  `HudFeed::Remove` before and `ReplayInput::Write`/`ReplayInput::Read` after, so
  chunk_45b is this function alone and chunk_45c (chunk_45's flags) goes
  on from `ReplayEvent::Set`.
