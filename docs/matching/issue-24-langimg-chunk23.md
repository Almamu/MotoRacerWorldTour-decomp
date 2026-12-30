# The game's chunk_23: a named object and its stage (#24)

A C++ class of named objects with a small state machine, its vtable at
0x68 (`_vt.7CModule`), and a subclass (`_vt.15CModuleGameMenu`) that sets up a race
stage: its tables, its sounds, its numbers from the race's settings.
One file, `src/langimg/chunk_23.cpp`, 0x8003F6B8-0x8004184C.

55 functions: 53 match, 2 are parked (the constructor matched during
chunk_45, #46).

## The settings

Not GCC 2.95.2, the default for the code past chunk_12: the first
functions matched only with GCC 2.91.66, `-G8` and split addresses, as
chunk_03 to chunk_05 (an array's address is built with `lui`/`addiu`
before the index is added, in `CModule::SetDisplay`). One small global,
`gGameMenuTextBufLast`, the last byte of a text buffer (`langimg.chunk_23_*`).
So 2.91.66 code goes on past chunk_12, with its settings changing from
file to file.

## The class

As in chunk_03, the class is a struct (`Named`) and its methods plain
functions: the constructors and destructor set the vtable pointer
themselves, and virtual calls go through a `VtEntry` table (`VCALL`,
`VCALL1`). Many of its methods are the vtable's defaults: 17 of them
return 0 or 1, or nothing.

## The functions

| Function | State | Notes |
|---|---|---|
| `Scene::ResolveObjects` | matches | a scene's items' object lists |
| `Scene::BindScript` | matches | eight script handlers set by name |
| `CModuleGameMenu::Frame` | matches | the menu's frame by mode: the scene's pointer read before a store, the void method calls (Group 2d, wave 4) |
| `Scene::PlaySound` | matches | a sound from one of two tables |
| `__7CModule` | matches | the constructor: its zeros as one chained assignment (found with the permuter, during #46) |
| `_._7CModule` to `CModule::Draw` | match | the destructor, the states, the name, flags, the default virtuals |
| `GameMenuOptionKey` | matches | a scene event: a name compared, two lists started |
| `CModuleGameMenu::ClearKeys`, `CModuleGameMenu::SetTextNamed` to `CModuleGameMenu::HideEntry`, `_._15CModuleGameMenu` | match | entries by name, their text and flags, varargs wrappers, a subclass's destructor |
| `CModuleGameMenu::EntryFormatV` | matches | an entry's text from a format, cut to its room |
| `__15CModuleGameMenu` | matches | the subclass's constructor (wave 3) |
| `CModuleGameMenu::SetupScene`, `CModuleGameMenu::Create` | match | the stage's numbers from the settings; a sound bank |
| `CModuleGameMenu::Start` | matches | the stage's setup, its two tables (wave 3) |
| `CModuleGameMenu::InitScene` to `CModuleGameMenu::Draw` | match | the stage's start, its sounds, virtual calls, the destructor's cleanup |

- **Old-style varargs.** `CModuleGameMenu::SetText` and `CModuleGameMenu::SetTextNamed` store their
  last named argument to its home slot twice (as varargs, and because its
  address is taken) and pass `&c + 1` on: the list started from the last
  named argument's address, `(char *)&c + sizeof(c)`; `__builtin_next_arg`
  stored only once.
- **`new` evaluates its destination first.** `o->m_A0->m_15C = new
  int[21]` reads `o->m_A0` before calling `__builtin_vec_new`, as the
  original does; written as a call to `__builtin_vec_new`, the call came
  first.
- **A `u16` result is the caller's cast.** `CModuleGameMenu::LoadFonts` masks
  `NameListFind`'s result with `andi 0xFFFF`: declared to return a `u16`
  GCC trusts it's already masked, so the function returns an `int` and the
  caller casts.
- **A result set after a call.** `CModuleGameMenu::DisplayOff` keeps its result in a
  temporary, so it can't be live across the first call: `int v =
  VCALL(...); int r = 0; if (v) r = ...;`.

## Near-misses and large functions pass

- `Scene::BindScript` (314 instructions) matches, newly written: eight of the
  script's handlers (0x2C-byte entries at the scene's 0x74, now `Handlers23`)
  found by name and given their function and the scene, then four calls.
  The lookup is an inline function with its own result set to 0 and a
  `break` when found, and it is called with `&s->m_74` at each call: with
  the table's address in a local passed to the eight calls, GCC kept one
  copy where the original has two (311 instructions built, against 314).
- `CModuleGameMenu::Start` goes from 20 to 13 off with `gGameSound` declared small
  (`extern int`, copied through a cast) so its address is one `la`, as the
  original's, and to 5 with `CModuleKeep::Start` declared with its second
  argument (chunk_25 defines it with two; the original passes `a` on in
  `$a1` and saves it after the call); left: the vtable's and the stage's
  loads in other temporaries.

## Group 2, wave 2

- `Scene::PlaySound` matches: -1 in a local set before the first test (`int
  none = -1;`, compared in both tests), and a `do { } while (0)` around
  the last test and its call, which gives the two values (-1 and the
  first table) the original's `$v1` and `$a3`. A workaround, from the
  permuter; with either change alone it stays 6 or 7 off.
- `CModuleGameMenu::EntryFormatV` from 6 to 4 off: the text buffer through a small alias
  (`extern char D_800CAB78_la __asm__("gGameMenuTextBuf");`, `buf =
  &D_800CAB78_la;`), so its address is one `la` into the saved register
  as the original's. Left: the two `strncpy`s cross-jump one instruction
  later than the original's, which loads the room's length into `$v0`
  and copies it to `$a2` in the `j`'s delay slot. One `strncpy` with the
  source and length in locals was worse (27 off); the length as `u8`,
  `u32` or `short`, the same; a 10-minute permuter run found nothing.
- `__15CModuleGameMenu`'s -1: `GameMenuKeys::Init` and `CModuleKeep::CModuleKeep` declared
  returning a value didn't help.

## Group 2, wave 3

`__15CModuleGameMenu` matches with two changes, both needed:

- `o->m_168 = -1;` written after the zeroed fields, not with the other
  three -1s. The stores are independent, and the scheduler puts it back
  where the original has it, but the -1's pseudo is then born later and
  the vtable table's address (`gGameMenuPadHandlers`) is scheduled before the -1s,
  as in the original. A script moving each statement of the block to
  every other place (272 orders) found it; it left the 0x12 and the
  table's address in each other's registers (5 off).
- `gGameMenuPadHandlers` declared unsized, `extern int gGameMenuPadHandlers[];`: that swapped
  them back.

`CModuleGameMenu::EntryFormatV` (4 off): an inline `strncpy` helper (for the parameter
copy) didn't change anything, and one shared call with the source and
length in locals (`src`, `len`, with `src = buf` before the test or
not) was 27 to 40 off. A 10-minute permuter run on the shared-call form
went from 535 to 320 and found nothing exact.

`CModuleGameMenu::Start` matches with `CModuleKeep::Start` declared returning `int`
(chunk_25 defines it `void`): with `void`, the stage's and the vtable's
first loads took `$v0` and `$v1` where the original has `$v1` and `$a2`
(5 off). Found by the tooling group's `tools/sweep.py ret`; a stage
pointer in a local, the declarations' order and the vtable entry in a
local hadn't moved them. No other function in this chunk calls it.

## Group 2c, wave 4

`CModuleGameMenu::EntryFormatV` (4 off) again: the original's first branch loads the
room's length into `$v0` and copies it to `$a2` in the `j`'s delay slot,
so the `addiu $a2, $a2, 1` and the call cross-jump with the second
branch's. Tried, all 4 off or worse: the length as `unsigned char`,
`unsigned`, `short` and `unsigned short`; `len++` before the call;
the test as `!(len = d->m_len)`, `len == 0`, `len != 0` around the call
and a `goto` to the return; the length again as `d->m_len` in the call
(4), or in the test (23, the copy gone); one call after the branches with
the source and length in locals (27); a 15-minute permuter run (the
length read as `d->m_len` in the test and the call, 23 off but a lower
score).

`CModuleGameMenu::Frame` (621 instructions, untouched before) is written and
parked: the menu's frame by the scene's mode (mode 0: a key's record
started, the cue's time run down, the handlers of kind 12 set; mode 4:
the menu entered; mode 6: the keys read, back or a choice, then all
fourteen cleared), then the scene's flag 0x40 from the state, a sound
for the names' first entry and the object's peer flagged. 576 off, but
nearly all of it is one instruction out of place from the start: the
original loads the scene's mode in the delay slot of the `m_64` load,
before the store to `m_04` (into `$a1`), where GCC loads it after the
store (into `$a0`) in every order of the statements tried; with
`-fno-gcse` that part comes out right (and the rest further off). What
the original's shape needed: the cases in the order 0, 4, 6; the keys as
C++ references (`int &k34 = k->m_34;`, thirteen spilled pointers in the
original's stack order); the scene's reset as an inline whose four flag
clears go through `Bit23(n)` (four `and`s); a second pointer to the
names (`names = v`, the one tested, kept on the stack); the flag 0x40 from
a local set to 1 when the state is 1 or 3; `gGestionMoto` small (added to
the chunk's `--small-externs`, `%gp_rel` in the original). `Named` got
the list at 0xA8, the records at 0xB0 and `m_130`, `m_140` became
signed (`lb`), `NamedOwner` its vtable and fields to 0x494, `Scene` its
`m_04`.

### Group 2d, wave 4

`CModuleGameMenu::Frame` matches, from 576 off. The instruction out of place at
the start wasn't the scheduler's: global CSE's PRE kept the scene's
pointer, loaded for the mode's tests after the store to `m_15C`, in a
register from the start to the flag 0x40 at the end (the switch's
default path has no store in between), which moved every register
after it. Read into a local before that store (`Scene *b = o->m_A0;
o->m_15C = 1; if (b->m_A90 == 1 || ...)`), its value dies at the store
for GCSE (a store kills every load in 2.91.66's gcse), the end reloads
it and it was 234 off. Then two shapes: mode 6's `k30` branch as
`quit = 1; gSettingsRestartMenu = 4;` (in the other order its tail is
cross-jumped with the `k14` branch's `gSettingsRestartMenu = 6; quit = 1;`), and
the flag 0x40's scene pointer a local read before the state's test (16
off, only the four virtual calls' registers). The virtual calls whose
result isn't used are through a `void` function pointer (`VCALL1V`):
returning `int`, the function pointer takes `$v0` and the vtable `$v1`,
the original's other way round. The record's flag at the end is a word
(`lw`/`ori`/`sw`: `*(u32 *)p->m_14 |= 1`).

## Group 2j

`CModuleGameMenu::EntryFormatV` matches. The empty room's test is an `if`/`else` around
the first `strncpy`, with the length read from the entry each time:

```c
if (d->m_len != 0) {
    strncpy(d->m_text, D_800C4F78, d->m_len + 1);
} else {
    return ent;
}
```

With `int len = d->m_len; if (!len) return ent; strncpy(..., len + 1);`
the tested length took `$a2` (global alloc's preference from `len + 1`).
With `if (!d->m_len) return ent;` and the read repeated in the call, the
test's load and the call's were not merged (2 off when aligned, but the
call's `lbu` repeated). As an `if`/`else`, the call's read is CSE'd into
a copy of the tested register (`$v0`), and cross-jumping shares the
call's `lw`/`jal`/`addiu` with the other branch, as in the original.

## Group 3ae (workarounds reviewed, none removed)

- `Scene::PlaySound`'s `do { } while (0)` around the last test: without it the table and the -1
  swap `$v1`/`$a3` (6 off); a literal -1, `const int`, `none` declared first, swapped compares,
  one `if (a && b)` block, `if (s == -1) return;`, a pointer to the chosen entry: 6 to 20 off.
  Kept.
