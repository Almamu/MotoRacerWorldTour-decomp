# The game's chunk_28: static objects and a save (#29)

What's here:
- **Static objects.** Two singletons and a pair of 0x74-byte objects,
  constructed the first time and destroyed the last time (each with its
  own counter, as GCC's static initialization does).
- **The game object's teardown.** Two arrays of pointers freed, five
  values saved to globals, two others freed through `HudFeed::~HudFeed`.
- **A save.** Its settings copied out to globals, with a 0x28-byte and
  a 0x14-byte block.
- **Small helpers.** A name formatted with `sprintf`, the state set from
  a key (a switch with a jump table), and short call chains.

One file, `src/langimg/chunk_28.cpp`, 0x8004970C-0x8004B4B0.

19 functions: all match.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, five
small globals.

## Notes

- **An object's size decides how its address is loaded.** With split
  addresses, the address of a global bigger than 8 bytes is split
  (`lui` into a temporary, `addiu` into the target, the halves free to
  move). A global of 8 bytes or less is a candidate for small data, so
  GCC emits the `la` macro instead (both halves in the target register,
  together, never in a delay slot). The original loads the static pair's
  address (`gWorldViews`, two 0x74-byte objects) and the save's
  destinations the `la` way. Declared as `int` and cast where used,
  `CModuleMr3StaticFini`, `CModuleMr3StaticInit` and `Race::SettingsRestore` matched. This is
  why the scalar declaration (chunk_47's) works. A `jal` followed by a
  `nop`, with the `lui`/`addiu` pair just before it, is the sign
  (`RaceSlots::End`).
- **The byte-offset form, again.** `CModuleMr3::VrmFileName` shifts its index
  before loading the table's address:
  `*(char **)((u8 *)&gTrackShortNames + (i << 2))` with the table declared as
  a scalar.
- **Not a mixed chunk.** Before the size rule, these functions looked as
  if built without split addresses. With `-mno-split-addresses`,
  `CModuleMr3StaticInit` matched but `CModuleMr3::VrmFileName` didn't. The size rule
  explains both with one setting.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::Detach` | matches | a game object's teardown |
| `CModuleMr3::Stop` | matches | the game ended: tables freed, globals put back |
| `CModuleMr3::Destroy` | matches | arrays freed, values saved |
| `CModuleMr3::FreeBikes` | matches | a call |
| `CModuleMr3::VrmFileName` | matches | a name formatted |
| `CModuleMr3StaticFini`, `CModuleMr3StaticInit` | match | the static objects destroyed and constructed |
| `CModuleMr3::LevelFileName` | matches | a name formatted with a suffix |
| `RaceSlots::Load` | matches | the level's loader: classes' vtables, 51 variables, one export (group D105) |
| `RaceSlots::Start` | matches | the free memory shown |
| `RaceSlots::Stop` | matches | a buffer freed |
| `RaceSlots::End` | matches | the static pair stopped, a virtual call |
| `Race::SettingsRestore` | matches | a save's settings copied out |
| `Race::StartDemo` | matches | a demo set up: the settings, three items |
| `Race::SettingsFromMenu` | matches | the race's settings from the cards' block, the card set up by the state |
| `Race::StartFromMenu`, `Race::Start` | match | call chains |
| `Race::GameModeForTrack` | matches | the state from a key |
| `Race::ChooseTrack` | matches | the race's settings by mode |

## Second pass

- `RaceSlots::End` matches: the virtual function it calls returns a value (`int (*m_6C)(void *)`), which put the function and its delta in the original's registers.

## Third pass

- `CModuleMr3::Stop` matches: the game's end, its three tables freed with
  `delete[]` on byte pointers. Written as `__builtin_vec_delete(p)`, the
  table's pointer after each call came out in `$v1` instead of `$v0` (6
  off).
- `Race::StartDemo` matches as written: the settings reset and three of
  chunk_25's `ModuleRunner::Post` items, its repeated constants in saved
  registers.
- `Race::SettingsFromMenu` (the cards' settings copied out) is still asm: through a
  struct for `gGameState` GCC keeps one base for every field and the
  calls, where the original loads the fields from one base and each
  table's address afresh (the size rule above suggests declaring its
  parts as separate small objects; not tried).

## Group B near-misses, continued

`CModuleMr3::LevelFileName` went from 23 off to 6 with `sprintf`'s arguments read into
locals in order (the format, the name's address, the word, the suffix)
before the call. Left: the name's address in `$t0` where the original
reuses `$v1`, and the word's high half in `$v0` where the original loads it
into `$a3` itself.

## A second linker symbol

`CModuleMr3::LevelFileName` reads `gBikeSuffix` with `lui`/`lw` while the chunk's other
functions read it through `$gp` (it's one of the chunk's small globals): two
original files declared it differently. A second name for the address,
`gBikeSuffix_far = 0x800C5E2C;` in `linker/langimg/undefined_syms_manual.txt`,
declared `extern int gBikeSuffix_far;`, gave the original's code (6 off to
0); an `__asm__` alias can't, as maspsx goes by the name.

`Race::ChooseTrack` (the race's settings by game mode, 316 instructions) matched
with the same symbol for its last store, plus:
- small `__asm__` aliases for `gGameState`, `gGameSettings` and `gSettingsCurTrack`,
  whose addresses the original builds with one `la` each;
- the modes' branches each storing their own pair, so GCC merges their
  tails as the original's;
- one `n = 1` after the `if`, which reorg copies into the jump's delay slot;
- `gSettingsCurTrack` indexed by a hand-scaled byte offset;
- the clamp as `if (c > 0) { r = 8; if (c < 9) r = c; } else r = 1;`;
- in the first branch, `gGameBike` stored before `gGameP1Bike` and
  `gGameAiSkill` (the other orders let the scheduler move the loads);
- the zero word after its jump table spelled out in `.rodata`
  (`gRaceSlotsRodataPad`).
- `RaceSlots::Start` written and parked (71 off): the free memory shown,
  then two runs of four lookups on the screen's tables, each into a sound
  set (`Show28`), and the display's vtable call. The middle is the
  original's. Left: the start, where GCC folds `(_ramsize - 16) - n`
  into `_ramsize - r` and keeps `r` in a saved register, and the
  vtable call's registers.

## Group 2

`Race::SettingsFromMenu` is written and parked (38 off): the cards' block's five
fields read into locals before the stores (GCC won't move a load from
the block's pointer above a store to a global), the state from
`gSettingsGameMode` by the player, and the card's function for the state. What
differs is the scheduling of the first twenty instructions: GCC loads the
index first and the state's word from `gSettingsGameMode` above the zero stores,
where the original loads the five fields in their stores' order and the
state only after the store to `gGameTwoPlayers`, as if that load could alias
the stores. Tried: the fields read in place, through the block's address
or `t->m_0C[k]`, the stores as fields of one-word structs (which fixed
chunk_26's reload, see there), a `volatile` load, 2.95.2,
`-fno-schedule-insns` (26 off, so it is the first scheduling pass) and
a 15-minute permuter run.

## Group 2, wave 4

`Race::SettingsFromMenu` from 38 to 13 off: three statements wrapped in
`do { } while (0)` (`tools/sweep.py dowhile`, run again on each result:
the call in the kind 8 branch, then the stores to `gGameSeatBikes` and
`gGameDifficulty`) gave the five fields' loads and the call's arguments the
original's registers. Left: the `gSettingsGameMode` table's address, which the
original builds among the stores and GCC after them.

## Group 2c, wave 4

`RaceSlots::Start` from 71 to 65 off: the printed value's `_ramsize - 16
- n` had been folded to `_ramsize - r` (`n` is the call's result `r`
less 16), keeping `r` in a saved register. With the margin in a local
(`int m = 16;`, used for both `n`s and the printed value) GCC subtracts
16 and `n` as the original; the scaled width read into a local before
the call makes the global load after it, as the original. Left: the
index of `gTrackMemBudgets` loaded first (the original loads the object's
fields first; the statements' orders, the index or the call's argument
in locals don't move it), which puts the rest one instruction late, and
the scaled width's register (`$v1`, the original `$v0`, in every form
of the product tried).

`Race::SettingsFromMenu` (13 off) again: the original computes the state table's
address between the stores (`sll` after the store to `gGameDifficulty`, the
`la` after `gGameP1Bike`'s). Each of its three `do { } while (0)`s removed
(16 to 38 off), the table's address in a pointer set after either of the
first stores or before them (21, 22), or read through a pointer set at
the start (22): all further off.

## Group 2h, wave 4

`Race::SettingsFromMenu` from 13 to 11 off: the state table `gSettingsGameMode` declared
8 bytes long (`extern int D_800D48A8s[2] __asm__("gSettingsGameMode");`, -G8
small data) and the four middle stores in `do { } while (0)`s (all 256
combinations of the eight stores compiled) give every register. Left: the
index's `sll` and the table's `lui`/`addiu`, which the original schedules
among the stores and GCC after them; the table's read moved to each
position among the stores, as a pointer or a value local, didn't change
it.

## Group 2i, wave 4

`RaceSlots::Start` from 65 to 16 off. The screen's table `gTrackMemBudgets`
through an 8-byte alias (`extern u8 D_800C5FF4s[8]`, indexed through a
cast to `Scr28 *`): as -G8 small data the index is scaled before the
table's address, and the start matched (the "first loads' order" was
this). The printing call in a `do { } while (0)` (`tools/sweep.py
dowhile`) fixed the instruction the rest was shifted by, and its first
argument read into a local after `t` (the permuter's find) the label's
address order. Left: `t` in `$v1` where the original has `$v0`
(`_stacksize` is loaded before `t` is added here, after it there) and
the vtable call's registers at the end. A position count hides this
kind of progress: with the alias alone it read 166 (one instruction
short), 21 when aligned.

## Group 2j

`RaceSlots::Start` matches. Two changes took the last 16:

- The vtable function declared returning an `int` (`int (*m_64)(void *o,
  int n)`, its result unused), as `RaceSlots::End`'s: the call then takes
  `$v0` for the function and the object stays in `$a2` (16 to 10).
- The scaled width in a statement of its own: `int t =
  TrackMemSize(e); t = t * 281 / 256;`. Written as one expression the
  multiplication's last `addu` went to `$v1` and `t` kept it, so
  `_stacksize` could take `$v0` and the second scheduling pass loaded it
  early. With the call's result its own value, `t` ends in `$v0` as the
  original's, and `_stacksize` loads after it is added (10 to 0). The
  dumps showed the first scheduling pass already had the original's
  order (`-dS`): the difference was the registers, not the order.

With those, the `do { } while (0)` and the label's local were no longer
needed and are gone.

## Group 2l, wave 4

`Race::SettingsFromMenu` (4 aligned): the state table's address computed into a
pointer local between the stores (around, inside or after the `do { }`s)
is worse (18 aligned). The scheduling of the index's shift and the table's
address among the stores is still open.

## Group 2m, wave 4

`Race::SettingsFromMenu` (4 aligned): gSettingsGameMode is the block's 0x0C (Tab28 at
gGameSettings). Read through the block (`((int *)((u8 *)t + 0xC))[k]`, or
with the offset added after the index), CSE folds the table's address
into the block's, two instructions shorter (15 aligned). A pointer to the
slot set before or after each store inside the `do { }`s, as the
original's scheduling would suggest, is 13 to 18 aligned.

## Group 2n, wave 4

- `Race::SettingsFromMenu` (4 aligned): an observation on the schedule. In the
  original the index's `sll` and the table's address are moved up among
  the five stores (each as soon as its register is free), but the
  table's load stays after the last store. So nothing blocks the
  scheduler there (the `do { }`s here are loop notes, which it doesn't
  cross), and the load may alias the stores. These didn't do it:
  - all five stores without `do { }` (19 aligned);
  - the table read through `t` (`*(int *)((u8 *)t + 0xC + k * 4)`, 15
    and 20, two instructions short);
  - the index read back from `gGameTwoPlayers` (4, the same code).

## Group 2q: RaceSlots::Load

Written for the first time (728 instructions, 7 off aligned, the frame
and spills the original's). Eleven objects are made only for their
vtables (`new` with an inline or outlined constructor; `__6Cobjet`,
`__5CName` by their asm names) and deleted again (`if (o)` the vtable's
second entry with 3, GCC 2's virtual destructor call). Between, a table of
eleven `{ char name[0x20]; void *vt; }` is built in a block's temporary
and copied as one 0x18C-byte struct (the loop of four words); its stack
slot is then reused by the 51 variables' pointers, the pair and the
`RECT` (block-scope aggregates are temp slots, freed with the block).

- Each element is cleared first (a C++ struct's aggregate initializer:
  `TYPE_FIELDS` holds the class's own `TYPE_DECL`, so `store_constructor`
  sees fewer elements than fields and clears), then the name copied, its
  tail cleared, the vtable stored. The strings are in the disassembled
  `.data` (langimg's literals all are), so the copy is written as a
  byte-aligned struct copy of the string's length (`lwl`/`lwr` and `lb`/`sb`,
  as GCC's block move) and the clears as `memset`s. The element's clear
  through a `memset` returning `void *` and the tail's through one
  returning `void` (an asm alias) put the vtable's temporary in `$v1` and
  the string's `%hi` in `$v0`, as the original (a library call with no
  value, from GCC's own clear, sets no `$v0`).
- `o1` and `o11` tie in global alloc; declaring `o11` first gives the
  original's `$s7`/`$fp`.
- Left: the pair's `memset` arguments and `&vars` (kept in a saved
  register through a pointer local, as the original's `$s2`) are scheduled
  at the top of the variables' block, where the original has them just
  before the second block's pointer is reloaded; `&p` and `&vars` swap
  `$s0` and `$s2`.


Group 2r (`RaceSlots::Load`, still 7 aligned): `tools/regprio.py` shows why
the saved registers swap. `&p` (3 references) lives 133 insns, from the
top of the variables' block where sched1 puts the `memset`'s arguments,
so its priority (226) is below `pv`'s (909, 22 insns) and `pv` takes
`$s0`. In the original `&p` is set just before the second block's pointer
is reloaded, a life of about 25 insns, which would put it above `pv`. So
it is the scheduling alone. Tried with no change or worse: `pv` after `p`
or set just before the call (9 to 11), no `pv` (9), `&p` through a
pointer local before or after `pv` (7, 11), `p` declared before `vars`
(104), and an explicit `memset(&p, 0, 8)` plus two stores instead of the
initializer, through either `memset` (7, 13) or with `pv` set between
them (11).

## Group 2s, wave 4

`RaceSlots::Load` (7 aligned). The pair's initializer is a `memset(&p, 0,
8)` and two stores; in the combine dump its three argument moves (and
`&p`, `sp + 0x280`) come right before the call, after the variables'
stores and `&vars`, as in the original. sched1 then moves the four to
the top of the block, where the original keeps them just before the
spilled `b`'s reload (between the `a`-based stores and the `b`-based
ones). `&p` then lives the whole block and loses `$s0` to `&vars`. A
pointer to `p` (`Pair28 *pp = &p;`) in an inner block before the call
gives the same code (CSE); `pv` declared after `p` is worse (11).

## Group 3ag (permuter)

`Race::SettingsFromMenu` (4 aligned): 30 min (`-j1`), 14k iterations, base score
685, best 330. Every candidate under the base adds a dead
`if (D_800D48A8s) { } else { D_800D5F54_la = c; }` (the table's address
tested, always true), which pulls `%hi(gSettingsGameMode)` up among the
stores. Our count says it is worse (14 aligned), not better. So is
`int *e = &D_800D48A8s[k];` among the loads at the top (13).

## Group 3ah (assignment sweep)

`Race::SettingsFromMenu` (4 aligned, unchanged): the four middle fields each in its
local or read at its store, the state in no local (`gGameMode` read
back), a fresh local or one of the fields' variables (`b = D_800D48A8s[k]`,
as the original's `$v1` holding `b` then the state suggests), and every
subset of the four stores in `do { } while (0)`: 1024 variants (`-j1`),
none better.

## Group 1al

`RaceSlots::Load` (7 aligned) and chunk_27's `CModuleMenu::Start` (25) share the
class table's code (runs of 60, 57, 49, 47 opcodes; issue-28's Group 1al):
both builds already right there, nothing to lend either way.

## Group 3ak (long permuter run, `-j4`, 90 min)

`Race::SettingsFromMenu` (4 aligned, unchanged): 94k iterations with weights
favouring natural rewrites (chunk_40's write-up), base score 685, best
230. Every find under the base loads the state `D_800D48A8s[k]` early,
between the do-blocks, into a variable, and each is invalid: one stores
`b` after reading it uninitialised, one overwrites `b` with `a` before
`b`'s store, one loads the state into `c` before `c`'s store. Written
validly (a fresh local or the dead `a`, or `b` once stored, set before
each later do-block or the `gGameTwoPlayers` store): 4 to 18 aligned, never
under the base's 4.

## Group D5

`RaceSlots::Load` (7 aligned, unchanged), the scheduler read (`-dS -dR`,
docs/matching_techniques.md, "Reading the scheduler's decisions"). In
sched1's block from the vars' stores to the `memset` call, the three
argument moves (`$a0`, `$a1`, `$a2`) are ready from `T-10` with
priority 1, as are the 39 + 12 stores; each cycle the moves sort first
(the highest luid) and lose to the next store (`insn N has a greater
potential hazard`), so they go to the top. sched2 is the same with the
stores at priority 2. In the original they win after the last twelve
stores, before `b`'s reload: so in the original's RTL something stops
the first 39 stores' being ready (or raises the moves) at that point,
which none of the earlier forms gives.

## Group D5b: `RaceSlots::Load` (still 7 aligned)

The compiler's scheduler is sched.c, not haifa-sched.c (the dump's "insn N
has a greater potential hazard" is sched.c's `schedule_select`), and it
schedules each block backwards from its end. In a group of equal priority
it takes the insn with the largest potential hazard, so the stores (the
memory unit) always go before the argument moves (no unit), which end up
at the top. The moves can only win while every store is blocked, which
happens when a load has just been scheduled and holds the memory unit.
In the original the moves sit right before `b`'s reload (`lw $t1,
0x344($sp)`) and `&vars`, after the 39 `a`-based stores: the pattern a
load in sched1's block would give. But `b` is a pseudo at sched1 (its slot
is a spill), so sched1 sees no load there; sched2 sees the reload but the
moves are already at the top, with the lowest luids. With
`-fno-schedule-insns` (whole file, 390 aligned, so only as a probe)
sched2 alone puts the moves around the reload, close to the original.
So the original's sched1 most likely had a load in that block: `b` read from
memory there rather than kept in a pseudo. `u8 *volatile b` (a load at
each use, 754 instructions) puts the moves next to the call; a single
load of `b` from its slot is what is needed and no natural form of it is
found yet (an addressed `b` changes the frame).

## Group D6

`Race::SettingsFromMenu` (4 aligned, unchanged), a reading of the original's
order. Without the `do { } while (0)`s (`-dS`), sched1 gives each field
load a top priority (`7f000001`: set once, live after), because the
loads through `t` (base `gGameSettings`) and the stores to the other
globals can't alias. So the index's load and the state's
`gSettingsGameMode[k]` go to the top, which differs from the original. In the
original all five loads come before the first store, in source order,
and the state's load stays after `gGameTwoPlayers`'s store but above
`gGameAiSkill`'s. That fits memory references that may alias each other,
which needs `t` with no known base for alias.c. Alias.c's
`find_base_value` returns 0 for `(plus (k << 2) sym)` when the index
comes first. Also, `gGameAiSkill = 0;` may have come after `gGameMode =
...` in the source. Not tried yet: `t` from something whose base alias
analysis can't see, with the `do`s dropped.

## Group D6b

`Race::SettingsFromMenu` (4 aligned, unchanged). I tested group D6's aliasing
reading with egcs 1.1.2's alias.c (`find_base_value`,
`base_alias_check`, `true_dependence`) and `-dS`/`-dR` dumps.
- Without the `do`s, the stores to the `D_800D5F*` scalars don't
  depend on each other (different symbols), and the table's load
  (base `gSettingsGameMode`) can't alias them. sched1 then moves everything
  (26 aligned).
- With the table's base unknown (an `int` copy of its address passed
  through an empty asm, `*(int *)(k * 4 + tb)`), the load does conflict
  with the stores. `gGameAiSkill = 0` then lands right after the load and
  the table's load after the five stores, as in the original: 10
  aligned. Left are `a` and `b`'s registers and whether the `sll` or
  the `la` comes first. Hiding the base behind a pointer doesn't work.
  `find_base_value` returns a pointer register itself as the base, and
  a `REG` base never conflicts with a symbol (`base_alias_check`
  returns 0 for two non-`ADDRESS` bases), so it has to be an integer.
- With `t` hidden too, or the table read as `t->m_0C[k]` (`gSettingsGameMode`
  is `gGameSettings + 0xC`), hidden or not: 20 to 27.
- Natural forms that might give an unknown base all fold back to a
  symbol in CSE: the address in a variable set twice (`p += k`,
  `p = &p[k]`), or one pointer reused for `gGameChamps`. They come out
  at 17 to 26.
- The `do` form's order comes from its loop notes. Each note makes the
  insn after it a barrier, so the `sll`, the `la` and the sum can't go
  above `gGameTwoPlayers`'s store. The original's `sll` sits between the
  stores to `gGameDifficulty` and `gGameP1Bike`, and its `la` between
  `gGameP1Bike` and `gGameP2Bike`. Barriers would explain that only if
  the index and the address were computed in the source between those
  stores.

## Group D10

`Race::SettingsFromMenu` (4 aligned): I tried the state table split (`gSettingsGameMode[k]`),
small (`D_800D48A8s[k]`), and as a pointer taken before the stores
(`int *p = &gSettingsGameMode[k];`), each with each of the 16 combinations of
`do { } while (0)` around the four field stores. The best is the current
form (small, all four in `do`s, 4). Split with the first and third
stores in `do`s gives 6. The `sll` and the `la` sit right after the
stores that free their registers (`$v0` after `gGameDifficulty`, `$v1` after
`gGameP1Bike`). That is where a free-floating insn goes in the backward
schedule, so the original had no barrier in that block. The blocker is
the load's memory dependence on the stores (group D6b), not the
address's split.

## Group D12

`Race::SettingsFromMenu` matches (4 aligned before). Two pieces:
- The seven stores before the state's load, and the load itself, go
  through `volatile` (`*(volatile int *)&gGameDifficulty = a;`, `gGameMode =
  *(volatile int *)(...)`). sched.c never moves two volatile references
  past each other (alias.c's `true_dependence` and `anti_dependence`
  return 1 when both are volatile), so the load stays under the stores
  and the stores keep their order, with no `do { } while (0)` barriers.
  Every other insn floats, as in the original. With fewer than all seven
  stores volatile (all 128 subsets tried), the stores or the load move.
- The table is read as `*(volatile int *)((k << 2) + (char
  *)D_800D48A8s)`, the index first, so the `sll` is expanded before the
  table's `la`. After reload the `sll` writes `$v0`, which
  `gGameDifficulty`'s store reads, and the `la` writes `$v1`, which
  `gGameP1Bike`'s reads, so each has an anti-dependence on its store. In
  sched2 the two become ready together after the `addu`, both priority 2
  with no unit, and the tie goes to the later luid. With the `la`
  expanded second it is placed lower, under `gGameP1Bike`'s store, and
  the `sll` goes up under `gGameDifficulty`'s, as in the original. As
  `D_800D48A8s[k]` it is 1 aligned (the two swapped).
- Why the plain form can't do it. alias.c gives the load's address,
  `(plus (reg sll) (reg la))`, the table's symbol as its base
  (`find_base_value` takes a `SYMBOL_REF` operand first), and differing
  symbols never alias. The base is lost only if the address register
  has no symbol behind it: set twice from unrelated values, or first
  set from the shift and then added to in place. `o = k << 2; o +=
  (int)D_800D48A8s;` does make the load depend on every store (16
  aligned, the rest unchanged), but no form of it is natural. So the
  original may have read these globals as volatile, or through
  something alias.c couldn't see; the casts reproduce that.

## Group D25: `RaceSlots::Load` 7 to 5 aligned

A `DELAY_SLOT_BARRIER()` between the variables' initializer and the
pair's (`Pair28 p = {...}`, whose clear is the `memset`) keeps the
`memset`'s three argument moves and `&p` below the 51 stores in sched1.
`&p` then lives a few insns and takes `$s0`, `&vars` `$s2`, as the
original's (group 2r's swap is gone). The barrier also holds them in
sched2, though, so they come right before the call, where the original
has them before `b`'s reload (`lw $t1, 0x344($sp)`). That needs a
barrier for sched1 only, or a load in sched1's block there; none found:
- a barrier inside the initializer (a statement expression for one
  element, `({ DELAY_SLOT_BARRIER(); a + 0x494; })`) makes GCC build the
  whole array another way (748 instructions); the 51 elements as
  assignments are 724 and far off (266 aligned);
- `OPAQUE` on `a` or `pv` there (211, 10 aligned), `CLOBBER_REG("$4")`
  (the same as the barrier, 5);
- `b` read once from a volatile copy in the variables' block (the load
  sched1 would need) gives the variable a slot of its own and changes
  the frame.

## Group D25b: `RaceSlots::Load` 5 to 4 aligned

The barrier before the pair's initializer replaced by a pin: `&vars` in
`$s2` (`register void **pv asm("$18") = vars;`). With the `memset`
arguments where sched1 puts them (the top of the variables' block), `&p`
then takes `$s0` as the original's, and the only difference left is
those four moves' place: at the block's top, where the original has them
just before `b`'s reload. `match.h` is no longer included.
- In sched2 the moves have the lowest luids in the block, and an `addiu`
  of the variables' addresses is always ready when the stores are
  blocked, so they never move down. They would need sched1 to leave them
  between the `a` and the `b` elements.
- With the pin and the barrier together: 5. A barrier after the pair's
  initializer instead: 7. `*const` on `l`, `a` or `b`: no change.

## Group D25c: `RaceSlots::Load` (still 4 aligned)

Read in sched1's dump (`-fsched-verbose=5`). The pair's four `memset`
argument moves have no predecessors, so they are ready from the first
cycle (just above the call). They have priority 1, the same as the 51
stores. Every cycle a store is ready, and stores win on potential hazard.
After each store, its `addiu` (a pseudo set once) is raised to the top
priority. The moves are only taken when nothing else is left, at the
block's top. The pending-list flush at the 33rd store (element 32 depends
on every earlier store, the later ones on it) doesn't leave a free cycle
either: element 32 is ready as soon as the last later store is placed.
For sched1 to leave the moves between element 38 and element 39, some
cycle there must have no ready store and no raised `addiu`. That needs a
latency the stores wait on, a load (2 cycles) that element 39 and later
depend on. In the original that is probably the place of `b`'s spill
reload, which sched1 doesn't see.
- Tried: `b` through a copy pinned to `$t1` (the reload's register),
  behind `OPAQUE`, or through a `volatile` copy, for the `b` elements
  only: 34-213 aligned (the copy adds a register or a slot).

## Group D30 (not changed)

`RaceSlots::Load` (4 aligned). Group D28c's luid reading doesn't reach
it: the `memset` arguments are hard-register moves with no
predecessors, so their place in sched1 is set by the stores' potential
hazard and the raised `addiu`s, not by a tie, and no call precedes them
in the block for the call-crossing rule to act on. In sched2 they lose
the cycle after `b`'s reload to an element's `addiu` with a larger luid
(group D25b), which only changes if sched1 leaves them lower: the load
group D25c describes.

## Group D51 (tries, nothing kept)

`RaceSlots::Load` (4 aligned, unchanged).
- `b` made addressable (`(void)&b;` or `u8 **pb = &b;`), so that sched1
  sees its read as a load (the latency group D25c asks for between
  elements 38 and 39): g++ then builds the variables' initializer in a
  temporary and copies it (748 built, frame 0x460, 358 aligned). `ok`
  addressable alone: unchanged (4).
- The initializer split, the first 39, 40, 44 or 45 elements in it and
  the rest as stores after it: an initializer shorter than the array is
  cleared by a `memset` of the whole array first (732 built, 12 aligned).

## Group D54 (tries, nothing kept)

`RaceSlots::Load` (4 aligned, unchanged). The permuter for 45 minutes at
`-j8` (109,000 iterations, its own randomization) from the parked C,
written for its parser in a scratch copy (`Str28<n>` as one plain
struct per length, `struct Str28_12 { char m_c[12]; }` and so on,
pasted in `CLS28`; the same instructions): base score 395, best 360,
every one of them a call moved (`VrmTableFill()` among the
deletions, `Particles::OnTexturesLoaded()` into a block) or `ok = 0` moved under a
condition, none equivalent. `ok = 0` at each place it can go
equivalently (after the deletions, before the pair, before the
`ClearImage` test or `SdfLoad`, after the class table): 7 to 37
aligned, and before `o11`'s constructor 4 (as it is).


## Group D83 (read only)

`RaceSlots::Load` (4 aligned, unchanged). #1163's `OPAQUE` lever has
nothing to work on: no global load is folded (every load and store
count matches the original's). What is left is the `memset`
arguments' place among the table's stores (D25c).

## Group D98 (tries, nothing kept)

`RaceSlots::Load` (4 aligned, unchanged). Plain forms (#1199's lead):

- `pv` unpinned: 7 aligned. With no `pv` at all: 9.
- `b` declared `u8 *volatile`, so sched1 sees its reads as loads: every
  element then loads it again (754 built).
- `l` read through a `volatile` copy, with `b` set from it just before
  the table: 262.

The block-boundary reading in issue-28's group D98 applies here as
well. The four `memset` arguments would sit where the original has
them if a block began between elements 38 and 39, but an initializer
has no place for one.

## Group D104 (tries, nothing kept)

`RaceSlots::Load` (4 aligned, unchanged). The premise of D25c (a load
between elements 38 and 39) tested, and other source shapes for the
table and the pair:

- **The table as 51 assignments** (`vars[0] = a + 0x74;` and so on)
  builds the same code as the initializer: 728, 4 aligned. The
  initializer's `(clobber (mem:BLK vars))` changes nothing, so the
  original may have written either.
- **A real load of `b` doesn't give the original's order.** With the
  assignments (so the table is still built in place) and `b`'s address
  kept by a use, sched1 sees `b`'s reads as a load. The `memset`
  arguments still go to the top. The load and `b`'s five elements sink
  below elements 44-50 instead (43 aligned, frame moved). A `(void)&b`
  or an unused `u8 **pb = &b` is purged again (`purge_addressof`): `b`
  stays a pseudo, only renumbered, so its spill slot moves (26-29). With
  `u8 *const b` the address-taking does nothing at all (4).
- **What the original's sched1 did:** with `-fno-schedule-insns` (a
  probe for the whole file), sched2 alone puts `addiu e37`, `addiu e38`,
  `&p` and the three moves next to the reload, with `sw e37`, `sw e38`
  after them, as in the original. In that build the moves keep their
  source luids (after every store). So the original's sched1 most likely
  left the moves where expand put them, instead of hoisting them over
  the stores. A block boundary between the table and the pair's
  initializer, seen by sched1 but gone by sched2, would do that. A
  barrier there (D25, a `do { } while (0)`, a `DELAY_SLOT_BARRIER()`)
  is still there in sched2: 5-6 aligned. `find_basic_blocks` starts a
  block only at a label, after a jump or barrier, or after a call in an
  EH region (none under `-fno-exceptions`). So this would need a label
  that jump2 deletes after reload, and no plain source form found gives
  one.
- The table as an anonymous `struct { void *a[39]; void *b[12]; }` (or
  three parts): g++ clears it with a `memset` of 0xCC first (732 built,
  12 aligned), so struct forms are out. The `b` part written through a
  walking pointer (`*q++ = b + 0x78; ...`) or with `l->m_04` in a local
  around it: 4. The pair declared before the table: 129.
- The permuter for 60 minutes at `-j8`, with a `PERM_RANDOMIZE` over the
  table, the pin and the pair, and a `PERM_GENERAL` on element 39 (`b +
  0x78` or `l->m_04->m_04 + 0x78`): 395,000 iterations, base score 395,
  nothing lower (116,000 ties, the rest worse or not compiling).

## Group D105: `RaceSlots::Load` matches

The source rebuilt from the call it feeds: `SdfLoad` takes three lists
with their counts (51 variables, 11 classes, 1 export), so the export is
an array of one, `Pair28 p[1] = {{a + 0x47C, a + 0x480}};`, not a
struct. 4 aligned to matching.
- An array's initializer with every element given starts with `(clobber
  (mem:BLK p))` (`store_constructor`: the array isn't cleared, so the
  old value is declared dead), then clears the element (C++'s field-count
  quirk, the 8-byte `memset`) and stores the two fields. The clobber is
  what group D104 looked for: in sched1 the `memset`'s argument moves stay
  after the variables' stores, and sched2 puts them before `b`'s reload,
  as in the original.
- The `$s2` pin on `&vars` isn't needed with it: a plain `void **pv =
  vars;` matches (`vars` passed directly: 3 aligned, `&vars` set again at
  the call).
- The class table written as the original's initializer, `Cls28 cls[11]
  = {{"CanimVertex", o1->m_vt}, ...}` with the objects at function scope,
  builds the same code as the `CLS28` macros (it is built in a temporary
  and copied, as `cls = t` writes out), but its literals would be the
  chunk's own data, so the macros stay.
