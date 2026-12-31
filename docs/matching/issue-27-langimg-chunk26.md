# The game's chunk_26: a list of named objects (#27)

A class on chunk_23's named objects (`Owner26`) holding a doubly linked
list of others (`Node26`, at 0x2B4):
- an object added before the first of its sub-kind or higher, taken out
  and deleted, the first of a kind found, the last found, those of a
  kind taken out and deleted;
- an object's virtual call at 0x18 made, and its call at 0x30 if that
  returns 0;
- five arrays of values freed, or made for a count and filled from a
  list of arguments ending in 0 (a function with varargs).

Also a named object's constructor and destructor, the stage given the
race's settings, a flag set from several globals, a counter whose first
holder calls `ModuleRunner::ModuleRunner` and whose last calls `ModuleRunner::~ModuleRunner`, and a
7-word struct's constructor and destructor.

One file, `src/langimg/chunk_26.cpp`, 0x800452BC-0x80046F2C.

20 functions: 18 match, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gModuleNextId`, `gModuleList`, `gModuleAdding`, `gModuleUnread` and
`gModuleRunnerUsers`.

## Notes

- **Which test of a loop stays at the top.** `ModuleRunner::Remove` and
  `ModuleRunner::Add` search the list until found: the original tests the
  node at the top of the loop and the flag at the bottom, jumping back
  to the node's test. `while (n && !found)` put both tests at the
  bottom; `while (!found && n)` matched.
- **`new T[n]` for a zeroing loop.** `ModuleRunner::SetSlotsV` zeroes an array
  after `__builtin_vec_new` with a loop counting down to -1 (and then
  `memset`s it). Written by hand, the loop's registers differed; as `new
  Zero26[n]`, a struct whose inline constructor sets its one word to 0,
  it matched (chunk_44's and chunk_60's form).
- **Two addresses, two calls.** `CModuleMenu::Load` passes one of two names
  to `Vrm::Load`, each built in `$a0` in its own branch with the
  `lui` in a delay slot. `c ? a : b` loaded the first before the test;
  `if (c) f(a); else f(b);` matched, with the names declared as arrays
  (split addresses).
- **An object read once for an allocation.** The same function stores
  `__builtin_vec_new`'s result in the stage, reading `o->m_A4` once
  before the call: `st = o->m_A4; st->m_148 = ...(st->m_14C * 4);`.
- **The zero case first.** `CModuleMenu::CheckRaceReturn` sets a flag to 0 or 1; the
  original lays out the 0 first, so its source is one condition for 0,
  `if (a || (b && ...)) o->m_B4 = 0; else o->m_B4 = 1;`.
- **`void` virtual calls.** The calls at 0x30 and 0x38 and the deleting
  destructor's (0x08) matched declared `void`; the one at 0x30 declared
  `int` swapped `$v0` and `$v1` (chunk_45's technique).
- **The constructor's stores.** `__11CModuleMenu` matched in one of the
  orders of its first five stores (a script tried 60 of them).

## The functions

| Function | State | Notes |
|---|---|---|
| `ModuleRunner::RunMessages` | matched | the message scheduler; the owner's call's object read two `do { } while (0)`s deep (group D11b) |
| `ModuleRunner::Frame` | matches | a frame of the named objects |
| `ModuleRunner::Add` | matches | an object added to the list |
| `ModuleRunner::Find` | matches | the first of a kind and sub-kind |
| `ModuleRunner::Last` | matches | the last in the list |
| `ModuleRunner::Remove` | matches | an object taken out and deleted |
| `ModuleRunner::RemoveKind` | matches | the objects of a kind taken out and deleted |
| `ModuleRunner::Start` | matches | an object's calls at 0x18 and 0x30 |
| `ModuleSlots::ModuleSlots`, `ModuleSlots::~ModuleSlots` | match | a 7-word struct's constructor and destructor |
| `ModuleRunner::SetSlots` | matches | arguments up to a 0 passed on as an array |
| `ModuleRunner::SetSlotsV` | matches | the values' arrays freed or made |
| `ModuleRunnerRelease`, `ModuleRunnerAcquire` | match | a counter decremented and incremented |
| `__11CModuleMenu`, `_._11CModuleMenu` | match | the constructor and destructor |
| `CModuleMenu::Load` | matches | a name passed on, the stage set up from the race's settings |
| `CModuleMenu::SetupScene` | matches | the stage given the race's settings |
| `CModuleMenu::CheckRaceReturn` | matches | a flag set from several globals |
| `CModuleMenu::ShowRaceResult` | matches | the race's display set from the settings, a name shown |

## Group 2

`CModuleMenu::ShowRaceResult` matches: three tables of names copied to the stack as
struct assignments (one of them never read), the display's settings
stored through `&o->m_A4->m_A9C->m_08` (the pointer taken before the
copies, as the original computes it first), then one of four names
shown. Two things it needed:
- `gRaceVarBonus` read again after the stores through that pointer. GCC 2
  assumes a store through a struct pointer can't change a plain scalar
  global (the "varying struct address against fixed scalar" rule of its
  alias analysis), so it kept the value it had loaded; the original reads
  it again, which it does when the global is itself a field of a struct.
  A one-field struct view of the same address (`D_800D5F0C_s`, an
  `asm` name) gives that; a `volatile` read gave it too, but isn't what the
  original meant.
- `Scene::OpenPage` declared returning `int`: the `1` stored after it goes
  in `$v1`, as `$v0` holds the (unused) result.
- The test of the mode written as the original lays it out, `if (m != -1
  && m != 1 && m != 4) x = 1; else x = 0;`, and `gGameRaceFlags` shifted as
  unsigned (`srl`).

## Group 2, wave 2

`ModuleRunner::Frame` (319 instructions, called each frame from chunk_68 with
`&gMr3ModuleRunner`) matches. It takes the owner's timed-out objects out of its
list, then walks every named object (`gModuleList`, a list of nodes like
the owner's) four times: a value from `InputPoll` while bit 2 is
set; bit 3 moved to the highest-numbered object with bit 4; each object
against every other with bit 3 (`InputNoneHeld`, bit 2 then copied from
bit 5 and every bit 4 cleared; `InputReleaseAll` and bit 2 cleared); the
virtual call at 5 of those with bit 0. Then the screen's object (the
entry of `gDisplayTable`) is given the objects from the list's last back.
What made it match:

- **The flags as signed 1-bit fields** (`Bits26`, in an anonymous union
  with the `int` the other functions use): the original tests them with
  `sll`/`bgez`, which `x->m_f.m_b2 < 0` gives; `if (x->m_f.m_b2)` gave
  `andi`/`beqz`. Bit 0 is `andi`, `negu`, `beqz`: the field read into a
  local first (`b = x->m_f.m_b0; if (b)`), as chunk_32 found. `y->m_b2 =
  y->m_b5` is the `srl 3`, `andi 4`, `or`.
- **`do`/`while` loops inside one `if (all)`.** The original tests the
  list's head once, jumping past all four loops, and no loop tests its
  node on entry. `for` loops (with or without the `if`) each tested it
  again.
- **A node pointer of a function's own for the first loop**: with the
  same `n` as the later loops, the node and the -1 it compares with took
  each other's registers.
- **A break at the end of the third loop's body.** That loop tests a
  flag (`more`, never cleared) after each pass before stepping, which
  `if (!more) break;` at the end of the body gives.
- **The last node in a variable taken before the first virtual call**
  (`Node26 *k = last;`): the original copies the call's result twice.
  `ModuleRunner::Last` returns the last node; it was declared returning a
  `Named26 *`, so an `__asm__` alias returns `Node26 *`.
- **`FrameEndHook(0)` inside the `if` of the screen's object**: the
  branch that skips it goes past the call.
- **`VCALL`, not `VCALLV`**, for the calls whose result is unused: the
  vtable then goes through `$v1` and the function through `$v0`, as the
  original.
- **`i` reused as the screen's index** (`i = 0;` before
  `SfxUpdate`, `gDisplayTable[i]`, `x->m_18 == i`): the original
  compares the field with a saved register holding 0.
- The object pointer from a node, `n ? n->m_obj : 0`, written in place:
  through an inline function it went through another register.

## Group 2b, wave 4

`ModuleRunner::RunMessages` (the message scheduler: eight 0x50-byte messages at the
object's start, `Msg26`, run pass by pass until a pass has none left,
then the values' lists at 0x280 told how many were made or let go)
written and parked at 13 off, registers only: the pass counter and the
made count in each other's saved registers (`$s5`, `$s6`). How it came
from 442 off:

- the jump table has nine entries, 0 to 8: an empty `case 0: break;`;
- each search of the lists (for the object, for the kind) is written in
  place with `k = j; break;`, its count read in the loop condition
  (`j < a->m_18`, which GCC hoists into a copy: the original's `addu $a2,
  $v1`), and the test of the found index inside the same `if (o->m_280)`:
  the original jumps from the null test straight past it. With the
  object loaded into a local before the loop and used after it, its
  register is a caller-saved one only when the local is that block's (at
  the case's level it was live, uninitialised, through every call, and
  took `$s7`);
- the lists' two calls with the `int` call macro (`VCALL`), the others
  the `void` ones, as the original's registers for the vtable entry show;
- the all-done check is `for (all = 1, i = 0; all; i++) { if (i >= 8)
  break; ... }`: the index test on top and the flag at the bottom, as the
  original (`i < 8 && all` rotated both to the bottom);
- the pass counter is the loop counter of the lists' pass too (the
  original reuses `$s6`, so after it the check runs with 5).

Left: `pass` and `made`. Declaration orders, a `for` for the passes, the
counters' resets in either order and the comparisons turned round don't
swap them; the decomp-permuter got nearer only by reusing `made` as a
temporary in a search.

## Group 2f, wave 4

`ModuleRunner::RunMessages` from 13 to 4 off with `tools/regprio.py`: the pass counter
(35 weighted references over 378 insns, priority 4630) took `$s5` ahead of
the made count (31, 3360). Three of the made count's uses wrapped in `do {
} while (0)` (its `made++` in the messages' switch, `made = 0` after the
module's check, and that check itself) raise its weighted references to 35
over 369 (4743), so it takes `$s5` as the original's; with the counters
declared and reset made first, the prologue's and the reset's order match
too. Left: the vtable call on `o->m_280` inside the third `do`/`while`
loads the object into `$a1` and the delta into `$a0` (the original the
other way round); `VCALLV` or a local for the object didn't change it, and
`tools/sweep.py` (dowhile, swap) found nothing better.

## Group 2g, wave 4

`ModuleRunner::RunMessages` stays at 4 off. The vtable call after the pass loop
(`VCALL(o->m_280, 2)`) has the object in `$a1` and the delta in `$a0`;
the original the other way round. Both are local to the call's block, so
local alloc places them: `tools/regprio.py --local` gives the delta
(8 weighted references, live 3) a higher priority than the object (12,
live 10), and both are suggested `$a0` by the add into the argument, so
the delta gets it. The third such call (`VCALL(o->m_280, 4)`) is like
this in the original too. Tried without effect: the object or the
entry in a local, the delta in a local, the sum written the other way
round or into a `char *` first (`t += delta`), the call through an
inline, `l` reassigned for the call; reading `o->m_280` again for the
function's load (`char *t = (char *)o->m_280; t += ...;
o->m_280->m_vtable[2].m_func(t)`) put the object in `$a0` but copied the
vtable (108 off). A permuter run (2200 iterations, base 25) found nothing.

## Group 2l, wave 4

`ModuleRunner::RunMessages` (4 off): `VCALL(o->m_280, 2)` adds the delta to the object
with the object in `$a1`, where the original has it in `$a0`, the call's
argument. None of these change it:

- a local for the object or for the entry;
- the operands swapped;
- an inline taking the object;
- the delta as a `short` local.

The sweep's two `do { } while (0)`s around the call and `made = 0` are
needed: without either, 18 to 57 aligned. A 14,000-iteration permuter run
found nothing.

## Group 2m, wave 4

`ModuleRunner::RunMessages` stays at 4 off. Also tried: the pass loops' counters as
variables of their own (47 and 60 aligned: the first loop's `i` is what
keeps the outer registers right), the call as `VCALLV` (6), an inline
returning the call's value or taking the owner (4), and `-fno-gcse` (12
aligned, 112 by position). Another 11,000 permuter iterations found
nothing. By local-alloc's priority (`floor_log2(refs) * refs / life`) the
object would need a fourth reference in the block, or a shorter life than
the delta's, to take `$a0` first.

## Group 2q, wave 4

`ModuleRunner::RunMessages` (4 off): the call `VCALL(o->m_280, 2)` written through a
pointer local, through the vtable entry's address in a local, with the
delta in an `int` local first, or with the delta added before the pointer
all compile the same (the pointer in `$a1`, the delta in `$a0`).


Group 2r (`ModuleRunner::RunMessages`, still 4 off): `VCALL(o->m_280, 2)` puts the
object in `$a1` and the delta in `$a0`, the other way round from the
original. The later `VCALL(o->m_280, 4)` has the same register order in
both builds, so the original's source differs at this one call. Tried
with no change: the object in a local, the vtable entry or the delta in a
local, and the call in a `do { } while (0)`. `VCALLV` was 6 off.

## Group 2s, wave 4

`ModuleRunner::RunMessages`: 4 to 3 off. The call as
`q->m_vtable[2].m_func((char *)(q->m_vtable[2].m_delta + (int)q))`, the
delta first, gives the original's `addu $a0, $a0, $a1` (the object
added first was `addu $a0, $a1, $a0`). Left: the object in `$a1`, the
delta in `$a0`. By `tools/regprio.py --local` the delta (8 refs over 3)
is allocated before the object (12 over 10) and takes `$a0`. In the
original the object takes `$a0`, as if the sum were a pseudo of its own
tied to it (the move into `$a0` not combined into the add), which would
add the sum's references to the object's. Every other call to this
object in the function has the delta in `$a0`, as ours. No change from:
a real C++ class with two virtual functions (`struct LV26 { int
m_00[4]; virtual int f1(); virtual int f2(); }`: its vptr at 0x10 and
`f2` at entry 2 compile to the same code as `VCALL`), the sum in a local
(`self`), the vtable in a local with `self +=` the delta.

## Group D4 (tries, nothing kept)

`ModuleRunner::RunMessages` (3 aligned). The local-alloc dump for the
call's block (`tools/regprio.py --local --keep`): the object (pseudo 299,
12 weighted refs over 10) ranks below the delta (8 over 3), the vtable
and the function pointer, so the delta takes `$a0`. For the original's
order the object needs a quantity at least as heavy as the delta's.
Tried: the call as the function pointer and delta read first, `q`
advanced in place (`q = (char *)q + e->m_delta`), through a vtable entry
pointer, the entry copied as a struct (31), `l` reassigned for the call,
inlines returning the owner, the delta or `this`: all 3 or 4.

## Group D4b (tries, nothing kept)

`ModuleRunner::RunMessages` (3 aligned). In the `.lreg` dump the call's
sum is set straight into `$a0` (`(set (reg a0) (plus delta q))`), so
the object and the delta each carry only a suggestion of `$a0` and the
higher priority wins it; the delta's (2 references over 2 insns) beats
the object's (3 over 4) whatever the source order, so the object would
need a third use in the block. The self pointer in a local of its own
(`char *self = (char *)q + vt[2].m_delta;`, the function pointer read
before or after it, `self +=` the delta, the entry through a pointer):
combine folds the local back into the argument, 4 aligned each.

## Group D11 (tries, nothing kept)

`ModuleRunner::RunMessages` (3 aligned). `tools/localalloc_trace.py` on the
call's block: the delta (pseudo 302, refs 8, life [6,10)) is taken first
and gets `$a0`; the object (299, refs 12, life [2,10)) is tried for its
suggested `$a0` next, finds it taken, and gets `$a1` on its widened range
[0,13). By local alloc's `floor_log2(refs) * refs / life` the object
(4.5) needs more than the delta's 6: four references at this loop depth,
or the delta live three insns longer. Making the delta a global pseudo
(set twice: `int d = q->m_vtable[2].m_delta; d += (int)q;`, `d = (int)q
+ d;`, through the entry pointer) doesn't work either: combine folds the
sum into the `$a0` move and the delta stays one block's (3 or 4 aligned).

## Group D11b: `ModuleRunner::RunMessages` matches

From D11's reading (the object needs four more weighted references than
the delta in the call's block): the object's load and its vtable entry's
address in two nested `do { } while (0)`s, the call through the entry
(`e->m_func((char *)q + e->m_delta)`, the object added first now). Each
level weighs their sets and uses more; the object then outranks the delta
and takes `$a0`. One level around the object and the vtable: 3; two around
the object alone: 4; two around both with the delta added first: 1 (the
`addu` operands swapped); with the object first: a match.
