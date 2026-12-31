# The game's chunk_21: a scene's items and history (#22)

A scene (`Scene21`; chunk_23's `Scene` and `Stage` describe parts of
it) with its items (0x74 bytes each, a name first):
- an item found by name, made current (two names go back instead), kept
  in a history, and gone back to, one or n items;
- a named link found in the list at 0x16C;
- its buffers made and filled, or copied back;
- its colour zone (chunk_61's, at 0xD8) turned off, set from a table of
  values or set to fade;
- its end: a flag set, its table freed, its racer deleted.

One file, `src/langimg/chunk_21.cpp`, 0x8003B600-0x8003D60C.

16 functions: 14 match, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gSceneOverlayOn`, `gSceneKeyTaken` and `D_800C4D9C`, and
`-fmove-all-movables` (`Scene::Draw` keeps `&depth` and `~0x10` in
saved registers over its loop; the other functions don't change).

## Notes

- **Two loads before two stores.** `Scene::SetLayer` copies two pairs of
  words from its parameters, loading both words of a pair before storing
  them. With the two values in fresh locals in their own block (`{ int x
  = p->m_08; int y = p->m_0C; k->m_18 = x; k->m_1C = y; }`) it matched;
  a struct for the pair brought the scene's pointer back into a saved
  register, and reusing the same locals gave other registers.
- **A pointer to the part kept across the call.** The same function keeps
  the zone's address (the scene + 0xD8) in a saved register, not the
  scene: `k = &s->m_D8;` before each call.
- **`(i + 2) << 2` on a byte pointer.** `Scene::SetState` computes `(m_AB0
  + 2) * 4` and adds it; on an `int *`, GCC distributed it (`m_AB0 * 4 +
  8`). `(int *)((u8 *)p + (n + 2) * 4)` kept it for one; the other, an
  argument, needed `(u8 *)p + ((n + 2) << 2)` (or the sum done on
  `int`s).
- **A value read before the `if`.** The same function reads `m_AB0` and
  computes the count before testing whether it reuses its buffers.
- **An early `return` for a flag test.** `Scene::BackOne` tests bit 0
  with `andi` and `bnez`; `if (!(f & 1)) { ... }` gave `xori` and `andi`;
  `if (f & 1) return;` matched.
- **A result set in every branch.** `Scene::OpenPage` keeps its 0 result in
  a saved register from the start; with an early `return 0` per case GCC
  folded it, with one `if`/`else if`/`else` chain and one `return r` it
  matched.
- **The history's entry read before the flags.** `Scene::Back` and
  `Scene::BackOne` load the item from the history before storing the
  flags: `s->m_A80 = s->m_A88[s->m_A8C - 1];` comes first.

- **The scene's draw (`Scene::Draw`).** The view set up from the
  place found by name, the stage's objects drawn and culled against the
  fog, the overlay's drawn. Its second argument is the state chunk_27
  passes, handed on to `DisplayTable::GetDisplay`; the objects are chunk_23's
  `Cobjet`/`CobjetList` (`langimg/cobjet.h`). What made it match:
  - the place in two variables, one (`p`) for its fog and matrix tests,
    the other (`q`, a `Cobjet *`) for the `else` branch, so GCC keeps
    the copy in its own saved register;
  - the view's position through a pointer local set in both branches
    (`fp = &v->m_F8;`) and the copy into the matrix written with
    `&v->m_F8` again;
  - the matrix's translation read into three fresh locals through a
    `MATRIX *` local (not an inline taking `&t`, which addressed `t`
    through a register);
  - the stage's draw mode (a signed 2-bit field) read into a local
    before its test, so GCC extracts it with `sll`/`sra`;
  - the model kept in a local (`Model21 *m = e->m_04;`) rather than read
    twice;
  - the depth `Frustum::Contains` writes an `int`, declared in the inner
    block.

## The functions

| Function | State | Notes |
|---|---|---|
| `Scene::SetState` | matches | its buffers made and filled |
| `Scene::Free` | matches | its end |
| `Scene::SaveState` | matches | a buffer copied back |
| `Scene::FindList` | matches | a named link found |
| `Scene::Draw` | matches | the scene's draw |
| `Scene::SetLayer` | matches | the colour zone set |
| `Scene::Frame` | matches | the scene's frame: the light, the items' close, open and start (Group 2e, wave 4) |
| `Scene::FindPage` | matches | an item found by name |
| `Scene::OpenPage`, `Scene::SetPage` | match | an item made current |
| `Scene::Back` | matches | back n items |
| `Scene::ClearHistory`, `Scene::PushHistory` | match | the history cleared, the current item kept |
| `Scene::BackOne` | matches | back one item |
| `Scene::Press` | matches | a menu entry chosen: its values set, its actions run, its handler called, then by kind a text, a cell, back n items or a flag |
| `Scene::BackKey` | matches | a menu left: its values set, back one item and the name copied |
- **One pointer for two lookups.** `Scene::Press` and `Scene::BackKey`
  each find two named values (an inline lookup with a result variable
  and a `break`), mark them used and store into them; with one `int *p`
  reused for both they matched, with two pointers the second stayed live
  in another register.
- **A lookup's result through an out-parameter.** The handler found by
  name goes through `FindFn21(t, name, &h)`, so `h` lives on the stack
  as in the original.
- **A text declared `s8`.** The item's text is compared byte by byte as
  signed (`lb`); declaring the field `s8` (and casting to `char *` for
  `strcpy`/`strlen`) kept the loop's counter, where a cast at the use
  turned it into a pointer.
- **The word after the jump table.** `Scene::BackKey`'s switch has a
  jump table followed by a zero word, the end of this file's `.rodata`;
  without it spelled out (`gSceneRodataPad`) every later datum moves by 4,
  which only the full build shows.

## Group 2d, wave 4

`Scene::Frame` (774 instructions, never written before) is now written and
parked at 79 off. It is the scene's frame. It first steps the current item
and copies its light's position out to `gEnvMapLight` (when `m_150` is set).
Then, if the current item differs from the next one or flags 4 or 8 are
set, it advances the change by mode:

- 0: closes the next item (its `%sCLOSE` hook, an element's sequence started)
- 1: opens the current one (fog, sounds, `%sPREOPEN`, a sequence, `%sOPEN`)
- 2: waits for its sequences
- 3: starts it (the colour zone, the buffers copied one way or the other by
  flag 1, `%sSTART`)

Last, it runs the item's `m_64` and both sequence sets. The cases fall
through to the next when nothing has started.

`Stage21` now holds the item's other fields: the sequence name at 0x04,
the next mode at 0x2E, the zone's mode in bits 4-7 of 0x30 and its
parameters at 0x34, the `SeqSet` at 0x50 and the frame hook at 0x64.
`Fns21`'s first table holds the hooks. `Zone21` runs to 0x5C, and
`Scene21` gained `m_04`, `m_150`, `m_170` and `m_174`.

What its shape needed, found so far:

- The stack (0xC0, as the original's). The hook's name comes from an inline
  that returns a pointer to its own buffer (`HookName21`). That buffer is a
  freed temporary, so case 0's lands past the light's copy and the later
  ones on top of it. The hook pointer (`Hook21 *h`) is declared after that
  statement, one per case. The zone's four parameters are four `int`
  scalars, not an `int v[4]`: an array takes a freed temporary slot, while
  the scalars, like `h`, go where the original's are.
- The tests of flag 1 with an `else` written as `(s->m_A94 & 1) == 0`.
  `!(s->m_A94 & 1)` gives `xori`/`beqz` where the original has
  `andi`/`bnez`. The two `ScenePage::RunRules` calls of case 0 and case 1 are
  one call per branch.
- In case 0, the element's name is set in both branches of the kind test,
  so the item is loaded again after the join.
- The test `case 0: case 5:` of the next mode has a `case 6: case 7:
  break;`, so the decision tree tests 5 first.
- `m_174 > m_170`, not `m_170 < m_174`. The frame hook's item is a local of
  its own block (`$v0`, not the function's `it` in `$s0`). The zone's mode
  tested for 0 goes through an inline accessor (`lbu`/`srl`, not
  `lw`/`andi 0xF0`).

What's left:

- In case 0, its started flag is in `$s7` where the original has `$s5`, so
  the hook search's counter and the hoisted addresses rotate. Declaring the
  flag per case, swapping the declarations, and setting it inside the `if`
  or later didn't change this.
- The light's position is read back through a pointer to its stack copy
  (`addiu $v1, $sp, 0x18`). Tried: a pointer local, an inline taking a
  pointer, one taking the vector by value, and an inline returning the
  vector.
- In case 1, the flags and the item are in each other's registers.

## Group 2e, wave 4

`Scene::Frame` matches (from 79 off), with three changes:

- **Case 0's hook name in a local array.** `char n[0x40]; sprintf(n, ...);
  FindHook21(s->m_5C, n, &h);` instead of the inline that returns its own
  buffer. Its address is then a constant the search's inline uses as it is
  (`addiu $a1, $sp, 0x28` each pass), where the inline's returned pointer
  was a pseudo kept in a saved register. That one register moved the
  started flag, the counter and `&h` into the original's (`$s5`, `$s0`,
  `$s4`): 79 to 7 off. The array still lands in the original's slot (a
  freed temporary, as the inline's frame did). The later cases keep the
  inline.
- **The light's position copied with `VecCopyL21`** into the three words
  at `gEnvMapLight` (`(Vector3 *)&gEnvMapLight`): its source pointer is a
  pseudo, so the first word is read at `0x18($sp)` and the others through
  `$v1`, as in the original. Declaring `gEnvMapLight` as a `Vector3` made the
  build fail, so it stays an `int`.
- **Case 1's item read through the macro.** `CUR21(s)` for the name and
  `s->m_A80` in the test and the call, not an `Item21 *c` local: CSE still
  loads it once, but the flags and the item swap registers into the
  original's.
