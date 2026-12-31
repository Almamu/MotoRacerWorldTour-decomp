# The game's chunk_22: script commands (#23)

Commands of the game's scripts, run on the game object (`Game22`, chunk_69's
`Game69`). Each takes the object and a pointer just past its arguments
(`sp[-1]` is the last argument):
- a choice between two arguments by a third;
- an entry of a named list, by number (the name built with `sprintf`);
- a list's entry started, once (the `0x100` flag), or a flag set when
  the number is -1;
- values passed to `Scene::PlaySound` through the object's table at
  `m_15C`;
- the view's callback run.

Two handlers check a key against an entry's mask and number and act
when the game's mode is 0, and one sets a state from a view's pairs of
entries.

One file, `src/langimg/chunk_22.cpp`, 0x8003D60C-0x8003F6B8.

23 functions: 19 match, 3 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, no small
globals.

## Notes

- **A redundant test kept.** `SceneKeyLeft` and `SceneKeyRight` return
  when the mode is 8 and then when it isn't 0. Written as one condition
  (`== 8 || != 0`), GCC folds it to `!= 0`; as two `if` statements,
  both tests stay, as in the original.
- **A callback given the object.** `SceneDisp` calls the view's
  callback with `$a0` untouched, so the callback takes the game object;
  declared without arguments, GCC put the view in `$a0`.
- **An argument read early.** `ScriptCondChangePage` reads `sp[-3]` before
  testing the flags; read where it's used, the loads moved.
- **Both branches call.** `ScriptCondPlaySnd` calls `Scene::PlaySound` with one
  of two arguments; written with the call in both branches of an `if`,
  as the original's duplicated setup shows, it matched.
- **A `do { } while (0)` (the permuter).** `SceneKeyClear` loads its
  index before the table's address; with the index in a local and an
  empty `do { } while (0)` before the store, it matched. A workaround,
  marked at the use.
- **Packed words as bitfields.** A view's pair count (bits 28-29, signed)
  and an entry's number (10 bits) and mask (16 bits, signed, from bit
  12) are bitfields.

## Second pass

- `Scene::SetButtonImage`: chunk_22 built with `-fmove-all-movables`, with no source change (its six constants hoisted).

## Third pass

- `Scene::KeysInit` (new): the two sets of the scripts' handlers
  registered through `Scene::SetKey`, each set's context (`Arg22` at 0x3C
  and 0x44) stored in its slot; the function addresses stay in saved
  registers across the calls as written.
- `Scene::SetKey` (new): a handler stored by its kind into a slot's two
  copies (0x08-0x40 and 0x44-0x94), all of them for kind 0, through a
  `switch`; the slot's words are now named by offset.
- `Scene::GetKey` (new): a slot's handler read by its kind (a `switch`, 9
  and 13 sharing a case).
- `SceneKeyUp` and `SceneKeyDown` (new, parked): the timed keys'
  handlers, the same code with other callees: a key held (0xFE) steps two
  timers, released (0xFF) starts one. The mode is read again after the
  flag 0x80 is cleared (`mode = g->m_A90;` after the store), the cases
  are in the original's order (0xFF, 0xFE, 0), and the flag `go` is set
  after the mask's test; left: the script context and the view in swapped
  saved registers (12 off each). The body as one inline function taking
  the two callees was further off.

## Inline-helpers pass

- `SceneKeyUp` and `SceneKeyDown` match with the script context copied
  into a local first (`Arg22 *cc = c;`, the context then read through
  `cc`): the copy and the view then take the original's saved registers
  (`$s3`/`$s4`).
- `SceneKeyPress`: the same copy takes it from 47 to 37 off; left: the
  table's address formed in both of the view's branches, the loop counter
  cleared later and an object's copy in `$a1`.

## Large functions pass

- `Scene::DrawButtons` (357 instructions, the scene's labels by mode: the
  image picked by 0x178, the texts through chunk_58's `Texts::Get`
  and `Font::DrawText`, then a highlight box as a GPU packet and a draw
  mode) is written and parked, 35 off. The text id read either from the
  view's word or the scene is two calls, one per arm (merged by GCC as in
  the original); the element's state is read through `e->m_28` at each
  use (the original loads its flags twice); the box's packet goes through
  its own pointer before the draw mode (the "GPU packets" idiom). Left:
  the first loop's counter and flag zeroed in the other order, and the
  packets' registers.
- `Scene::BindPages` (new, parked): each of the scene's records given its
  value from the script's second table by its name, and four more from
  the first by names made from it (`sprintf`), the lookups inline
  functions writing the found entry to a stack slot. One shared slot for
  the four gives the original's frame; left is a one-instruction shift
  from the first lookup on (the records' table loaded into the found
  entry's load delay slot).

## The functions

| Function | State | Notes |
|---|---|---|
| `SceneDisp` | matches | the view's callback |
| `ScriptPageDLInt` | matches | a named list's entry |
| `ScriptIf` | matches | one of two arguments |
| `ScriptChangePage`, `ScriptCondChangePage` | match | a list's entry started, once |
| `ScriptGoBackPage`, `ScriptEndMenu` | match | the `0x100` flag set |
| `ScriptPlaySnd`, `ScriptCondPlaySnd` | match | values through the table |
| `SceneKeyClear` | matches | a slot cleared (a `do { } while (0)`) |
| `SceneKeyPress`, `SceneKeyBack` | matches | the table declared 8 bytes long (Group 2h) |
| `SceneKeyLeft`, `SceneKeyRight` | match | a key's handlers |
| `SceneKeyUp`, `SceneKeyDown` | match | the timed keys' handlers (the context copied into a local) |
| `Scene::KeysInit` | matches | the handlers registered |
| `Scene::SetButtonImage` | matches | the state from the pairs |
| `Scene::DrawButtons` | matches | the HUD labels by mode and a highlight box |
| `Scene::SetPadTypeKey` | matches | a slot's value |
| `Scene::SetKey` | matches | a handler stored by kind |
| `Scene::GetKey` | matches | a handler read by kind |
| `Scene::BindPages` | matches | the records' five values by name (chunk_22b, `-fno-gcse`) |

## Group 2, wave 4

`Scene::DrawButtons` from 35 to 23 off: the second packet's `XY22` word stored
in a `do { } while (0)` (`tools/sweep.py dowhile`) gave the packets after
it the original's registers. Left: the first loop's counter and flag
zeroed in the other order and a few of the packets' registers.

## Group 2b, wave 4

`Scene::BindPages` matches with `-fno-gcse`: global CSE moved the records'
table load after the first lookup above the found entry's test (the
original loads it in the branch, then again after it). The chunk was cut
there into chunk_22b (`config/langimg.yaml`, the Makefile;
`src/langimg/chunk_22b.cpp`), as chunk_54 and chunk_36 were for the
flag; the parked functions before it are further off with the flag. With
it the first record store is written in place, not through `Rec22 *r`.

A sweep of the parked functions with flags: `SceneKeyBack` goes from 97
to 40 off with `-fno-rerun-cse-after-loop` (`-fno-gcse` doesn't help it);
`SceneKeyPress` and `Scene::DrawButtons` are further off with either.

## Group 2c, wave 4

`SceneKeyBack` with `-fno-rerun-cse-after-loop` (40 off): most of the
97 without the flag is one instruction out of place; what really differs
is the same with or without it. The table `gSceneKeyTaken` is read at the
start and written at the end, and the original keeps its whole address
(`lui`/`addiu` into `$s7`, an unsplit-looking pair after the index's
load) across the loops, where GCC keeps only the `%hi` in `$s7` and adds
the `%lo` at each use (GCSE merged the two `high`s but not the
`lo_sum`s). `SceneKeyPress` has the same. Tried: the table as a small
global through an asm label (one `la`: then GCC folds the `- 1` into the
address, `%lo(gSceneKeyTaken) - 4` or `lw -4`), a pointer local to the table
at the top or around each use, `&gSceneKeyTaken[...]` in a local, the index
in a local with a `do { } while (0)` before the access (as the matched
`SceneKeyClear`), `(gSceneKeyTaken - 1)[...]` and `*(gSceneKeyTaken + ...)`,
and the `-O2` pass switches with and without the flag; nothing gives the
whole address one register. A short permuter run found nothing.

## Group 2h, wave 4

`SceneKeyPress` and `SceneKeyBack` match. The table is declared a second
time with a size that fits `-G8` small data, `extern int gSceneKeyTakenArr[2]
__asm__("gSceneKeyTaken");` (the coordinator's lead from chunk_46/49/52): GCC
then adds the index before the address and keeps the whole address in
`$s5`/`$s7` for both uses, with no flag and the `- 1` not folded (the
earlier "small global" try was a `char` alias taken by address, which is a
constant `la`). `SceneKeyBack` matched with that alone. `SceneKeyPress`
also needed `Scene::Press` declared with its second argument (the
object, chunk_21's definition takes it: the original copies the object to
`$a1` for it) and `i = 0` before the table's test (the original zeroes
the counter in that branch's delay slot).

`Scene::DrawButtons` from 23 to 21 off: its draw mode's word in a
local before the call (`u32 mode = 0xE1000240;`) puts every instruction in
place (23 off, 0 runs), and the first link as a statement expression
(`ADD_PRIM22E`) gives 21; left are the two links' registers (the
original's asm outputs take `$a2`/`$a1` and `$a1`/`$a0`, after the
pointer and the mode, which here come later in local alloc's order).

## Group 2i, wave 4

`Scene::DrawButtons` from 21 to 19: `p`'s assignment before `SetDM22` in a
`do { } while (0)` (`tools/sweep.py dowhile`).

## Group 2l, wave 4

`Scene::DrawButtons` (17 aligned): the first loop's flag and counter are zeroed
in the other order. The original zeroes `found` at the join after the
image's block and `i` in the `blez`'s delay slot; GCC does it the other
way round. Swapping the two in the source, `for (i = 0, found = 0; ...)`,
`found = i = 0`, either declared first, or `found != 0` changes nothing.
`found = 0;` moved above the image's block gives the original's
registers but zeroes it too early (16 aligned, 36 by position).

## Group 2m, wave 4

- `Scene::DrawButtons`: 19/17 -> 17/17, no opcode run out of place. The second
  scan (the elements' state) sets a flag of its own (`found2`): with one
  `found` for both scans, the first loop's flag and counter were zeroed in
  the other order (the delay slot took the flag). The draw mode packet,
  `SetDM22(p + 6, mode)` then `p += 6`, written out as `p[6] = tag; p +=
  6; p[1] = mode;`: the original keeps the pointer in one register and
  steps it in place. Left: that pointer and the links' registers (`$a1`
  for `$v0`, the ordering table's pointer in `$v0` for `$v1`); a sweep and
  the link macros' forms (statement expression or not, `ot` named or
  not, the store to gPacketNext before or after) don't change them.
  A 3,900-iteration permuter run on the new form found nothing (base 130).

## Group 2n, wave 4

`Scene::DrawButtons` (17 aligned). In the original the packet pointer is a
copy (`addu $v0, $t3`) of the first link's operand, which is in `$t3`.
Here it is in `$a1`. Setting `p = (u32 *)gPacketNext` before the first
link (with the link given `p` or the global, in a `do { }` or not) drops
the copy and the `$t3` altogether (29 aligned).

`tools/regprio.py --local`: the packet pointer `p` (10 references, live
11) comes third. Two pseudos of 4 weighted references, live 2, take
`$v0` first, and `p` gets `$a1`. In the original `p` has `$v0` and those
two `$v1`. None of these change it (17 to 20 aligned):
- `p`'s three statements, or each of them, in a `do { }` (which weights
  its references);
- the second link as a statement expression (`ADD_PRIM22E`), given the
  global or `p`.

## Group 2u, wave 4

- `Scene::DrawButtons` (17 aligned). By `tools/regprio.py --local` the second
  link's `ot` (5 references over 2 insns, priority 50000) is allocated
  before the packet pointer (10 over 11, 27273), takes `$v0`, and the
  pointer gets `$a1`; the original has the pointer in `$v0` and `ot` in
  `$v1`, so its pointer outranks `ot` or `ot` lives longer. The draw mode
  as chunk_68's `MenuCurveDraw` writes it (the constant inline, `ot` in a
  block of its own after the pointer's stores, the step as `gPacketNext +=
  8` or `p += 2`) is the same 17; writing it through the global
  (`((u32 *)gPacketNext)[6] = 0x01000000; gPacketNext += 0x18;
  ((u32 *)gPacketNext)[1] = mode;`), 18 to 23.

## Group 2v, wave 4

- `Scene::DrawButtons` (17 aligned). `ot = gOt + 1;` moved so it lives
  longer than the packet pointer and ranks below it in local alloc: at the
  end of the draw mode's block it is the same 17; before the block, at its
  start or after `p`'s read, 32 (the `gOt` load moves up); between
  `p += 6` and `p[1] = mode`, 21. The second link given `p` instead of the
  global (20), `gPacketNext = (u8 *)(p + 2)` for the step, or the store to
  `gPacketNext` before `ot`'s set (17): none better. The first link's
  `sll` output is `$a1` in the original and `$v0` here, before the
  pointer is born, so whatever takes `$v0` from the pointer starts at
  the first link or earlier.

## Group 3ae (workarounds reviewed, none removed)

- `SceneKeyClear`'s empty `do { } while (0)`: without it the table's `lui` is scheduled above
  the `lw` (2 off) whether `i` is a local or `*p` is indexed directly; a pointer to the table
  (`int *t = gSceneKeyTaken; t[*p - 1] = 0;`) is 7 off. Kept.

## Group 3ai: Scene::DrawButtons matched (17 aligned to 0)

Ported from chunk_44's matched `HudFeed::Draw`, which ends with the same
draw mode packet (`0xE1000240`) after a primitive: the pointer copied from
the reloaded `gPacketNext`, the tag at `p[6]`, `p += 6`, the mode word, the
global stored, the link made through the pointer itself
(`ADD_PRIM22E(gOt + 1, p)`, not through the global) and the last
`p += 2` in a `do { } while (0)`. Without the `do` it is 19 aligned; with
the copy from the global in a `do` (as before), 15. The mode word in a
local, or the ordering table's entry in `ot` first, match too.
