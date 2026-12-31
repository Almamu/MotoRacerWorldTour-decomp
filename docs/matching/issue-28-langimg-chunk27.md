# The game's chunk_27: a race on chunk_23's named objects (#28)

A class on chunk_23's named objects (`Obj27`, its vtable at 0x68), with
two players' and three others' racers (chunk_05's, 0x184 bytes each),
their tiles and a stage:
- its destructor: its buffers freed, its members' destructors called,
  last first, then chunk_23's;
- the race's cleanup: what it allocated freed, globals reset, five
  globals set from its fields;
- its handlers: another named object found by its state and given data,
  the stage told, a check through the vtable;
- each racer given its tile's slot.

Also two destructors of classes on `Cobjet`, and a word stored.

One file, `src/langimg/chunk_27.cpp`, 0x80046F2C-0x8004970C.

18 functions: 14 match, 4 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one small
global (`gMenuStopBuffer`).

## Notes

- **A comparison as a value.** `CModuleMr3::EndRace` tests `gGameMode == 8`
  with `xori` and `bnez`, where `if (gGameMode == 8)` gives `li` and
  `bne`. With the comparison returned by an inline function, or kept in
  a local, it matched.
- **`void`, not `return 1`.** The same function ends by storing 1 at
  0x348 with `$v0`; returning 1 as well gave a second register. It's
  `void`.
- **A global that keeps its place.** `CModuleMenu::Destroy` stores 1 to
  `gGameShowRecords` after five stores through the object. Declared `int`, GCC
  moved that store above them; declared as an array of two with its
  neighbour (`gGameShowRecords[2]`, the second being `gGameMenuFresh`), it stayed
  after them. GCC 2 assumes a scalar global and a field reached through a
  pointer don't overlap; an array element may.
- **A value computed before a call.** `CModuleMenu::Attach` subtracts 0x8000
  in the delay slot of the call printing the value; with the difference
  in a local set before the call, it matched (the permuter).
- **Member arrays destroyed.** `_._10CModuleMr3` destroys two arrays of
  racers from their ends, each after testing its address. Written as
  `if (o->m_7A4) { e = o->m_7A4 + 3; while (o->m_7A4 != e) ...` it
  matched; with `e != o->m_7A4`, the comparison's registers swap.
- **Parked.** `CModuleMr3::DisplayOn` keeps the players' count on the stack and
  its second loop's pointers in other registers.

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMenu::Start` | parked | the menus set up: a module's symbols, its load, the sounds' and the stage's tables |
| `CModuleMenu::DisplayOn` | matches | another object's tile given data |
| `CModuleMenu::DisplayOff`, `CModuleMr3::DisplayOff` | match | a check through the vtable |
| `CModuleMenu::Destroy` | matches | the race's cleanup |
| `CModuleMenu::Draw` | matches | the stage told the state |
| `CModuleMenu::Frame` | matches | the game's step by the stage's state |
| `CModuleMenu::Quit` | matches | an event sent, the stage told |
| `CModuleMenu::Attach` | matches | another object set up, a value from `HeapLargestFree` passed to it |
| `CModuleMenu::Detach` | matches | another object's fields set |
| `CobjetEnvMapDelete`, `CobjetVFontsDeleteCopy` | match | destructors of classes on `Cobjet` |
| `__10CModuleMr3` | matches | the constructor |
| `CModuleMr3::SetVar` | matches | a word stored |
| `CModuleMr3::EndRace` | matches | the race's mode checked |
| `_._10CModuleMr3` | matches | the destructor |
| `CModuleMr3::DisplayOn` | matches | the racers given their tiles' slots |
| `CModuleMr3::Attach` | matches (chunk_27b) | the race set up on its stage |

## Second pass

- Built with `-fmove-all-movables` (the Makefile's CFLAGS for the chunk, group A's finding in the techniques): every matched function still matches, and the parked ones it touches come closer. `CModuleMr3::DisplayOn` went from 107 to 75 off.

## Group B follow-up

- `CModuleMenu::Frame` written and parked (27 off): the game's step by the
  stage's state at 0xA90 (4: `InputReleaseAll` and chunk_22's `Scene::KeysInit`,
  then 3; 7: the next entry of two tables by `gGameDemoIndex`, clamped to 0-2;
  6: by the flags at 0xB4 and 0xBC). The stage is read through a local (no reload after the
  store at 4); the clamp is `if (v >= 0) { r = 2; if (v < 3) r = v; }
  else r = 0;`, which gives the original's branches. Left: GCC moves the
  clamped value's store below the two tables' loads.

## Group B follow-up, continued

- `CModuleMenu::Frame` from 27 to 20 off: the clamped index stored to
  `gGameDemoIndex` first and the two tables then read into locals
  (`int b = gDemoTimes[r]; int c = gDemoTracks[r];`) before the store and
  the call, as the original. Left: the two tables' addresses built in the
  other order, and the global loads right after the calls in `$v0` where
  the original uses `$v1`.

## Return types and a large function

- `CModuleMenu::Frame` from 20 to 14 off: chunk_28's `Race::StartDemo` returns an
  `int` (its definition does); declared `void` here, the global load after
  the call used another register. Left: the two tables' addresses built in
  the other order (pointer locals or the reads swapped made it worse) and
  one load after a call.
- `CModuleMr3::Attach` (380 instructions, the race set up on its stage: the
  tiles' ids from the stage's grid, two voice banks, the racers' lights by
  the stage's index, the cameras' fog) is written in full and parked, 354
  off. The calls and their arguments are the original's; the grid is
  `Grid27` (`Peer27`'s 0x30, its index at 0x28 = the peer's 0x58), the
  race's settings `Hold27`. `CModuleKeep::SetLayout` (chunk_25's, variadic,
  returning what its callee returns) is declared `int (Obj27 *, int, int,
  ...)`. Left: the original spills the peer and the stage's index to the
  stack (a frame of 0x68 against 0x60), and adds the ids' constant to the
  first id before the product (`(m_04 + 2) + i * m_08`) where GCC adds it
  to the product (in both orders tried).

## Group 2, wave 2

`__10CModuleMr3`, the object's constructor (178 instructions), matches,
written as a plain function like the destructor: chunk_23's constructor,
the vtable, the member at 0x9C, then the member arrays' constructors as
GCC's own loops (`n = count - 1; do { ctor(p); p++; } while (--n !=
-1);`, a pair of bytes set to -1 for the 12-byte entries at 0x360,
`FrustumInit` for the racers, `HudSprite::HudSprite` for the two 0x4C-byte
parts at 0xC74), then the fields, a `new` built by `ReplayInput::ReplayInput` and a
`new` of two 0x330-byte entries built one by one. `Obj27` got the
fields it stores (the two words at 0x310 became an array).

- Each loop has a counter of its own: with one `i` for the
  constructors' loops and the fields' `for`, the counter took a saved
  register where the original's is in `$v1`.
- chunk_23's constructor declared returning the object (as constructors
  do, chunk_41's note): with `void`, the vtable's address went into `$v0`
  instead of `$v1`.

## Group 2, wave 4

`CModuleMenu::Frame` from 14 to 9 off: the clamped index's store to
`gGameDemoIndex` in a `do { } while (0)` (`tools/sweep.py dowhile`) and
`Race::Start` declared `int` as chunk_29 declares it (its definition in
chunk_28 is `void`; `tools/sweep.py ret`) put the global's load after the
call in `$v1`, as the original. Left: the two tables' addresses built in
the other order. With both in pointer locals (`int *pc = &gDemoTracks[r];
int *pb = &gDemoTimes[r];`) the order is the original's and only the
registers differ (15 off): the clamp's value in `$v1` where the original
has `$a0`, the index in `$a0` for `$v1`. The permuter's best in 15
minutes (`r = *pc;` reusing the index for the loaded value) is 14 off;
the clamp as `if`/`else if` or with `r = 0` at its declaration is far
worse.

## Group 2c, wave 4

`CModuleMenu::Frame`: the first table's address in a pointer local
(`int *pc = &gDemoTracks[r];`, read in the call) gives the two addresses
in the original's order with only registers off (15, 0 runs; 9 with
runs as committed). The clamp's value is in `$a0`, the index in `$v1`
and the first table's word in `$a2` in the original, `$v1`, `$a2` and
`$a1` here. Also tried: the two reads swapped, both tables through
pointers, a byte offset shared by both, the store of the first word
straight from the table. A 15-minute permuter run from the pointer form
found nothing.

## Group 2e, wave 4

`CModuleMr3::DisplayOn` matches (from 75 off). Two changes: the first loop indexes
the arrays (`o->m_BC[i]`, `&o->m_49C[i]`, `o->m_43C[i]`, `i--` in a
do-while) instead of walking three pointers, so the loop pass builds the
pointers itself, as the original's `(o + 0x43C) + i * 4` (written as
pointers, GCC added `i * 4 + 0x43C` to `o`, and a base pointer local only
got the operands of the `addu` the other way round); and the second loop's
virtual call is two calls in an `if`/`else` (`i == 2` or not), so each
branch loads the vtable and the shared call is cross-jumped, which also put
the object in `$s7` and the peer in `$s4` as in the original.

## Group 2f, wave 4

`CModuleMenu::Start` written and parked (46 of 1136 off, every instruction in
place but 6 short runs). It builds ten objects (four with their vtable at
0x34, six on `Cobjet`, two of whose constructors are inlined) only to put
their vtables in a table of `{ char name[0x20]; int value; }` for the
menus' module (chunk_74's `SdfLoad`), deletes them through their
virtual destructors, loads `data\final\Menu_%d.Sdf` (or `EndM_`) by
the language's number, and fills the sounds' and the stage's tables.

- **A table of named entries built in a temporary and copied.** Each
  entry is `memset` whole, its name copied from the data with `lwl`/`lwr`
  and the rest of the name `memset` (GCC's code for `char[0x20] =
  "literal"`), then the value stored; the table is built at 0x188 and
  block-copied to 0x20. The names are data symbols, so each entry is
  written out (`SYM27`: `memset`, `memcpy`, `memset`), in a block-local
  `Syms27 t` assigned to the function's `syms`.
- **The inlined constructors return `this`.** `new` and a constructor in
  an inline returning its argument give the original's two pseudos: the
  pointer in a saved register for the constructor's stores and a spilled
  copy, which the delete tests.
- **A callee's argument count.** `CardSetup` takes three arguments
  (chunk_73); declared with four, the fourth's value went through `$t0`
  into `$a3`. With three, `$a3` is just a free register for the store's
  value.
- **The global re-read instead of a local.** The texture's coordinates
  are stored through `gWorldPage` read at each statement: GCC keeps the
  first load and copies it (`addu $a0, $a1, $zero`) where the original
  does; through a local `Snd27 *s` it took other registers (497 to 118).
- **Function-level arrays declared mid-function.** A local array takes a
  freed temporary's slot only when it's declared after the temporary is
  freed, and keeps it to the end if declared at the function's level: the
  pointers' table (`void *out[15]`) and a 3-word table are declared where
  they're first used, the module's name buffer in a block, so the second
  3-word table lands 16 bytes after the first (0x1C8, 0x1D8), as the
  original's.
- **Tables indexed through pointer locals.** `int *pt = (int *)&t;` keeps
  the table's address in a register (`addiu $a0, $sp, 0x1C8` then
  `addu`), where `t[k]` folds it into the load's offset; in the loop,
  `m = ... - 1` in its own statement keeps the `- 1` out of the base
  (`&u - 4` otherwise).
- **Tables declared small.** The sound tables' four walking pointers,
  the names' destinations and the final copy's destination are built with
  one `la` each (`lui $t3; addiu $t3, $t3`, one register), which GCC
  emits for a global it thinks small: `extern int gWorldPicIds;` used as
  `(&gWorldPicIds)[i]`, `extern int gGameSetups;` as `((Name27
  *)&gGameSetups)[i]` (116 to 77 off). The strings and `gVrmTable` stay
  arrays: their `%hi` goes through another register.
- **One `memset` returning nothing.** With both `memset`s declared
  returning `void *`, the string's `%hi` took `$v1`; with both `void`, the
  values stored after it took `$v0`. With the name's tail cleared through
  `void Clear27(...) asm("memset")` and the whole entry through the
  ordinary `memset`, both are as the original's (77 to 57).
- **A table read through a byte offset.** The original adds the 3-word
  table's address to the scaled index (`addu $v0, $a0, $v0`, the pointer
  first); `pt[k]` gave the operands the other way round, `*(int *)((char
  *)pt + (k << 2))` the original's (56 to 54).
- **The second names loop's destination as a pointer.** `Name27 *dst =
  &table[0][j];` stepped by 16 names in the inner loop gives its register
  (`$a3`) where the array indexed by `[k][j]` took `$a2` (54 to 46).
- **A load kept after a store.** The original stores the module's result
  before it reads `m_9C` for the next statement, where GCC hoisted the
  load; an empty `do { } while (0);` after the store (an empty macro's
  remnant) keeps the order (the permuter, 57 to 56).
- **Still off:** `$s5`/`$s6` swapped for two of the objects; the last
  object's spill stored after the table's first `memset` arguments; the
  language test's pointer in `$a2` (the original's `$a1`); the second
  names loop's counter and its table offset in each other's registers. A permuter run
  at 116 off found nothing in 8500 iterations; one at 57 off found the
  `do`/`while` above.

## Group 2g, wave 4

`CModuleMenu::Start` from 46 off to 38:

- **The first object's priority raised.** `tools/regprio.py` put the
  third object (5 references, live 194) just ahead of the first (5, live
  195), so the third took `$s5`. One more weighted reference for the first
  lifts it between them and below the next value up (683): its
  construction in a `do { } while (0)` (the assignment counts twice) gives
  both objects the original's registers. The cost: the move into `$s5`
  stays before the next call's argument, where the original has it in the
  call's delay slot (2 off). A `do` around the delete's call or the
  object's whole delete, an inline returning the object, a copy for the
  delete and the next `__builtin_new` inside the same `do` all moved
  other values (47 to 1060 off).
- **Still off:** that delay slot; the last object's spill stored after the
  table's first `memset` arguments; the language test's pointer in `$a2`
  (the original's `$a1`; reading `gBootInfo` at each use, or the
  inline's result in a local, changed nothing); the second names loop's
  counter and offset swapped.

## Group 2h, wave 4

`CModuleMenu::Frame` from 9 to 8 off, every instruction in place: both
tables declared 8 bytes long (`extern int D_800C57ECs[2]
__asm__("gDemoTracks");` and the same for `gDemoTimes`, -G8 small data)
build their addresses in the original's order. Left: the scaled index is
in `$v0` where the original shifts it in place in `$v1` (the clamped
index is a global pseudo, so local alloc can't tie the shift to it). A
permuter run on the earlier pointer form (15 off, 6000 iterations) found
nothing.


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `CModuleMr3::Attach`: 354/146 -> 354/130: the table's stores in another
  order (`m_D4` before `m_CC`, `m_DC` after `m_BC`), two in `do { }
  while (0)`s, and `r = 1` after the `Display::SetVSyncHook` call.
- `CModuleMenu::Start`: the one better variant moved the `gTexts` store
  after `VrmTableFill()`; the original stores it before: dropped.
- `CModuleMenu::Frame`: no variant better (8/9).

## Group 2l, wave 4

- `CModuleMenu::Start` (25 aligned): `Lang27`'s pointer is in `$a2` with the
  result, where the original has it in `$a1` (the format's register,
  free until the `sprintf`). Two `sprintf`s per arm give the original's
  registers but not its shared tail (14 aligned, one instruction longer).
  None of these change it:
  - the value in a local;
  - reading `gBootInfo` again;
  - a result local;
  - the test inverted;
  - a macro.

  `tools/sweep.py greedy`'s only find moves `gTexts`'s store across
  `VrmTableFill()`, so it is not kept.
- `CModuleMenu::Frame` (6 aligned): the tables read through pointers, through a
  byte offset or through the global again change nothing. A permuter run's
  best (`v = D_800C57ECs[r];` reused for the argument) is worse by
  `try_func.py` (10 aligned).

## Group 2m, wave 4

`CModuleMenu::Start` (25 aligned): `Lang27()` written out at both `sprintf`s
(the signature's pointer in a local, an `if`/`else` into a local) gives
the same code; as a `?:` the blocks are laid out differently (37 to 41).
`Move27` written out after the first constructor, with or without the
`do { }` around it, is worse (33 to 129).

## Group 2n, wave 4

`CModuleMenu::Frame` (6 aligned). Two ideas, neither kept:
- The scaled index shifted in place (`r <<= 2;`, then the tables read at
  a byte offset) does shift in `r`'s own register, as the original. But
  `r` then has more references than `v` and global alloc gives it `$a0`
  first: `r` and `v` swap, 15 aligned. `r *= 4`, pointer locals in either
  order, the shift inside the `do { }`, no `do { }` and an `unsigned r`
  all give 15 or 16.
- The clamp written on a copy (`r = v; if (r >= 0) { if (r >= 3) r = 2;
  } else r = 0;`) is one pseudo, and its branches come out inverted (12).
  As a ternary, an `if`/`else if` chain or an inline it is 15 to 16.

### Second batch

- `CModuleMr3::Attach` (116 aligned): a closer look at the frame. The original
  spills three values, `r` (0x30), the peer `p` (0x34) and `s` (0x38),
  where GCC spills two (`r`, `s`) and keeps `p` in `$fp`. In the original
  `$fp` holds `&o->m_BC` from the ids' loop on: the ids' loop steps a
  copy of it (`$t2`), and the tiles' loop steps another copy (`$s0`) with
  its own counter in `$s1`. The four constants of the two divisions
  (0x30000, 36, 0xC000, 12) are in saved registers in both builds, and
  `s * 4` is kept in `$s4` across the three `Frustum::Setup` blocks. None
  of these change it:
  - `int *bc = o->m_BC;` before the ids' loop, read as `bc[i]` in both
    loops (116);
  - the five ids stored in the original's order, `m_CC`, `m_D4`, `m_C4`,
    `m_DC`, `m_BC`, without the `do { }`s (122), with or without the
    constant added to `m_04` first.

## Group 2o, wave 4

`CModuleMr3::Attach`: 116 -> 56 aligned (354 -> 317 by position).
- `int *bc = o->m_BC;` read in both loops *and* the tiles' loop counted
  by a variable of its own (`n`): the ids' loop's `i` then lives on
  across the later loops' calls, `bc` gets `$fp` and `p`, `r` and `s`
  are spilled as in the original (the 0x68 frame). With `bc` alone it
  was 116, with separate counters but `i` in the tiles' loop 134.
- Each id's base summed with its constant in a local first, `{ int b =
  g->m_04 + 2; o->m_D4[i] = i * g->m_08 + b; }`, the five stored in the
  original's order (`m_CC` (no constant), `m_D4`, `m_C4`, `m_DC`,
  `m_BC`): fold reassociates `m_04 + 2 + i * m_08` into `(m_04 + i *
  m_08) + 2`, the local keeps the original's `addiu` on `m_04`. 67.
- The fog: the stage's index read from `DisplayTable::GetDisplay` first, then the
  table (`int k = ...->m_30.m_28; int fog = ...->m_51C[k];`), 61; and
  `fog <<= 13; fog /= 360;` shifts in place, 56.
- Left: in the ids' loop the original reads the grid through a copy of
  `g` (`$a1`), so `g` itself (fewer references) is allocated after the
  four division constants (`$s7`); ours keeps `g` in `$s1`. `Grid27 *h
  = g;` is propagated; the loop as an inline taking `&p->m_30` makes the
  copy but gives the loop its own counter (112); `p->m_30.m_04` in the
  loop folds to `p + 0x34` (113).
- `CModuleMenu::Frame` (6): the tables' reads in other orders (`c` first,
  `gGameDemoTime = D_800C57F8s[r]` direct, pointer locals) are 14 to 18;
  `r <<= 2` gives `r` `$a0` and `v` `$v1` (15).

### Second batch

`CModuleMr3::Attach`: 56 -> 19 aligned (317 -> 183 by position). The ids'
loop declares the grid in its body, `Grid27 *h = &p->m_30;`, and reads
it through `h`. `p + 0x30` is then an invariant of the loop; loop.c
hoists it into a new register in the preheader, and CSE's second pass,
which finds `g` holding the same value there, turns it into a copy
(`addu $a1, $s7, $zero`), the original's. `g`, with the loop's
references gone, is allocated after the division constants (`$s7`) and
every register through the tiles' loop is the original's. Left: the
first light's `Frustum::Setup` block, where `run` and `c` are in each
other's registers (`$a3`/`$t0`). `tools/regprio.py --local` gives them
the same priority (5 references over 20 against 7 over 28); declaring
`c` first, reading either through `o` again, the call as an inline
taking both, or `c`'s fields in locals change nothing (or are worse, 51).


## Group 2p

`CModuleMr3::Attach` (19 aligned): the first `Frustum::Setup` block's `run`
and `c` are tied (5 references over 20 against 7 over 28, both 5000 in
`tools/regprio.py --local`), and local alloc takes the lower quantity,
`run`, first. One more reference to `c` does swap them, as predicted:
`__asm__("" : : "r"(c));` after its load gives `c` `$a3` and `run` `$t0`
and the original's 380 instructions, but an `asm` without outputs is
volatile, so sched2 can't move the argument loads across it (11 aligned,
38 by position). Declaring `c` first changes nothing: the lives are
measured after sched1, which orders the two loads by its own priorities.
No plain C found the reference: `c->m_10 * c->m_08`, the area or `c->m_08`
in a local, the last three arguments read through `o->m_C70` again (CSE
merges them), `run->m_10->m_4EC[s]` read before `c`'s load (39), and
`OPAQUE(c)` or `OPAQUE(run)` (83, 18). `tools/sweep.py ret` found
nothing either.

## Group 2q, wave 4

- `CModuleMenu::Frame`: the original shifts the clamped index in place
  (`sll $v1, $v1, 2`) and adds the second table to it in place too. `r *=
  4;` (or `r <<= 2;`) before reading both tables at byte offsets gives
  exactly that shape, but global alloc then puts `r` in `$a0` and the
  clamp's value in `$v1`, the other way round (15 aligned, against the
  committed 6). `r` is global (it crosses the clamp's blocks) with the
  higher priority, so it is allocated first and takes `$a0` over `$v1`;
  the clamp's value written before or after `r`'s declaration, or the
  offsets added either way round, don't change that.
- `CModuleMr3::Attach`: `tools/regprio.py --local` shows the tie exactly: `run`
  5 references over 20 insns and `c` 7 over 28, both 5000, so local alloc
  takes them by quantity number (birth order after sched1) and `run`,
  born first, gets `$a3`. Either a reference more for `c` (24/28) or one
  insn off either life breaks it; the declarations' order and the
  multiply's operands don't move the births.


Group 2r (`CModuleMr3::Attach`, still 19 aligned): more ways to add a
reference to `c` or change a life, none of which moved the tie. Declaring
`c` before `run`, the last argument (or all three) read through
`o->m_C70`, the last read through a copy of `c` (`Cam27 *c2 = c;`, which
CSE removes), `run->m_10->m_530` read through `o->m_378`, and the first
argument through `o->m_C70` all gave 19. Only `c->m_10` in a local was
different (24).

## Group 2s, wave 4

`CModuleMenu::Start` (25 aligned), the `Lang27()` arms. In the original each
inner arm sets the name's address (`addiu $a0, $sp, 0x1C8`) before the
value (the else arm: `$a0`, then `gDefaultLanguage` into `$a2`, then the
format); here the value is loaded first and `$a0` after. With `$a0` set
first and live across the pointer's last use, the pointer can only take
`$a1`, as the original's. Tried, no change: the value in a local in each
arm, `gBootInfo` read at each use (38 aligned), an `if`/`else` setting
a result local. Worse: one `sprintf` with a `?:` format (41), an inline
doing the `sprintf` in both of its arms (`LangName27(name, fmt)`, 39);
the two-`sprintf`s-per-arm form (14 aligned) leaves the first arm's two
paths jumping to the call each with its own `la $a1`, where the original
merges their tails (cross-jumping) as the second arm does.

`CModuleMenu::Frame` (8 off, 6 aligned): the original builds the first table's
address (`gDemoTracks`, the call's argument) first and the second's
(`gDemoTimes`, stored to `gGameDemoTime`) last, so the second's `addu`
takes the scaled index's register (`$v1`, shifted in place); here the
order is the other way round. With the small tables: the reads swapped
is 14 aligned, both through pointers made in that order 18, the first
through a pointer and the second read directly 18.

## Group 2u, wave 4

- `CModuleMenu::Frame` (6 aligned). The scaled index in a block-local `int k
  = r * 4;`, the first table's address made from it first and the second
  added to it (`pc = (int *)((u8 *)D_800C57ECs + k); b = *(int *)((u8
  *)D_800C57F8s + k);`) gives the original's instructions and order (0
  runs out of place, 14 aligned), but local alloc ties `k` to the second
  address (it dies there) and that quantity takes `$a1`, the second
  table's `lui` `$v1`; `r` (global) then follows `k` into `$a1` by
  copy preference and `v` takes `$v1`. In the original `k`, `r` and the
  address are `$v1`, the table's `lui` `$a1`. `r *= 4;` in place of `k`
  (16), the address in a pointer stepped by `k` (13, 3 runs), `k` added
  to a pointer to the second table set before (6): none better.

## Group 2v, wave 4

- `CModuleMenu::Frame` (6 aligned). The clamp's `v` reused for the scaled
  index (`v = r << 2;`, the tables read at that byte offset) is 7: the
  shift then goes from `$v1` into `$a0` (`v`'s register) and the addresses
  move up one register. `r <<= 2` with `r`'s clamp else-arm as `v & 0`, or
  `v = r;` after the store (both to give `v` more references than `r`):
  15, as `r <<= 2` alone.

## Group 3ag (permuter)

`CModuleMenu::Frame` (6 aligned): 30 min (`-j1`), 16.6k iterations, base score
90, best 70: in case 7, `D_800C57ECs[r]` loaded into the outer `v`
before the block, then passed as `c`. By our count that is worse (10
aligned), and so is the same thing written without the block (10). `c`
declared before `b` is 14.

## Group 3ai: the cut at CModuleMr3::Attach

A flag re-sweep of the parked functions (each with `-mno-split-addresses`,
the gcse and CSE flags and `-fmove-all-movables` toggled) found
`CModuleMr3::Attach` (19 aligned) matching as it was with unsplit addresses: the
original loads `&gFrustum` as one `la`, where split addresses schedule
the `lui` apart from its `addiu`. On the whole chunk the flag changes one
matched function, `CModuleMenu::Destroy`, whose `%lo(gEndCineMessage)` sits in a
`jal`'s delay slot (split addresses). So the two come from code built
differently, and chunk_27 is cut at `CModuleMr3::Attach` into chunk_27b
(`-mno-split-addresses -fmove-all-movables`), as chunk_54 was for
`EnvMap::SetMatrix`. The functions between `CModuleMenu::Destroy` and `CModuleMr3::Attach`
build the same either way, so the cut could lie anywhere in that range; it
sits at the function that needs it. The chunk's types moved to
`include/langimg/chunk27.h`, shared by both files.

## Group 1al

`CModuleMenu::Start` (25 aligned) and chunk_28's `RaceSlots::Load` (7) are
partial twins by opcodes (0.48, runs of 60, 57, 49 and 47): the class
table, each entry a `memset`, the name's byte copy and the vtable. Both
builds get every shared run right; the remaining differences of each are
in code the other doesn't have (here the last object's spill, the
language test's `$a1`, the names loop; there the variables' block), so
the twin has nothing to lend. Nothing changed.

## Group 3ak (long permuter run, `-j4`, 90 min)

`func_80048494` (6 aligned, unchanged): 130k iterations with weights
favouring natural rewrites (chunk_40's write-up), base score 90, best 70:
the state's `D_800C57ECs[r]` loaded into the dead `v` before the block
that stores `D_800C57F8s[r]`. It scores lower but is 10 aligned (try_func),
written plainly or as found; the two loads swapped in the block are 14.

## Group D6

`func_80048494` (`CModuleMenu::Frame`, 6 aligned, unchanged). The
original computes `gDemoTracks[r]`'s address first, keeping the shift
live (`sll $v1, $v1, 2`, `la $v0` and the sum in `$v0`), then
`gDemoTimes[r]`'s, the shift dying in that sum (`$v1`). It then loads
`b` and `c`. Ours computes them in source order, `F8` first. Reading
`c = D_800C57ECs[r];` before `b = D_800C57F8s[r];` (as declarations or
statements) gives exactly that shape and the loads' registers. But `r`
then lands in `$a1` where the original has `$v1`, from its three sets
on (14 aligned). `F8`'s `la` takes `$v1` before the shift does, so the
shift and `r` share `$a1`. In the original the shift ranks above
`F8`'s `la`. Not it, with `c` first: `r <<= 2` or `r *= 4` with byte
offsets (16), the offset in `v` (8), the call or `b`'s read in a `do {
} while (0)` (7).

## Group X1: today's techniques, swept over the parked functions

A script applied each of the day's transformations (a macro's or a sweep's `do { } while (0)` as a plain block or dropped, struct-order stores, chained assignments split or joined, a global read as a one-element table or through a one-field struct alias, each local's type) one at a time to every parked function, then greedily combined the ones that helped. Here:

`CModuleMenu::Start`: 25 to 23 aligned with the `do` around the first animation's constructor dropped (it had helped, 46 to 38 off, when the function was further off). Left: the stack array's address set after the `$s3` spill, `Lang27`'s two globals in `$a2` for `$a1`, two loop counters swapped.

## Group D6b

- `CModuleMenu::Frame` (`func_80048494`): 6 to 1 aligned. `c` is read
  first, as group D6 found, and `gDemoTracks` is read through the
  header's array (split: `lui`/`addiu` as two insns) rather than the
  small alias. `gDemoTimes` keeps its alias (one `la`). Every register
  is now the original's, `r` in `$v1` included (with one `la` for
  `gDemoTracks` it took `$a1`).
  Left: `gDemoTracks`'s `lui`/`addiu` come before the index's `sll`.
  The `do { } while (0)` around the store to `gGameDemoIndex` is the cause.
  Its `NOTE_INSN_LOOP_END` lands on the next insn, the `%hi`, and that
  insn becomes a scheduling barrier: the `-dR` dump shows the `sll`
  with a true dependence on it. The original has the `sll` there.
  Without the `do`, the address moves above the store (2 aligned).
  Things that keep the `sll` first (the offset in a local, `r <<= 2`
  with byte offsets, either table read first) put `r` in `$a1` again
  (6 to 16). Expand always emits the `%hi` before the index, whatever
  the form: `r[T]`, `*(T + r)`, `r * 4 + (int)T`.
- Both tables small (the old form) with `c` first: 14. Both split: 15.
  `F8` split and `EC` small: 15.

## Group D10

`CModuleMenu::Frame` stays at 1 aligned. I tried #923's small alias for
`gDemoTracks`, with and without the `do`, and both tables small or split
in every combination: 2 to 14 aligned, never better. What I found:
- **The index can be expanded first.** `*(int *)((r << 2) + (char
  *)gDemoTracks)` emits the `sll` before the `%hi` (fold keeps the
  shift as the first operand). The `do`'s barrier is then the `sll`, and
  the order of every insn is the original's. But the registers flip (14
  aligned): the index gets `$a1` and `gDemoTimes`'s `la` gets `$v1`.
  `tools/localalloc_trace.py` shows why:
  - The index's quantity (it is tied to `gDemoTimes`'s sum, 5 refs)
    lives over `[10,20)` when the `%hi` and `%lo` come first, with the
    same priority as the `la` (2 refs over 2). It wins the tie as the
    lower quantity and gets `$v1`.
  - Born first, at 6, its life is 14 long, so the `la` goes first.
  So the original's local alloc saw the `%hi`/`%lo` before the `sll`,
  and something after it, in sched2, put the `sll` back on top. The
  same flip happens with `int k = r << 2;` and with the alias.
- **Without the `do`** (2 aligned), the registers are all the
  original's. In sched2, at T-16, the store to `gGameDemoIndex` and the
  `%lo` are both ready with priority 1, and the store wins on the hazard
  rule, so the address ends above the store. A one-insn `la` (the alias)
  would still lose to the store the same way, and it changes local
  alloc (9 aligned).
- The `do` around the whole clamp, or an empty `do` before or after the
  store: 1 to 2 aligned.

## Group D9b

`CModuleMenu::Start` stays at 23 aligned (36 off). Tried without a change:

- `Lang27` written as a ternary, through a result variable, with nested
  `if`s, through `int *`, with the global read at each use, and taking the
  pointer as an argument. All give the same code: `s` keeps `$a2` (global
  alloc's preference from `lw $a2, 4(s)`, the result copied to `$a2`),
  where the original has `s` in `$a1`.
- The track-setup loop's counters (`k` in `$a2`, the `m_04[k]` giv in
  `$a1`, the original the other way round): `k` set before `dst`, in the
  `for`'s init with `dst`, `dst` stepped by the `for`, and `k` declared in
  the loop's block. Each is worse (32) or unchanged.

## Group D12

`CModuleMenu::Frame` stays at 1 aligned. Its constraints, read from
sched.c, the `-dS` dumps and `tools/localalloc_trace.py`:
- **sched2 needs the `sll` first in its input.** With the `sll` in its
  register (`sll $v1, $v1, 2`), `gDemoTracks`'s `%lo`, and then its
  `%hi`, become ready in the same cycle as the `sll`, when
  `gDemoTracks`'s sum is placed. `gDemoTimes`'s sum writes `$v1`, which
  the first sum reads, so it is always placed first. All three have
  priority 1 and no unit, and the class rule sees cost 1 for each, so
  the later luid is placed lower. For the `sll` to end up above them, it
  must already be above them in sched1's output. That is also what local
  alloc sees.
- **Then local alloc gives `$v1` to the `la`.** The `sll` written first
  (`(r << 2) + (char *)gDemoTracks`, no `do`) gives sched1 `sll`, `%hi`,
  `%lo`, the first sum, the `la`, the second sum, `c`'s load, `b`'s load.
  The index's quantity (5 references) lives [6,20): 2*5/14. That is
  under the `la`'s 2*2/2, so the `la` is taken first and gets `$v1`.
  For the original's registers, the index needs 7 references, or the
  `la`'s life must be at least 4 halves. The `la` must also stay after
  the first sum, or sched2 places it above that sum.
- **Nothing can sit between the `la` and its sum.** The only candidate
  is `c`'s load. sched1 raises every set of a once-set pseudo to the top
  priority when it becomes ready, so `gDemoTimes`'s sum and `c`'s load
  tie, and the load wins on the hazard rule and goes under the sum. The
  load is ready in time because `c`'s copy to `$a0` is placed right after
  `b`'s store, which wins the cycle before on the hazard rule.
- Tried, none better than 1: the `la` taken into a pointer before the
  store or after `c` (`int *pb = D_800C57F8s;`, 5 to 14); `b` read first
  (6 or more); both tables split or small, in the `T[r]` and the
  shift-first forms, with and without the `do` (32 combinations, 1 to
  18, the 1 being the current form); a `do` around the reads, around `b`'s read, the store to
  `gGameDemoTime` or the call (15 to 18).

## Group D15

`CModuleMenu::Frame` matches (1 aligned off). Group D12's reading said the
scaled index needed 7 references to outrank `gDemoTimes`'s `la` for
`$v1` with the shift written first. The shift in its own variable inside
two nested `do { } while (0)`s (`do { do { k = r << 2; } while (0); }
while (0);`, then `*(int *)(k + (char *)gDemoTracks)` and the same for
`D_800C57F8s`) weighs its set by two loop levels more (1 to 3), and the
store to `gGameDemoIndex` no longer needs its own `do`: with the shift first
in the source, it is first in sched1 too. A sweep of the `do` depths
around the store, the shift and each read (135 variants) found four
matches, all with the shift two levels deep; one level is not enough,
nor the plain `gDemoTimes` (15 aligned) or plain braces (14).

## Group D17

`CModuleMenu::Start`: 23 to 4 aligned (36 to 15 off by position), with
register pins (group D18's technique):

- `Lang27`'s pointer pinned to `$a1`, `register Sig27 *s asm("$5") =
  gBootInfo;` (the inline's own local, so the pin survives the
  inlining; a pinned parameter wouldn't). Global alloc's copy preference
  from `lw $a2, 4(s)` had given it `$a2`. 23 to 13.
- The track loop (`k` over the eleven tracks): its offset into
  `gTrackList->m_04` written as a variable stepped by
  `sizeof(Ent27)` and added as `off + (u32)gTrackList->m_04` (the
  original's `addu $v1, $a2, $v1` operand order; `(char *)` or the
  other order give `addu $v1, $v1, $a2`), `k`, `dst` and `off` set in
  that order before a `for (; k < 11; k++)`, and `k` pinned to `$a1`.
  Without the pin local alloc rotates the three registers; with the
  plain `m_04[k]` the giv took `$a1` and `k` `$a2`. 13 to 8.
- The two loads around `VrmTableFill()` (`gTexts = *(int
  *)o->m_9C;` and the `o->m_B4` test after the call) pinned to the
  original's `$v0` and `$v1`; local alloc swapped them. Either pin alone
  is 6. 8 to 4.

Left: the stack array's address (`addiu $s0, $sp, 0x188`) and the
memset's arguments set before `$s3`'s spill store (the original spills
first), and in each `Lang27` fallback the name's address set after
`gDefaultLanguage`'s `lui`/`lw`: the original sets it first, reorg copies it
into the `bne`'s slot and branches past it. Tried there: the fallback
pinned to `$a2` or read through a volatile cast, the name through a
local (plain or pinned to `$a0`): no change or worse (12). Font::Draw's
rotation (chunk_55) takes pins too, but every pinned variable changes
the scheduling around it: four pins gave 20 to 15 aligned there, not
committed.


## Group D20

`CModuleMenu::Start`: 4 to 2 aligned (15 to 7 off by position).

- **The `Lang27` fallbacks.** In the original each arm of `if (o->m_B4)`
  tests the language's signature and calls `sprintf` in both of its own
  arms: the name's address is set first in each (the fallback's block
  is `addiu $a0` then `gDefaultLanguage`'s load), the inner arms' tails merge
  from the format's address on, and the first outer arm's merged tail
  jumps to the second's call. Through the inline returning the number,
  the call's arguments are set at the inner `if`'s join, so the
  fallback's load comes first. Written as a macro with a `sprintf` in
  each arm (`LangPrint27`; an inline taking the format makes CSE keep the
  format in `$a3`), cross-jumping first merged all three jumps with the
  second outer arm's call: jump threading had already sent the first
  arm's jumps past the outer `if`, and jump.c tries the code before a
  jump's target before the other jumps to it (3 aligned). With
  `SdfLoad` written in both outer arms as well, nothing but code follows
  the inner `if`, its first arm merges with its fallback, and the two
  outer arms merge from the call on: the original's layout. The pin on
  `s` is no longer needed (with it, 7), nor the `do { } while (0)` after
  the load.
- **Left: `c5`'s store to its stack slot.** The original stores it
  (`sw $s3, 0x308($sp)`) first after `__6Cobjet`, before the stack
  array's address and the `memset`'s arguments, with the vtable's store
  in the call's delay slot. Ours stores it after them: the spilled
  pseudo's slot is a plain `mem` with no alias information, so sched2
  gives it an output dependence on the vtable's store (`mem/s` at
  `$s3 + 0x50`) and schedules it just above. Without that dependence its
  priority would be the lowest and it would go first, which is what a
  variable living in memory from the start would get (`MEM_SCALAR_P` at
  a fixed address against a struct field at a varying one,
  `fixed_scalar_and_varying_struct_p`). `c4`'s store (`$s1`) is placed
  as ours in the original, so only `c5` would be in memory. Tried: `c5`
  set through a plain pointer before or after the vtable's store (81
  aligned), `volatile` (245), a one-element array (2, arrays are
  in-struct), its address taken (117 and worse, more instructions), a
  `do { } while (0)` around or after the assignment (7, 31). A greedy
  sweep (two rounds) found nothing.

## Group D20b

`CModuleMenu::Start`: still 2 aligned. The note above blamed `c5`'s output
dependence on the vtable's store; sched2's dump (`-dR`, which with this
cc1plus also prints the ready lists) shows otherwise. sched1 already puts
`c5 = p` first after `__6Cobjet`, where the original's store is. sched2
(the old backward `sched.c`) gives every insn of that block priority 1,
and on equal priority `schedule_select` takes the insn with the "greater
potential hazard": a store on the memory unit while memory insns remain
in the block. The spill store is picked as soon as it is ready, just
after the vtable's store, and so lands right above it. That is the same
choice that puts `an1`'s and `c4`'s spill stores right above their vtable
stores in both builds. Without the dependence it would be ready one step
earlier, tie with the vtable's store (the first of equal hazard wins, the
vtable's), and be picked on the next step all the same. So the original's
store was not ready until the end of that block, or had a lower priority
than the memset's arguments. Tried:

- `c5 = p` before the vtable's store, with a `DELAY_SLOT_BARRIER()` or a
  `do { } while (0)` between them: `c5`'s store and the block come out as
  the original's, but `an1`'s and `c4`'s moves (ready from the start of
  the backward pass) sink down to the barrier (3 to 4 aligned, 48 to 53
  off).
- A `new` of a struct with an inline constructor (3 aligned), `(void)&c5`
  (`c5` stays in `$s3`, 79), `c5` from the constructor's return (111).

## Group D24

`CModuleMenu::Start` (2 aligned, unchanged).

- chunk_27 doesn't include `match.h`. Without the include this g++
  takes `DELAY_SLOT_BARRIER()` as an implicit declaration and emits
  `jal DELAY_SLOT_BARRIER` (only a warning). Check the include before
  reading a barrier's result.
- With the include, `c5 = p; DELAY_SLOT_BARRIER(); p->m_vtable = ...`
  puts `c5`'s store and the memset's block in the original's order.
  But sched1 then sinks `an1`'s and `c4`'s copies down to the barrier,
  because a volatile asm depends on every insn before it. That is 7
  aligned, 1136 built (group D20b's 3-4). A barrier after `c4`'s or
  `an1`'s statement as well, or after all nine, makes it worse: 8 to 37.
- `OPAQUE(c5)` after the copy, or `OPAQUE(p)` before it, with the
  vtable stored through either: 111 aligned, 1133 built.

## Group D24b (tries, nothing kept)

`CModuleMenu::Start` (2 aligned). With `match.h` included and `c5 = p;
DELAY_SLOT_BARRIER();` before `c5`'s vtable store (3 aligned here), the
copies of `an1` and `c4` sink across every call down to the first
barrier after them, so their spill stores leave their own blocks:

- the same copy-then-barrier inside `an1`'s and `c4`'s constructors
  (`an1 = p; DELAY_SLOT_BARRIER(); p->m_vtable = ...`): every spill
  store in its block, but before the next `new`'s argument and the
  vtable's address where the original's is after them, and `s5`/`s6`
  swapped (13 aligned; only `an1`'s, 13; only `c4`'s, 3);
- a second barrier right after `c4`'s statement: `an1`'s and `c4`'s
  stores sink to it (8);
- `an1` and `c4` constructed in place, no copies: 119.

## Group X4: the workarounds removed, one at a time

A script removed each `do { } while (0)`, register pin and `OPAQUE`/`DELAY_SLOT_BARRIER`/`CLOBBER_REG` from every parked function, one at a time, then every subset of a function's `do`s (six or fewer) and a greedy combination, measured with `tools/try_func.py --aligned`. Removals that leave the count where it was are dropped too: the plainer code is closer to the original's. Results here:

`CModuleMenu::Start`: still 2 aligned without the pins on the two loads around `VrmTableFill` (`$v0`, `$v1`). Since group D20, local alloc gives them those registers by itself. The `Lang27` pin is still needed.

## Group D27 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged). sched2's `-dR` trace (with
sched.c's source): at the step after the vtable store, the ready list
holds the vtable's `lui`/`addiu`, the `memset`'s three arguments and
`c5`'s spill store, all priority 1. `rank_for_schedule` sorts the spill
last (an output dependence on the vtable store just scheduled, class
2), but `schedule_select` then takes the first insn of the priority
group with the largest `potential_hazard`, and only the store is on the
memory unit (its cost scales with the memory insns of the whole block,
which runs from the function's start across every call). So the store
is placed as soon as it is ready, whatever its rank; for the original's
order it must not be ready until the arguments are placed (an insn among
them depending on it) or they must have a higher priority (a load of
latency 2 behind them). Neither comes from the source as it is. Tried:
the vtable for the tenth symbol taken from `gCobjetEnvMapVtable` itself (172),
`EnvMap27` written out with `c5` set from the `new` before or after the
constructor (79; 2), and the declaration order of `c0`-`c5`, `an*`
and `dbg` (eleven orders, 2 to 18: the spill slots and saved registers
move, never the store).

## Group D30 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged). Group D28c's reading (a
variable's set gets a later luid when it is declared after the first
call, and a pseudo crossing calls has no anti-dependence on the call
before it) tried on `c5`, `c4` and `an1`: `c5` declared at its
assignment, or (with no initializer) at the function's top, after
`CModuleMenu::CheckRaceReturn`, after `c0`'s or after `c3`'s statement: all 2;
`an1` declared at its assignment 16; `an1`, `c4` and `c5` there 13.
The luid can't decide this one: in sched2's trace (block 2, `T-124`)
the spill store (insn 296) is the only memory-unit insn of its priority
group, and `schedule_select` takes the largest potential hazard before
the rank (and so the luid) matters. Its consumers are only the vtable's
store (the output dependence) and the `memset` call. Every insn between
the call to `__6Cobjet` and the `memset` depends on that call alone
(anti or true), so all have priority 1 and none depends on the store.
For the original's order the `addiu $s0`, an argument move or the
vtable's address would have to depend on the store, or the store be in
an earlier sched block; no source form found gives either. The
original's `0x304`/`0x308` slots are read only by the `DEL27`s' null
tests; the vtables come from `$s1`/`$s3` (the inlines' pointers), as in
ours.

## Group D40 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged). `EnvMap27` written out with
`c5 = p;` and a `do { } while (0)` before the vtable's store (the loop
note's barrier, as group D20b's): 4 aligned, `an1`'s spill store again
leaving its block (its copy, raised in sched1, sinks past the calls to
the barrier). Holding it: a `do` after or before `an1`'s or `c4`'s
statement, or both, 6-14; `an1`/`c4` initialised at the declaration (to
lose the raise) changes nothing (the dead set is deleted first);
`OPAQUE(an1)` after its set (120 aligned, the copy reloaded around the
asm).

## Group D42 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged): the permuter on the parked C
(base score 65), 30 minutes at `-j4`, 32,000 iterations, found nothing better
(only ties with the base).

## Group D51 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged). `c5 = p;` with a barrier
before the vtable's store (`DELAY_SLOT_BARRIER()`, 3 aligned, or a `do
{ } while (0)`, 4), and `an1`'s and `c4`'s constructors written out with
their copies (`an1 = p;`, `c4 = p;`) in every place among their stores,
each with no barrier, a `DELAY_SLOT_BARRIER()` or a `do` after the copy
(1,200 scripted combinations): nothing under 3, and every combination
with `an1` or `c4` written out 13 or more. Set twice instead (`an1 =
(Anim27 *)__builtin_new(0x9C); an1 = Move27(an1);`, or the same for
`c4`, so the copy isn't a birth): the inline's copy goes and 1130-1133
are built (86-120 aligned). `SYM27` as a `do { } while (0)` macro: 1149
built; `DEL27` in one: unchanged.

## Group D54 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged): the permuter for 45 minutes
at `-j8` (63,000 iterations) from the parked C, its own randomization
over the whole function plus a `PERM_GENERAL` over `c5`'s statement
(`EnvMap27` as it is, written out with `c5 = p;` in each of the three
places, or `c5` set from the `new` and `EnvMap27(c5)` called on it):
base score 65, nothing lower (13,000 ties, a few at 70). The spill
store's place (group D27) is out of the permuter's reach as it is out
of the source's.

## Group D67 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged). I read the `-dS`/`-dR` dumps
with `-fsched-verbose=5` and egcs 1.1.2's `sched.c`, since chunk_27 is
built with 2.91.66.
- **sched1 already has the original's order.** `c5 = p` (insn 296), like
  `an1`'s and `c4`'s copies (148, 271), has no dependent in the block.
  It sits in the initial ready list, and `adjust_priority` only raises
  insns that become ready later, so it stays at priority 1. It loses
  every tie until `__6Cobjet`'s call (292) becomes ready at `T-128`. It
  then wins that tie on its later luid and lands right after the call.
- **sched2 moves it.** At `T-124` the spill store is ready together with
  the `memset` arguments, the vtable's `high`/`lo_sum` and `$s0`'s
  `addiu`, all at priority 1. `schedule_select` takes the store
  (`insn 296 has a greater potential hazard`). Its hazard can't drop to
  0: `potential_hazard` multiplies by `unit_n_insns[unit] - 1`, and that
  count is set once per block (`prepare_unit`) and never decremented.
  None of the other insns can get a higher priority (they hang off the
  call alone, at latency 1) or depend on the store.
- So the store can only go first if a block boundary falls between the
  call and the arguments. A plain label `l27:` after `c5 = p;` is
  deleted before sched1 (no uses). So is a label whose only use is
  `(void)&&l27;` (folded away as a tree) or a dead `asm` taking
  `&&l27`, which is deleted with its use. Kept alive by a volatile
  `asm("" : : "i"(&&l27))` at the function's top, the label splits the
  block, but CSE and the allocation change across it: 229 aligned,
  1133 built.

## Group D83 (read only)

`CModuleMenu::Start` (2 aligned, unchanged). #1163's `OPAQUE` lever
doesn't reach it: the non-volatile asm is deleted by flow before reload,
so it is gone by sched2, where `c5`'s spill store is placed (D27). An
asm that survives to sched2 is a volatile one, which sinks `an1`'s and
`c4`'s copies in sched1 (D24).

## Group D98 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged).

- **A real block boundary gives the original's order.** I wrote `c5 =
  p;` before the vtable's store with a label between them, kept alive by
  a static initializer (`static void *keep27 = &&l27;`), so there is no
  asm and no barrier. sched2 then puts `c5`'s spill store first after
  `__6Cobjet` and the vtable's store in `memset`'s delay slot, as in the
  original, and `an1`'s and `c4`'s copies stay where they are. But the
  label goes on `forced_labels`, and flow treats a forced label as
  reachable from every block. Every variable is then live everywhere
  (live lengths about 700), and the allocation moves (187-261 aligned,
  1146-1148 built).
- CSE also stops at the label, so after it `c5` is no longer known to
  equal `p`. Writing the later uses through `p` by hand fixes that part,
  but not the liveness.
- A label kept by a jump has the same CSE cut and leaves a branch. A
  branch that the compiler deletes only after sched2 would need dead
  code, so I didn't try it.
- Plain forms (#1199's lead): `an1`, `c4` or `c5` built without their
  inlines read 79-106 aligned (1133 built). The track loop's `k` unpinned
  reads 16.

## Group D104 (tries, nothing kept)

`CModuleMenu::Start` (2 aligned, unchanged). The original's asm around
`c5`'s store read again, against the sched2 dump:

- In sched2, every insn between `__6Cobjet`'s call (292) and the
  `memset` depends on that call: `$s0`'s `addiu` (308) and the spill
  store (296) through true dependences, and the argument moves and the
  vtable's `lui`/`addiu` through anti dependences. All have priority 1.
  The store also depends on `addu $s3, $v0` (284), which can only raise
  its priority. So the store can't rank below the arguments, and as the
  only memory-unit insn it is taken as soon as it is ready (D20b, D27).
  For it to come first, an argument would need a latency-2 predecessor
  (a load, which the original doesn't have there) or a block boundary.
- The original has no branch target between `0x1A8` and the DEL27
  tests (the disassembly's labels), so a boundary would have to be a
  label with no jumps to it at sched2. Unused labels are deleted before
  sched1 (D67), and a label kept by `&&` goes on `forced_labels` (D98).
  `find_basic_blocks` starts no block after a call outside EH regions
  (`-fno-exceptions`). No source form found gives one. `c5` as an
  array element or struct member would be a memory store instead of a
  spill. It then has an output dependence on the vtable's store, the same
  as the spill, and lands in the same place.
- The permuter for 60 minutes at `-j8`, with a `PERM_RANDOMIZE` over
  the ten constructors (`an0` to `c5`) and a `PERM_GENERAL` over the
  first symbol's clear (`memset`, the `void` alias, or `memset(&t, ...)`),
  plus D54's `PERM_GENERAL` over `c5`'s statement: 134,000 iterations,
  base score 65, nothing lower (20,000 ties, two at 70).

## Group D105: what the original wrote (still 2 aligned)

`CModuleMenu::Start` (2 aligned, unchanged), with the reason found.
- **The class table is an initializer.** Written as the original most
  likely had it, `SdfClass syms[10] = {{"CanimVertex",
  (int)an0->m_vtable}, ..., {"CobjetEnvMap", (int)c5->m_vtable}};` (no
  `Syms27`, no `t`, `syms` passed to `SdfLoad`), it builds all 1136
  instructions as the original's, `c5`'s spill store included; only the
  ten names' relocations differ (our own literals, at the same offsets
  from each other as `D_800C59BC` to `D_800C5A40`). GCC builds the
  initializer in a temporary and copies it into `syms` itself (the
  elements read memory through pointers, and `syms`'s address is taken),
  which is the copy the macros write out as `syms = t`.
- **What the initializer adds is a clobber.** Its RTL is the macros'
  insn for insn, plus `(clobber (mem:BLK temp))` before the first
  element's `memset` (`store_constructor`: an array with every element
  given isn't cleared, so its old value is declared dead). In sched2 that
  clobber is a memory write after `c5`'s spill store and the vtable's
  store, which is what puts the spill store first.
- **Matching without the literals needs a workaround.** `__asm__("" :
  "=m"(t));` right after `Syms27 t;` stands in for the clobber: the full
  build matches (`make`, both OK). Not merged (an asm with no code, only
  there for the scheduler). The literal form needs the strings in the
  chunk's own data, and langimg's `.data` is still one disassembled
  block (docs/matching_techniques.md, "Data"). No literal-free form gives
  the clobber: the names can't be initialized from the `.data` strings
  (a `char[]` takes only a literal), a `struct` initializer is cleared
  whole instead (C++'s field count), and an inline returning `SdfClass`
  by value for each element builds 1328 (a copy each).
- So the function is done once chunk_27's literals can be its own data
  (its strings `D_800C5994` to `D_800C5A68` are consecutive, in source
  order).

## Group D106: CModuleMenu::Start matches

`CModuleMenu::Start` matches (the chunk's last function, and the game's).
- **The chunk owns its literals.** langimg's game code was built with
  `-fwritable-strings`: its strings are `.data` (even "Cobjet" through
  `lui`/`addiu`), and identical literals in one file aren't merged (`"%d"`
  twice at 0x800C92C0). chunk_27 now has that flag (Makefile), and
  `config/langimg.yaml` has a `.data` subsegment for it at 0x800C5994
  (0xB41A4), between the disassembled `sdata` and a new `sdata_b` (from
  0x800C5A80). Its `.data` is exactly the fourteen strings from
  `D_800C5994` to `D_800C5A68`, in source order: the card's two names,
  the ten class names and the two SDF formats. The word tables from
  `gWorldPicIds` stay disassembled. No other chunk_27 function has
  literals.
- **The class table is D105's initializer**, `SdfClass syms[10] =
  {{"CanimVertex", (int)an0->m_vtable}, ...}`, passed to `SdfLoad`
  (`Syms27`, `SYM27` and the string externs are gone).
- **Each SDF format is one object read twice.** With the literal written
  in `LangPrint27`'s two `sprintf`s, writable strings give two copies.
  A `const char *` local is hoisted above the `if` (the address set
  once), and an inline function taking the format changes the branches.
  A block-scope `static char fmt[] = "data\\final\\Menu_%d.Sdf";` in each
  arm is emitted where it's declared, after the class names, and
  matches.
