# The game's chunk_32: a race's sequence of steps, its bikes' paths and its display (#33)

The race of chunk_38 (`Own32`) and its run's bikes (0x568 bytes):
- a bike moved along its path (`m_55C`, points of 32 bytes): to the
  next point when, with the y's cleared, `VecDotFix` of the two
  differences (`VecSubTo`, from the bike's body's position at 0x64)
  is positive and `VecLengthSq` of the second at most 0x10000000; then
  the point's position and its 8 bytes at 0x0C copied to the bike;
  the furthest point reached kept at 0x544 and passed on (the run's
  0x1DF0 set from the point's shorts, `SfxPlay`);
- a bike's call to `CobjetMotoHumain::PlaceAt` by its body's values at 0x529, 0x52A
  and 0x530;
- a bike's count at 0x560 and the run's entry by its byte at 0x44
  (+5000) updated when a value passed in drops under 0x100 (and back
  over 0xF00 to rearm), while the run's body at 0x10 has 5 at 0x52C; the
  player's sprite's part 2 set.

The race's sequence of steps (`Seq32`, at 0x494): steps of 20 bytes, a
kind from 0 to 10, a count, a bike and a body. One set, the current one
returned, ended (kinds 3 and 4 give the bike the step's body, kind 5 sets
the race's 0x382), the next startable one started (`Mr3Script::Start`), and
the current one tested for its end by kind (a time, two calls to
`HudList::HasId`, a node of the race's list at 0x6C, ...).

Then the display: a player's sprite (chunk_56's `HudLayoutList::Find`) and its
parts (`CModuleMr3::DrawViewText`: the cameras whose value at 0x5A is the player's,
the sprite's flags at 0x0C, chunk_33's calls), the text
drawn for the run's mode 3, four binary digits of `D_800D5FD8`, the
image for 0x304.

One file, `src/langimg/chunk_32.cpp`, 0x800514F4-0x800536F4.

19 functions: all 19 match (`CModuleMr3::DrawBikes` since group D41).

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gCheatBitsCounter` and `D_800CB374`.

## Notes

- **The result set after the early return.** `RaceEntry::PassCheckpoint` returns 0
  at once without a path (`j` to the end, 0 in the delay slot) and
  otherwise keeps its result in `$s5`, set to 0 in the delay slot of the
  branch into the body: `int r; if (!p) return 0; r = 0;`. With `int r =
  0;` GCC knew `r` was 0 on every early exit and returned the constant.
  Its later tests are nested `if (ok) { ... }` (chunk_20's note).
- **A vector copied field by field.** The same function copies a vector
  into the bike with its first word at the field's offset and the other
  two through the field's address (`addiu $v0, $s3, 0x548`): an inline
  function storing `d->x`, `d->y`, `d->z` gave it; the struct's
  assignment copied three words through `$t1`-`$t3`.
- **The callee's fourth argument.** `CModuleMr3::PlayerHudLayout` keeps its index in
  `$a3` from the start: chunk_56's `HudLayoutList::Find` takes four arguments,
  the index the fourth.
- **A loop entered at its test: `goto`.** `Mr3Script::Start` jumps to its
  test first, steps the index before it, and loops back from the bottom
  while nothing's started: `goto test; next: i++; test: if (i < n) {
  ...; if (!r) goto next; }`. `for`, `while`, `for (...; i < n && !r;
  ...)` and `while (!r && i < n)` copied the test before the loop.
- **A case falling into the next.** In its `switch`, kinds 1 and 8 to 10
  set the result and fall into kind 0's test of the time; with a `break`
  the cases were laid out differently (150 off).
- **Field copies in order.** Its kind 3 copies the step's bike and body
  from the current step, then the time, then sets the result; 4 of the
  24 orders matched.
- **Flags cleared one by one.** `CModuleMr3::DrawViewText` clears a sprite's flags
  with an `and` per bit (`-2`, `-3`; `-0x201`, `-0x401`, `-0x801`) and
  sets them with one `ori`: the short read into an `int` and `f &= ~1; f
  &= ~2;` gave it. As bitfields GCC merged the clears into one `andi`;
  as a `short`, the last clear went through `sll`/`sra`.
- **The clearing block first.** The same function's test `if (a == 7 &&
  b) set; else clear;` came out with the set first; the original's
  `clear` is first: `if (a != 7 || !b) clear; else set;`.
- **A global's value in a local.** It compares `gSettingsSplitMode` with 1, then
  the player with the same value after a call: `(m = gSettingsSplitMode) == 1`
  and `i == m`. A reused local (the bike's index) made it live across
  the function (227 off).
- **The cameras read through the array.** Its loop over the three
  cameras reads each through `o->m_3B8[k]` (base loaded, then
  `addu $a1, $s0, $v0`); a local pointer to the camera swapped the
  `addu`'s operands.
- **The run's two times read first.** The original loads the run's two
  times at 0x1E14 and 0x1E1C before testing either: `t0 = ...; t1 = ...;
  if (t0 != -1 && t1 == -1 && ...)`.
- **The bike pointer from the run in a local.** `CModuleMr3::DrawViewText` passes
  the run it computed the bike from (`$a0`) to `HudContext::Set`: `r =
  o->m_378; n = o->m_470[i]; b = n >= 0 ? &r->m_2E8[n] : 0;`.
- **Parked.**
  - `Mr3Script::Update` (the current step tested for its end by kind):
    registers, the list's node in `$v1` where the original has `$a0` (6
    off). The list's search is a `goto` loop as above; the permuter's
    match was a `do { } while (0)` around the search and the result.
    Matched with it in wave 2 (below).
  - `CModuleMr3::DrawCheatBits` (four binary digits drawn): GCC steps a pointer
    through the text where the original adds the index to the text's
    address each time (and keeps the address in two registers); the
    last call loads the screen before the font (27 off).
  - `CModuleMr3::DrawText` (a frame's display): the 1-bit test `-(o->m_00 &
    1)` keeps its `negu` only through a local; GCC then loads the image's
    handle before the three stores of the text's mode and colours, the
    original after the colour's (10 off). Matched in wave 3, below.
  - `CModuleMr3::DrawTimeLeft` (the text for the run's mode 3): the screen's field
    read into a local before the call (the permuter's change) fixed most
    of it; the original then loads `gRacePanel` before the font, GCC the
    font first (4 off). Matched in wave 2, below.
- **Still asm.** `CModuleMr3::Draw` (369 instructions; wave 2 found the stack
  switch's form, `SPAD_STACK` in `include/langimg/spadstack.h`) switches the stack
  to the scratchpad around a call (`$sp` saved in `gSpadStackSave`, set to
  0x1F800400) and uses `$fp`; `CModuleMr3::DrawBikes` (402 instructions) is
  marked hand-written by the splitter.

## The functions

| Function | State | Notes |
|---|---|---|
| `RaceEntry::Checkpoints` | matches | a bike moved along its path, the furthest point kept |
| `RaceEntry::PathDone` | matches | whether a bike is at its path's last point |
| `RaceEntry::ReachCheckpoint` | matches | the run's 0x1DF0 set from a point |
| `RaceEntry::PassCheckpoint` | matches | a bike to its next point |
| `RaceEntry::Respawn` | matches | a bike's call by its body's values |
| `RaceEntry::Penalty` | matches | a bike's count and the run's entry updated |
| `Mr3Script::Stop` | matches | the current step ended, none current |
| `Mr3Script::Set` | matches | a step set |
| `Mr3Script::Start` | matches | the next startable step started |
| `Mr3Script::EndStep` | matches | the current step ended |
| `Mr3Script::Update` | matches | the current step tested |
| `Mr3Script::Current` | matches | the current step, or 0 |
| `CModuleMr3::Draw` | matches | the race's draw (a stack switch): one variable for the two blocks' last arguments, the 0x200 set in both arms (group D25c) |
| `CModuleMr3::DrawCheatBits` | matched (wave 4) | four binary digits drawn |
| `CModuleMr3::DrawBikes` | matched (group D41) | the bikes' detail levels by view (compiled, not hand-written) |
| `CModuleMr3::DrawText` | matches | a frame's display (wave 3) |
| `CModuleMr3::DrawTimeLeft` | matches | the text for the run's mode 3 |
| `CModuleMr3::PlayerHudLayout` | matches | a player's sprite |
| `CModuleMr3::DrawViewText` | matches | a player's display |

## Group 2, wave 2

`CModuleMr3::DrawTimeLeft` matches. The last call's font is read through a pointer,
`int *font = &gRaceFont3; Font::Draw(*font, ...)`: through the plain
global GCC scheduled its load before `gRacePanel`'s, the original after.
The permuter found it (`volatile` gives the same order, but is not what
the source would say).

`Mr3Script::Update` matches with the permuter's `do { } while (0)`, taken
this time: around the node's test and `found = 1;` inside the `goto`
search loop. It weighs the node's uses as a loop's, which puts the node
in `$a0` as in the original. Commented as a workaround at the use.

`CModuleMr3::DrawCheatBits` from 27 to 23 off: the font read through an unsized
alias (`extern int D_800CC07C_a[] __asm__("D_800CC07C");`), so GCC splits
its address and loads it after the screen's as the original. Left: the
loop, which the original runs without strength reduction (the index kept
and added to the text's address, through two copies of the address, at
each store). A `goto` loop with the flags read into a local first had
the shape closer but the text's address in a saved register (53 off).

## Group 2, wave 3

`CModuleMr3::DrawText` matches: the font read into a local between the colour's
stores, through an unsized alias (`extern int D_800CC084_a[]
__asm__("D_800CC084");`, `f = D_800CC084_a[0];` after `gSpriteRed`'s
store, passed as `f`). Read into a local through the plain global, the
load stayed between the stores but its `lui` didn't split from it (6
off); read in the call, GCC scheduled it before all three stores.

`CModuleMr3::DrawCheatBits` is still parked, 24 off, but the C now does what the
original does: the digit is set to `'0'` once, before the loop
(`addiu $a1, $zero, 0x30` before the loop's label, only the `'1'`
inside), so once a bit is set every later digit is a 1 too. The wave 2
C reset it each time. The index's adds are still the other way round
(`base + i` for the original's `i + base`, and which copy of the
address each store uses); `*(i + d)`, the array through an alias, the
two stores through either copy and a `for` with `d[i + 1]` were no
closer.

## Wave 4 (group 3)

`CModuleMr3::DrawCheatBits` matches. The wave 3 note above was wrong: the loop's
label is at `0x8C`, on the `addiu $a1, $zero, 0x30`, so the original sets
`'0'` at the top of every pass (the wave 2 reading was right). What
it took, each step checked with `tools/sweep.py edits`:

- `char c = '0';` inside the loop (54 off at first: the loop's shape
  moved);
- the digit's address taken at the top of the pass, before the test,
  through the text's own name (`char *p = &(&gTextWork)[i];`, stored
  through at the end): the original's `addu $a2, $a0, $t2` in the
  branch's delay slot (24 to 4 with the next step);
- the next byte's index in a variable of its own,
  `int j = i + 1; (&gTextWork)[j] = 0; i = j;`: the original's
  `addiu $v1, $a0, 1; addu $a0, $v1, $zero` (54 to 6);
- the call's coordinates read into locals before the call, which puts
  `m_24`'s load before the text's `la` (4 to 0).


## Wave 5 (group 3f)

`CModuleMr3::Draw` (the race's draw) is written and parked, 20 off. The
chunk now builds with `-fmove-all-movables` (every function still
matches): the original's loop keeps its compare constants (3, 1, 0x20,
8, 4, 5, 6) hoisted and spilled, rematerialised into `$t0` at each use,
and the hoisted pointers past the saved registers on the stack, which
only that flag gives (99 to 51 with the steps below). What it took:

- the loop's own index, `int j`, apart from the HUD blocks' `i`: with one
  variable the index and the flags swap `$s0` and `$s1` (51 off);
- in the loop, `&m_D4[j]`, `&m_310[j]` and `m_470` as pointer locals set
  before it (incremented with `j`), `m_C4[j]` and the flags read by
  index: GCC's givs for those two then come in the original's order
  (`$fp`, `$s7`), and the HUD block's `&m_C4` stops being CSE'd into a
  saved register;
- the flags (0x488) as a bitfield struct read into a local: each test is
  the original's `srl`/`andi` of the copy, with `fl >> 8` kept;
- `CModuleMr3::DrawCheatBits` called with the race (`$a0` set before it) through an
  asm-labelled alias;
- `gDisplay` read into a local before the `gSettingsSplitMode == 1` test (the
  original loads it into `$a1` before the branch).

What's left: the second HUD block's flag (`c = 1` only in two-player
when `gSettingsSplitMode == 1`) comes out as a store-flag (`xori`, `sltiu`)
where the original branches. Jump's store-flag finds the flag's `c = 0`
through `reg_set_last`, which only stops at a label; written `c = <a
register CSE later finds is 0>` the branch comes back, so the
original's 0 wasn't visible to jump, but no natural spelling found so
far (an `else`, nesting, `switch`, ternaries, `goto`, address taken)
does it.

## Wave 6 (group 3h)

`CModuleMr3::Draw` from 20 to 17 off: the index of the second block is the
original's store-flag (`sltu $s0, $zero, $v0` in the branch's delay
slot) once written `i = m != 0;` from the flags in a local, the
two-player flag as `c = m ? gSettingsSplitMode == 1 : 0;` (or `c = 0` in both
arms around its `if`). Written as an `if` under the flags' own `if`, or
`c = m && ...`, the jump pass makes both of them store-flags (295 off).
The flag is still a store-flag where the original branches.

## Wave 8 (group 3l)

`CModuleMr3::Draw`: 17 to 14 off, `CModuleKeep::Draw` called as returning `int`
(an asm-labelled alias, `tools/sweep.py ret`). Left: the flag passed to
`TrickMsg::Place` is still a store-flag where the original branches. Tried
(all keep the store-flag, 17 or 292 off): `c = 0` set first and `if (m)
{ if (gSettingsSplitMode == 1) c = 1; }` (with `i = m != 0` before or after,
`&&` in one test, a `goto` around the set, a `switch`), `c` as `s8`,
`u8`, `short` or `u32`, and `c` from an expression that is 0
(`m - m`, `i ^ i`), which fold folds first.

## Wave 10 (group 3n)

`CModuleMr3::Draw` (14 off) tried, none kept: the flag read from the loaded
byte (`!(c = ((s8 *)gTrickMsg)[0])`, then `if (m && gSettingsSplitMode == 1) c =
1;`) keeps the original's branch but loads the byte into the flag's
register (11 aligned, 300 by position, an instruction short): there is
no separate `addu $s4, $zero, $zero`. A zero of its own (`int c = 0;`,
`c = b` from the byte, `c = gSettingsSplitMode` for the 1, a function-scope `c`)
always becomes the store-flag again (18 aligned): the jump pass after
CSE finds the 0 (`reg_set_last` looks back to the last label, so only a
label between the 0 and the `gSettingsSplitMode` test would stop it).

## Wave 11 (group 3o)

`CModuleMr3::Draw` (14 off): a named label between the 0 and the test
(`c = 0; ... keep: if (gSettingsSplitMode == 1) c = 1;`, three placements) is
no help: the first jump pass deletes the unused label
(`NOTE_INSN_DELETED_LABEL` in `-dj`'s dump) before it makes the
store-flag, which is already in `.jump` (292 off, 18 aligned). The
original's `j` after `c = 1` (its delay slot holds the 1) shows an
`if`/`else` whose `else` ends up empty or merged, with the hoisted
0x200 at the join.

## Wave 14 (group 3r)

`CModuleMr3::DrawBikes`, marked hand-written by the splitter: compiled. The
prologue stores `$ra`, `$fp`, `$s7`-`$s0` in GCC's order, stores `$a1` to
its home slot, and has GCC's load-delay `nop`s and delay-slot fills. The
`$t1` "saved around every call" is GCC's caller-save (`-fcaller-saves`, on
at `-O2`): all nine saved registers are taken, so reload keeps the object
pointer in `$t1` and stores it to 0xC0 before each call (in the `jal`'s
slot) and reloads it after; `$t2`/`$t3` are reload registers for spilled
pseudos (`lw $t3, 0xB8($sp)`). The splitter's "handwritten instruction"
is the `sub` of `include/mulshift.h`'s `MULSHIFT` (the distance times
`gFrustumDistScale * 16`, shifted by 12).

## Wave 15 (group 3r)

`CModuleMr3::DrawBikes` written and parked: 193 aligned (400 of 402
instructions). Each bike's detail level for each of the two views: 4 when
`Frustum::Contains` doesn't see it (and the bike isn't `m_189`), else by its
distance to the view's `m_F8` (the max-weighted sum of the three
components over 3, through `MULSHIFT`), 3 for some cases; the level kept in
the bike's `m_3C8[j]` and the larger of the old and new in a `[2][5]`
table. Then each seen bike drawn for each view (`CModuleMr3::BikeDraw`) at that
level, the previous view's model passed unless its level was 2 or 3. New
fields: the race's `m_394`, `m_430[2]`, `m_49C[2]` (0x184 each) and
`m_C70`; the bike's `m_189`, `m_2B8`, `m_31C`, `m_320`, `m_325`, `m_35E`,
`m_3C8[2]` and its kind as a signed bitfield.
- The bit-6 tests as `if ((b->m_00 >> 6) & 1) { ... }` (a `continue`
  gives an `xori`), and the view read twice from the race, not into a local
  (`Pl32 *pl` took `$fp`: 233 aligned; 193 without).
- Left: the register allocation. The original's nine saved registers are
  `l`, three bike pointers, the table's offset, `i`, the two hoisted
  constants (`0x55555556` for the `/ 3`, `0x1DFFF`) and the 1; the race is
  in `$t1`, caller-saved around each call; `j`, the count of views, the
  view, its track's offset and four stepped pointers (to `m_43C[j]`,
  `m_488[j]`, the table's row) are in stack slots (0x7C-0xB8). GCC gives
  the race and `j` saved registers and the constants `$t0`/`$fp`, so the
  outer loop indexes where the original steps pointers.

## Wave 16 (group 3s)

`CModuleMr3::DrawBikes`: 193 to 190 aligned. Stepping a pointer for the
view's slot in the first loop (`Pl32 **pv = o->m_43Cp; for (...; j++,
pv++) if (o->m_488[j].b0 && *pv)`, with `(*pv)->m_F8` for the
distance) puts the race in `$t1`, caller-saved around each call, as the
original's (194 aligned alone): it takes away enough of `o`'s weighted
references (42 over 494, priority 4251) that `j` (4664) and the inner
loop's pointers and constants outrank it. Left after that: `j` still in
`$s4` where the original spills it (0x7C), so `i`, the 1 and the two
constants are one register off (the 1 in `$t2` for the original's
`$fp`), and `pv` is a user variable with its own slot (0x94) where the
original's is a loop giv (0xB4). The second loop probably steps its
pointers too (the original has `m_43C`, `m_BC`, `m_488` in `$s7`,
`$s5`, `$s4` and `m_430` at 0xA0), which would take `j`'s references
down: a stepped `int *pk = o->m_BC;` for the key's two reads gives 190
(kept), stepped `m_488`, `m_430` or `m_43Ca` pointers on top 190-195.
A `Pl32 *pl` for the view, with or without `pv`: 211-231.

## Group 3y (greedy sweeps, aligned)

- `CModuleMr3::DrawBikes`: 190 to 180 aligned with three `do { } while (0)`s
  (the distance's `MULSHIFT`, `o->m_394 = 0`, the second
  `CModuleMr3::UseCamera`). The sweep's best swap (175) moved `ax = d.x` above
  the `VecSubTo(&d, ...)` that sets `d`, so it was dropped.
- `CModuleMr3::Draw` (14 off), #683's lead: the two-player flag written as
  `c = 0; if (m && gSettingsSplitMode == 1) c = 1;` (or nested ifs, `c = i - i`)
  gets the original's branch but loses the store-flag index (18 aligned,
  292 by position); `c = i` in the if, `c = m & 0`, or `m ? ... : m`: 14
  aligned, 303 by position. Kept as is.

## Group 3x

`CModuleMr3::Draw` (12 aligned, unchanged). The first loop's preheader
has two local quantities (`&o->m_C4` and `i << 2`), which the sort of
three can put in either order, so it isn't the cause. The original's
`$a1` for `&o->m_C4` comes from global alloc: `int *ids;` set in both
arms of the `if` (or before the `do`, with the second block's `ids`
the same function-wide variable) makes it a global pseudo, and it
takes `$a1`. But its set is then ahead of the hoisted 0x100 in the
block, where the original's (a loop giv's start, like ours) comes
after it, so the two are swapped (11 aligned, 14 by position). Only a value
inserted by loop after the 0x100 sits where the original's does.

## Group 3z

`CModuleMr3::Draw` (12 aligned, unchanged). The flag gets the original's
branch (`j` with the 1 in its slot) when the chain's three arms each set
both `i` and `c` to constants (`if (!m) { i = 0; c = 0; } else if
(gSettingsSplitMode == 1) { i = 1; c = 1; } else { i = 1; c = 0; }`): an arm of
two sets isn't the jump pass's store-flag pattern. But `i` is then
branches too (14 aligned). With `i = m != 0` in the arms instead, `i`'s
`sltu` goes into the `bne`'s slot (18); with `i = m != 0` before the
chain (the original's `sltu` in the `beqz`'s slot) the arms are single
sets again and `c` is a store-flag (13). A redundant `i = m != 0` in the
1's arm doesn't keep the branch (CSE deletes it before the jump pass
after CSE). `int *ids` set in every arm puts `&m_C4` in `$a1` as the
original, but the flag is still a store-flag (13 aligned, 288 by
position).

## Group 3ab

`CModuleMr3::Draw` (12 aligned, unchanged), #697's test-in-a-variable lead:
`c = 0; if (m) { int t = gSettingsSplitMode == 1; if (t) c = 1; }` (or `c =
t`) is a store-flag again (18 aligned). `if (gSettingsSplitMode == 1) c = i;`
under `if (m)` (or `c = m != 0`, `i | 1`, `-(-i)`) keeps the original's
`bne`, but the arm is a copy that falls through where the original's 1
is in a `j`'s slot, and `c` takes `$s3` for the original's `$s4` (14
aligned); `c = i; if (c && gSettingsSplitMode != 1) c = 0;`: 11 aligned, 15 by
position.

## Group 3ae (workarounds reviewed, none removed)

- `Mr3Script::Update`'s `do { } while (0)` in the case-9 search: without it the node and its flags
  word swap `$a0`/`$v1` (6 off); the flags in a local, the test as `&&`/`else goto`, split in
  two `if`s: 6 off; the search as a `for`/`while` loop: 105 off. Kept.

## Group 3ah (permuter)

`CModuleMr3::Draw` (12 aligned): 35 min (`-j1`), 18.1k iterations, base
score 1040, best 960. The 960 reads `o->m_378` into a local before the
second HUD block (14 aligned); the 1020 reads `o->m_484` into a local
before its test (15). Both worse on our count.

## Group 3ak (long permuter run, `-j4`, 90 min)

`CModuleMr3::Draw` (12 aligned, unchanged): 98k iterations with weights
favouring natural rewrites (chunk_40's write-up), base score 1040, best
855: `o->m_378->m_00` read into a temp before its `& 0xA8` (an `unsigned
long long` one), and the 1020 `o->m_484` in a local before its test.
Both written plainly (the flags as `u32`, `int` or 64-bit, the pointer in
a `void *`, alone or together): no better than 12.

## Group D6b

`CModuleMr3::Draw` (12 aligned; 11 with X1's `o->m_C4` for `ids`). The
original sets the flag to 0 at the top of the block (in the `lb`
test's delay slot), branches, and sets it to 1 with `li`. It is a
store-flag in ours because of jump.c's `if (...) x = b;` conversion.
That needs `reg_set_last` to find a constant earlier set of `x`, and
`reg_set_last` scans back through jumps and stops only at a label.
- `c = 0;` first, then `if (m) { if (gSettingsSplitMode == 1) c = 1; }`, or `if
  (m && ...)`, or `c++`, or `c = gSettingsSplitMode` in the inner `if`: still a
  store-flag (13 to 18). CSE folds `c = gSettingsSplitMode` to 1 there and the
  jump pass after CSE converts it.
- `c = i;` or `c = m != 0;` in the inner `if` (both equal 1 there):
  branches as in the original, 9 aligned. CSE turns the 1 into a copy
  of `i`'s register (`addu $s3, $s0`, the original's `li $s4, 1`).
  The flag then takes `$s3` and the hoisted 0x200 `$s4`, the
  original's two swapped, and the flag's 0 lands after the `lw`
  instead of in the delay slot. Not kept: the copy is less plain
  than the store-flag form.
- `if (m) { i = 1; if (...) c = 1; } else i = 0;` (the original's block
  order has the `m == 0` arm after the `j`): store-flag, 15.

## Group D9

`CModuleMr3::DrawBikes` (180 aligned, unchanged). #920's lead, `m2` as a `u16`
(172), would truncate the distance. The original has no `andi 0xFFFF`
in the function, and ours gets two. Not kept.

## Group X2: the newer techniques, swept over the parked functions

A script applied each transformation that matched or moved a parked function since group X1 one at a time to every parked function, measured with `tools/try_func.py --aligned`, then greedily combined the ones that helped. The transformations were: a `void` alias for a callee whose value is dropped, header callees included (#940); a table read through a `const` array alias (#940); a small asm-label alias, or an unsized one that splits the address (#923, #904); per-block declarations (#936); pointer-stepped loops (#926); no local for a member pointer (#931); a constant set first and then or'd in (#946); an `&` argument passed through a block-local pointer (#944); the statement before an `if` moved into it (#934); and a pointer parameter declared `T *const` (#947). Moving a statement into an `if` only counted where the value isn't used when the `if` isn't taken. Results here:

`CModuleMr3::Draw`: 12 to 11 aligned. There is no local for `o->m_C4`, which is read at each use.

## Group H1: splat's "Handwritten function" marker

splat prints the marker when one instruction is an `add`, `addi`, `sub`
or `neg`, a coprocessor move (`mtc2`, `mfc2`, `ctc2`, `cfc2`) or uses
`$k0`/`$k1` (matching_techniques.md, "What splat's `/* Handwritten
function */` means"). GTE moves and `MULSHIFT`'s `sub` (`ori $x, $zero,
0x20; sub`) come from C's `asm` macros, so the marker alone says nothing.

- `CModuleMr3::DrawBikes`: one `sub`, a `MULSHIFT`'s (0x80052AD4), as wave 15
  found. The frame is GCC's: `$ra` in the top slot, then `$fp` and `$s7`
  down to `$s0`, stored in that order except for the registers the
  scheduler moves up to before their first write. `CModuleMr3::Draw` (not
  marked) has nothing.

None of the chunk's asm functions has a branch-likely, `$at` outside
the assembler's `sw sym` and `div` macros, `$k0`/`$k1`, a `jr` other than
`$ra` or a jump table's, a load used in its delay slot, a `mult`/`div` too
close to an `mfhi`/`mflo` or a branch into another function. The marked
parked functions are compiled code and stay parked; none was added to
`config/langimg/handwritten.txt`.

## Group D22

`CModuleMr3::DrawBikes` (180 aligned, unchanged). Two opcode-level leads, not
kept because the registers they move cost more than they gain:

- The original tests the kind as a signed field (`sll 26`, `sra 27`, `beq`
  with 1); `b->m_f.m_kind == 1` gives GCC's `andi 0x3E` and compare with 2.
  `(int)(b->m_00 << 26) >> 27 == 1` gives the original's opcodes (187
  aligned).
- The original keeps `*pv` in a local spilled to 0x84 (`sw $t3, 0x84($sp)`
  after the null test); `Pl32 *p = *pv;` in the block grows the frame by 8
  and gives `p` `$fp` (203). Its `l = dist < 0x1E000` is `sltiu` of the
  `slt` where GCC gives `xori`; `!(dist >= ...)`, `(... >= ...) == 0` and
  `0x1DFFF >= dist` are all `xori`.

The rest is spills: the original spills `j` (0x7C), the view's pointers
(0xB4, 0xB8) and 0x49C (0xB0) where GCC keeps `j` in `$s4`.

## Group D25: `CModuleMr3::Draw` 12 (11) to 8 aligned

The two-player flag's 0 behind `OPAQUE` (`int c = 0; OPAQUE(c);`, then
`i = m != 0; if (m && gSettingsSplitMode == 1) c = 1;`): jump's store-flag
conversion finds no constant set of `c` before the `if` (its
`reg_set_last` now meets the asm), so the flag branches as in the
original (11 to 8 aligned). Left: the flag and the hoisted 0x200 in
each other's registers (`$s3`/`$s4`; global alloc ranks the flag, 4
references over 30 insns, above the 0x200's 3 over 36), its 0 after the
`lb` test's `nop` where the original has it in the slot, and the
original's `j` with the 1 in its slot.
- An else arm that isn't empty (`} else { DELAY_SLOT_BARRIER(); }`, or
  `OPAQUE(c)` there) gives the original's block layout, the `j` with the
  1 in its slot, but the same registers (8 aligned, 370 built). With the
  0 only in the else arm (no 0 before, so `c` is unset when `m` is set
  and the test fails: not the same code) the flag gets `$s4` and the
  0x200 `$s3`, as the original, because `c` then lives from the
  function's entry (70 insns) and ranks under the 0x200: so the
  original's flag has a longer life or fewer references than ours.
- `CLOBBER_REG("$19")` while the flag is live (to keep it out of `$s3`)
  marks `$s3` used, and global alloc then prefers it for every
  call-crossing value: 73-84 aligned.
- The 0 copied from an `OPAQUE`'d zero (`int z = 0; OPAQUE(z); c = z;`):
  the same 8.

## Group D25b: `CModuleMr3::Draw` 8 to 7 aligned

The `OPAQUE` on the flag's 0 replaced by an else arm that isn't empty
(`} else { DELAY_SLOT_BARRIER(); }`): the store-flag conversion no longer
applies, and the 1 goes in a `j`'s slot as the original's. The 0 is set
in the outer test, `if (gTrickMsg && (c = 0, !((s8 *)gTrickMsg)[0]))`
(`c` declared at the function's top), which puts it in the `lb` test's
delay slot as the original's (8 to 7 aligned; set as the block's first
statement, it lands after the `nop`).
Left: the flag and the hoisted 0x200 in each other's saved registers,
and the barrier keeps the 0x200 out of the `bne`'s slot (a `nop`).
`tools/regprio.py`: the flag has 4 references over 32 insns (priority
2500), the 0x200 3 over 36 (833). With 4 references the flag would need
a life of about 97 insns to rank under it, or 3 references and 37.
- The 0 set before the second block (or at the function's top) gives the
  flag a longer life. Set at the top, it takes `$s4`, but the first
  block's 0x100 then moves to `$s5` (5 aligned by position, 300 off).
  Without the else arm the 0 found before the `if` makes the store-flag
  again (13).
- The flag pinned to `$s4`: the pin closes `$s4` to the whole function
  (17-25).
- `OPAQUE(c)` or `OPAQUE(i)` in the else arm in place of the barrier
  (10, 7), `c = 0` there instead (12); `*const` on `o`: no change.

## Group D25c: `CModuleMr3::Draw` matches

Both differences left in group D25b went away by giving the source the
original's variables instead of adding workarounds. The barrier and the
0 in the test are gone, and `match.h` is no longer included.

- **The flag in `$s4`, the 0x200 in `$s3`.** The flag is the same
  variable as the first block's last argument: `c = 0x100;` before the
  first loop, which passes `c`, then `c = 0` and `c = 1` in the second
  block. `c` is then live in the first loop beside `f` (`$s3`), so it
  can't take `$s3` and gets `$s4` (its priority is still above the
  0x200's: 7 references). The 0x200 then gets `$s3`, which is free after
  the first block. The 0x100 in the first block is `addiu $s4, 0x100`
  before `&m_C4`'s `addiu`, as in the original. With the constant passed
  as is in the first block, it is 1 aligned.
- **The 0x200 in the `bne`'s slot.** The original has `bne` to the loop
  with the 0x200 in its slot, then `j` to the loop with the 1 in its slot,
  then a second 0x200 for the `m == 0` path. So before reorg the 0x200 was
  set in both arms, and the else arm wasn't empty. The second block's 0x200
  is a local `w`, set in both arms (`if (m && gSettingsSplitMode == 1) { w = 0x200;
  c = 1; } else { w = 0x200; }`), with `c = 0` as the block's first
  statement. The else arm isn't empty, so the jump pass keeps the branch
  (no store-flag) and the `j`. sched2 puts the then arm's 0x200 before
  the `bne`, reorg moves it into the slot, and the 1 goes in the `j`'s
  slot.
- Tried on the way: with the shared `c`, an empty else arm (with
  `OPAQUE(c)` on the 0) gives the 0x200 in the `bne`'s slot but no `j`,
  since the 1 falls through into the 0x200 (368 built). `OPAQUE(i)` in
  the else arm keeps the `nop`, because reorg's `stop_search_p` stops at
  any asm insn. `f` used for the 0x200 (one variable for both blocks'
  sizes) gets a higher priority than `o` and swaps `$s2`/`$s3`. With `w =
  0x200` then `c = 1` in the arm, the order is wrong (51 aligned). The 0
  set before the `if` is 2 aligned.


## Group D31b: `CModuleMr3::DrawBikes` (180 aligned, unchanged)

The first loop's registers are one shift off the original's, and `j`
causes it. `j` takes `$s5` (global alloc priority 4685: 26 weighted
references over 222 insns). The original spills `j`, so `i` gets
`$s5` there, the 0x1DFFF `$s6` and the 1 `$fp`. Here `i` is `$s6`, the
0x1DFFF `$fp` and the 1 the caller-saved `$t2`. `j`'s uses are the
original's (j = 0, j * 4, j++, j < 2 in both loops, j != 0,
`b->m_43 == j`), so its references are not the difference.

- The original's 0x7C is a spill slot, not an addressable local. Reload's
  slots follow pseudo numbers (`j` 83 at 0x7C, `n` 84 at 0x80, right after
  `depth` at 0x78). `j` made addressable (an empty asm with an `"m"(j)`
  operand) or `volatile` loses the loop's j-stepped givs (0xB0, 0xB4, 0xB8,
  0xAC in the original): 251 and 285 aligned.
- A second `j` for the second loop: that `j` ranks at 8500 and takes
  `$s1`, and the first loop's `i` gets `$s5` as the original's (197
  aligned overall, the second loop worse).
- `j++, pv++` swapped: 181.

`j` needs a priority below the first loop's 1 and both constants, under
about 1400 with this source. Lowering it that far without the loops'
givs would take much less loop weight on its second-loop uses.

## Group D41: `CModuleMr3::DrawBikes` matches (180 aligned to 0)

Structure first, read off the opcode diff, then what the frame said; each
step measured with `tools/try_func.py --aligned`:

- After `Frustum::Contains`, the original tests the bike's `m_189` and then
  tests `hit` again before choosing the copy (`beqz $v1` in both paths).
  Ours went from the `m_189` test straight to the unseen arm (jump
  threading: on that path `hit` is known 0). With the view's pointer read
  into a local with the null test (`if (o->m_488[j].b0 && (p = ...))`, the
  original spills it to 0x84) and `Vector3 *f = &p->m_F8;` set before
  `if (hit)`, both paths join at that address and the test stays (180 to
  172).
- The copies as an inline (`VecCopyL32`, chunk_30's `VecCopyL30`: three
  loads, then three stores), which the original's `addiu $v1, $v0, 0x64;
  lw $a0, 0x64($v0); lw $a1, 4($v1)` shows; the else arm's `t = m_2B8; w =
  t` as two of them (the second store's values come from the registers, a
  struct copy reloaded `t`). 172 to 131. Then two of group 3y's three `do
  { } while (0)`s were in the way (131 to 116), and the third too once the
  rest was in (92).
- The kind as `(int)(b->m_00 << 26) >> 27 == 1` (group H1's lead: the
  bitfield's `== 1` is folded to `andi 0x3E` and a compare with 2): 131
  to 101 now that the registers were closer (it was worse at 180).
- `l = dist < 0x1E000` as an `else if` returning 1, else 0: the original's
  `sltiu` (101 to 100).
- The views' tables indexed by `j` (`o->m_43C[j]`, `o->m_BC[j]`), not
  stepped through user pointers (wave 16's `pv` and `pk`): the original's
  stack slots 0xB4/0xB8 and its second loop's `$s5` are loop.c's givs; a
  user pointer is a variable with a slot of its own, and the first loop's
  `&o->m_43C` was shared (by GCSE) with the second loop's (92 to 60 to 24).
- The distance's maximum written plainly (`if (mx < az) mx = az;` and
  `mx * 2` in the sum; the parked C's `m2` mimicked a scheduling): 24 to
  10.
- `key` declared before `obj` (their slots 0x94/0x90) and the bikes'
  loops stepping `b++, i++` (the givs' increments in that order): 10 to 0.

The waves' register analyses (`j` spilled, the constants' registers) were
all consequences of the user pointers: with the tables indexed, `j` is
spilled to 0x7C as the original's with no pin.
