# The game's chunk_20: a scene's groups of items and their objects (#21)

The scene of chunk_21 and chunk_23 (`Scene20`), its racer at 0x38
(chunk_05's) and its groups at 0x4C: `((bits 28-29 of 0x2C, signed) + 1) * 3`
groups of 12 bytes, each with its current item, a count and its items
(0x24 bytes: an index in another group, a count of objects and their
pointers, flags at 0x20). The functions:
- the scene set up (its fields, chunk_21's `Scene::SetState`, a racer of
  0x184 bytes made and set up);
- an object found by name in the groups' items, an element of the array
  at 0x40 by name or by kind, a link of the list at 0x48 by name (or
  chunk_21's scene at 0x44);
- an entry found by name (`CobjetList::Find`) and its pointer at 0x10 or
  0x58, the value at 8 of that set from a block (`0x534B4C42`);
- the item of a group to use, by the other groups' current items;
- every item's objects passed to `Widget::ControlsLeave` (the item's index set to
  each in turn), the flagged items' indices set, each group's item
  updated through `ScenePage::GroupShow`, the flags 0x800 cleared;
- a value read from a link (a number or text, `atoi`) or a definition,
  turned into 4096ths of a turn (`(v << 12) / 360`) and passed to one of
  three calls by kind;
- an object of kind 5 updated through `WidgetTextSelect`, a saved list
  copied back by a test (`ScriptEval`).

One file, `src/langimg/chunk_20.cpp`, 0x800394D8-0x8003B600.

19 functions: 18 match, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **The groups' count as shifts.** The count is `(((int)(s->m_2C << 2)
  >> 30) + 1) * 3`, written out in each loop's condition; the byte at
  0x2D, loaded with `lb`, is a union member beside the word.
- **Nested `if`s, not an early return.** `ScenePage::GroupList` returns its
  result's register on both early exits: `if (s->m_4C[g].m_08) { if
  (s->m_4C[g].m_00 >= 0) { ... } } return r;`. Its loop's bound is the
  expression, not a local.
- **The `else` placed last.** `ScenePage::FindEvent` lays the call for kind 5 out
  after the searches: `if (kind != 5) { ... } else { ... }`. Its elements
  are read through the array each time (`s->m_40[i].m_04[0]`); a local
  pointer to the element swapped an `addu`'s operands.
- **Which side of `==`.** `ScenePage::GroupShow` compares the found item first:
  `p == &s->m_4C[g].m_08[j]`.
- **Constants hoisted as locals.** `ScenePage::GroupsInit`'s second loop passes 1
  and -1 from saved registers: `int one = 1; int none = -1;` in the
  loop's body.
- **A found pointer through an inline function.** `WidgetList::FocusPrev` and
  `WidgetList::Show` look a function up by name with its result on the stack
  (`sw $v0, 0($s7)`, `$s7` the local's address): an inline function
  storing through a pointer, `func_800394D8_find(t, name, &f)`, gave
  that part.
- **Parked.**
  - `WidgetList::FocusPrev` (an item stepped back to its previous usable object,
    by its mode, then the calls for the old and new ones): the original
    keeps the item's index in a register as it stores it (`p->m_0A`
    read each time), hoists its constants (-1, 1, 2) and loads the
    object again after the flag's test; ours computes the constants in
    the loop and tests the flag with an `xori`.
  - `WidgetList::Show` (an item's objects updated): registers (the item and
    the index's offset swapped) and the saved index, which the original
    loads twice (`lh`, `lhu`).
  - `Scene::Begin` (a saved list copied back): the last store's
    registers. It matches with `memcpy` declared returning `void` (GCC
    then doesn't treat it as its builtin), not with `common.h`'s.

## Second pass

- `WidgetList::Show`: chunk_20 built with `-fmove-all-movables`, and the saved index read inside its branch (`short cur = p->m_0A;`).
- `Scene::Begin`: `memcpy` called through a second declaration returning `void`, with the asm label `memcpy` (`memcpy20`).

## Saved register order

- `ScenePage::WidgetTextSelect`: the value passed to `WidgetTextSelect` (0 or -1) in a
  block-local variable of its own, the result (0, then 1) in another.
  With one variable for both it lived through the whole function and lost
  `$s0` to the object; split, the two are short-lived, don't overlap and
  share `$s0`, the object in `$s1`, as in the original
  (docs/matching_techniques.md, "Saved register order").

## The functions

| Function | State | Notes |
|---|---|---|
| `WidgetList::FocusPrev` | matches | an item stepped back |
| `WidgetList::Show` | matches | an item's objects updated |
| `ScenePage::ShowSteppers` | matches | every group's items passed to `WidgetList::ShowSteppers` |
| `ScenePage::ObjectText` | matches | an entry's pointer by name |
| `ScenePage::RuleRotate` | matches | a value turned into 4096ths of a turn |
| `ScenePage::RunRules` | matches | the scene's rules for an event (Group 2d, wave 4) |
| `ScenePage::SetSprite` | matches | an entry's value set from a block |
| `ScenePage::SetSpriteNamed` | matches | the same, the entry by name |
| `ScenePage::FindWidget` | matches | an object by name |
| `ScenePage::WidgetTextSelect` | matches | an object of kind 5 updated |
| `ScenePage::FindList` | matches | a link by name |
| `ScenePage::GroupShow` | matches | a group's item updated |
| `ScenePage::GroupsInit` | matches | every item's objects, then the groups, updated |
| `ScenePage::GroupList` | matches | the item of a group to use |
| `ScenePage::FindEvent` | matches | an element by kind or name |
| `ScenePage::FindEventSeq` | matches | an element by name |
| `Scene::SetupEnd` | matches | empty |
| `Scene::Init` | matches | the scene set up |
| `Scene::Begin` | matches | a saved list copied back |

## Group 2d, wave 4

`ScenePage::RunRules` (571 instructions, four jump tables) matches: the scene's
rules for an event. Each of the 0x54-byte records at the scene's 0x3C
(`Def20`, now laid out whole: a name, a condition, a kind, the event, a
target from 0 to 13, a name or number, an expression) whose event is
`a` and whose condition holds sets an entry's flags or picture, an
object's bits 16-19 and 20-21, a variable, a value, or starts a sequence.
What its shape needed:

- The flags of the targets 6 to 9 read before their switch, and their
  `& 0x40` too (`u32 f = e->m_04; u32 g = f & 0x40;`, the original's
  `andi` in the first case test's delay slot), passed to the picture's
  inline `PicOf20`; that inline's result is uninitialised when no flag is
  set, so each of the four is live through the whole loop (`$s7`, `$fp`
  and two stack slots, as in the original). Tested inside the inline it
  was 4 instructions short.
- Target 0's kinds 9, 10 and 11 as three cases each with its call (three
  table entries, cross-jumped to one call); target 1's as one.
- Target 4's switch with an empty `case 0:` (its table starts at 0, not
  at 2).
- The variables' search as an inline taking the name (its copy of
  `d->m_30` takes the record's register).
- The word after the last table (`gScenePagesRodataPad`, a zero in `.rodata`, as
  chunk_21's `gSceneRodataPad`): without it the file's `.rodata` is 4 bytes
  short and every later address moves.


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `WidgetList::FocusPrev`: 222/99 -> 213/75: `f = 0` before the
  `Scene::PlaySound` call and `p->m_0A = cur` after the second `f = 0`. A
  swap moving `cur = p->m_0A` above `Widget::SelectInit` (which may change it)
  was dropped.

## Group 2l, wave 4

`WidgetList::FocusPrev` (`--fields`: `m_0A` read with `lh` 9 times here, 4 `lh`
and 3 `lhu` in the original). The original keeps the current index in
`$s0` through the search loop and never reads `m_0A` inside it. It stores
the decremented value without extending it (`addiu $v0, $s0, -1; sh;
addu $s0, $v0`) and extends at each use (`sll 16; bgez` for the test,
`sll 16; sra 14` for the index). In the 0 case it computes `m_08 - 1`
from an `lhu`. A `short cur` local in the loop (`p->m_0A = --cur;`,
`p->m_0C[cur]`) takes the right shape but extends at each assignment (63
aligned, against 62). A `u16` local with `(short)` casts at the uses
zero-extends with `andi` (85). An `int` local with the casts is 86. So the
value lives in a 16-bit register GCC doesn't promote. That looks like
CSE's equivalence of the stored `m_0A`, carried across the loop in a way
not found yet.

## Group 2m, wave 4

`WidgetList::FocusPrev` (62 aligned): the index as a local carried through the
whole loop (`p->m_0A = --i;`, `p->m_0A = i = p->m_08 - 1;` in the switch,
`p->m_0C[i]` in the body and after it) is 72 aligned as a `short` or an
`int` and 117 as a `u16` or `unsigned`: the short is extended at each
assignment, where the original extends at each use (and loads `m_08`
with `lhu` in case 0, using only its low half). Also seen in the
original: `p->m_00` is loaded once before the loop into `$t3` for the
`!= -1` test (a loop-invariant load the halfword stores don't alias),
while the switch loads it again.

## Group 2s, wave 4

`WidgetList::FocusPrev` (62 aligned). An `int i` carried through the loop
(`i = start;` before it, `p->m_0A = --i;`, `(short)i < 0`, `p->m_0C[(short)i]`,
and in case 0 `p->m_0A = i = (u16)p->m_08 - 1;`) gives the original's
index shapes: the store without an extension (`addiu; sh; move`), `sll
16` + `bgez` for the test, `sll 16; sra 14` for the index, and the `lhu`
of `m_08` in case 0. 69 aligned all the same, the index in `$a0` (the
original's `$s0`). Also in the original: `m_0C` is loaded once in the
loop's test block (`lw $a3, 0xC($s3)` next to the `m_08 < n` test) and
used by the body and by the first call after the loop; with it in a local
set there (`l = p->m_0C;`) it was 94 aligned, 89 with that call's
argument through `l` as well.

## Group 3ai: WidgetList::FocusPrev matched (62 aligned to 0)

Ported from its mirror, chunk_19's matched `WidgetList::FocusNext` (the cursor
stepped on instead of back): the view through an inline (`View20Of`, as
`View19Of`), the slot's flags read into an `int` local and its state into
a `short` (`if (fl & 1) v = 0; else v = *e->m_38;`), the test as
`m_02 & 0xF && (fl & 2 || v == -1)`; after the loop, `f = 0` after the
mode call, the old menu unchosen (`if (start != p->m_0A)`) before `cur`
is taken, the table read once into `items` for the new menu's name, and
`p->m_0A` read again for each later call. That gives the hoisted
constants and the reloaded object the earlier write-ups describe. Mode
1's `done = 1` must stay after the index's store (before it: 2 aligned,
the jump table's arms laid out otherwise).
