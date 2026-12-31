# The game's chunk_29: a race's players and its menus (#30)

What a race's game object (`Game29`) does for its two players:
- each player's state (`m_430`), picked from their bike's flags;
- a choice stepped back on a press;
- the players set up from tables;
- a scale's length and a value placed on it.

Around them:
- the menus' items set up through chunk_25's varargs item function;
- a file's path built (`"Data\Final\"`, a name from a table, `".bs"`);
- a global object constructed once;
- the destructors of classes on `Cobjet` and `CName`;
- functions that return 1.

One file, `src/langimg/chunk_29.cpp`, 0x8004B4B0-0x8004D560.

31 functions: 26 match, 5 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, eleven
small globals.

## Notes

- **The scalar declaration, again.** It fixed four things here (chunk_47
  has the technique):
  - two vtables (`extern int gCNamedVtable;`, used as `&gCNamedVtable`): the
    destructors loaded them into the right register;
  - the global object's two vtables;
  - the menus' item table (`&gMr3ModuleRunner`), whose address the original
    computes anew for each call instead of keeping it;
  - the path's buffer and its table of names.
- **A string copied from the data.** `Track::PictureFileName` copies `"Data\Final\"`
  with a 12-byte `memcpy` from the string's symbol (a block move through
  address registers). It matched with the buffer declared a scalar and
  its address taken into a local first (`char *b = &gTextWork;`), the
  `memcpy` naming the symbol itself.
- **A callee's result returned.** `CModuleMr3::RaceNext` stores 1 through `$v1`
  because `$v0` holds `Race::Start`'s result, which it returns.
- **Destructors by hand.** The classes' destructors set their vtable and
  call the base's through `asm`-labelled declarations (`_._6Cobjet`,
  `_._5CName`), as chunk_03 does.
- **One exit, and a `do { } while (0)`.** `CModuleMr3::CameraChooseMode` decides a
  player's state in three ways. Written as one `if`/`else if` chain with
  a single `return r`, its blocks came out in the original's order. Its
  registers then matched with the last test inside a `do { } while (0)`
  (the permuter; a workaround, marked at the use).
- **`CModuleMr3::SetCameraView` (fifth pass).** The view mode's clamp is written with
  its default first, `if (c >= 0) { m = 5; if (c < 6) m = c; } else m = 0;`
  (as an `if`/`else if` chain the compares came out in another order), the
  player, the index and the run read in that order, and the modes as a
  `switch` whose mode 1 falls into mode 0 and mode 0 into the default.

## Group B, more functions

- **`CModuleMr3::CameraRearView`** (a camera behind its bike, turned half a turn) is
  written and parked, 33 off. Its frame (0x90, an unused 0x20 at 0x10 the
  original reserves too), its slots and its calls are the original's: the
  half turn and the product in an inline function (their addresses
  recomputed, #289's finding), `&w`, the view's translation and the
  position kept in saved registers, the sine and cosine read before the
  view, the offset set through `SetVec29`. Left: the product's matrix and
  `w` share the slot at 0x30, and GCC merges the two addresses, building
  it in `$s1` early (and addressing the angle through it).

## The functions

| Function | State | Notes |
|---|---|---|
| `Race::PostModules` | parked | the race's seats: a constant's register |
| `CModuleMr3::RaceQuitToMenu`, `CModuleMr3::RaceNext` | match | the menus' items set up |
| `Track::PictureFileName` | matches | a file's path |
| `Track::DrawRecords` | parked | the course's records shown: the loop's registers (257 off) |
| `RaceSlotsStaticInit` | matches | a global object constructed once |
| `TrackMemScale` | matches | a value placed on the scale (wave 4) |
| `TrackMemSize` | matches | the scale's length, `Len29` (wave 4) |
| `ModuleSlotsOwner::End` to `ModuleSlotsOwner::Load` | match | return 1 |
| `_._12CobjetVFonts` to `CNamedDelete` | match | destructors |
| `CModuleMr3::SetPlayerEntry` | matches | a player given a bike |
| `CModuleMr3::CamerasReset` | matches | both players set up |
| `CModuleMr3::SetCameraAngles`, `CModuleMr3::SetCameraDistance` | match | a player's values set |
| `CModuleMr3::CameraPrevView` | matches | a player's choice stepped back, unless their bike is busy |
| `CModuleMr3::SetCameraView` | matches | a player's view mode set |
| `CModuleMr3::CameraDefaults` | matches | a player set up from tables |
| `CModuleMr3::CamerasUpdate` | matches | a flag cleared on both players |
| `CModuleMr3::CameraModeFromBike` | matches | a player's state from their bike |
| `CModuleMr3::CameraChooseMode` | matches | a player's state on a press (a `do { } while (0)`) |
| `CModuleMr3::CameraTrack` | matches | a player's camera target, or the identity |
| `CModuleMr3::CameraObject` | matches | a player's view from their current object |
| `CModuleMr3::CameraAtPoint` | matches | the player's view turned by the camera's angles, its eye placed |
| `CModuleMr3::CameraBody` | matches | the same from a followed body |
| `CModuleMr3::CameraRearView` | matches | a camera behind a bike (group 2, wave 4) |

## Fourth pass

- `CModuleMr3::CameraObject` (a player's view: from its current object's matrix, or
  through the object it targets) matched with its translation copied
  field by field (all three loads, then the stores) into a local, and the
  scene's objects table read into a local before the index's test.
- `CModuleMr3::CameraTrack` (the camera's target found through chunk_61's
  `TrackCamAtPoint` or `TrackCamNearest`, else the view reset to the identity)
  matched with the result set after the call (`func(...); r = 1;`, chunk_36's
  case): set before it, GCC put the `1` before the arguments.
- `CModuleMr3::SetPlayerEntry` (a player given a bike: the bike's player and its time
  set, a text with its number) is parked 2 off: the original adds the
  player's index to `g + 0x470`, GCC adds `0x470` to the index first; with
  the base read into a local first the order comes right but -1 and the
  pointer swap registers (8 off).
- The chunk now includes `psyq.h` (`MATRIX`) and has its own `Vec29`; the
  bike, the run and the game got the fields these use.

## Group B follow-up, continued

- `Race::PostModules` written and parked (150 off, most of it a shift): the
  race's five seats (`gGameSeats`, 8 bytes each: a colour byte and a kind,
  1 a player, 3 the computer's, 2 a ghost) filled by the mode `gGameMode`
  (a jump table) and the player count `gGameTwoPlayers` (a `switch`), the
  colours from `gGameP1Bike` plus 1 or 8 times `gGameBike`, then three
  `ModuleRunner::Post` calls. The counters are initialised after the calls.
  Left: the original keeps the constant 1 in a saved register across
  `Race::TrackKind` for the player count's compare, which shifts everything
  after it by one instruction. A permuter run found only changes to the
  meaning.

## Group B near-misses

- `CModuleMr3::SetPlayerEntry` matched (from 2 off): the player's bike index is read
  through an inline accessor returning the race's picks array
  (`Picks29(g) + i`), so the array's address is a value of its own and is
  computed before the index is added, as the original does; written as
  `&g->m_470[i]` (or `g->m_470 + i`, or a byte offset) GCC adds 0x470 to the
  index first.

## Group 2

`CModuleMr3::CameraAtPoint` matches with chunk_17's recipe for turns (see "Stack
addresses kept or recomputed" in matching_techniques.md): the original
rebuilds the turn matrices' addresses at each call and keeps `&v`,
`&out.t` and the eye's address in saved registers. That is
- an inline `View29(p, &a, &out)` with the two angle vectors and the
  second matrix as its locals (reading `p->m_144` and `p->m_140` itself,
  so the second is loaded after the first call; passed as arguments,
  both were loaded first), the first matrix `a` the caller's;
- the translations added in the caller through an accessor,
  `VecAdd(MatTrans29(&out), MatTrans29(&a))`, which keeps
  `&out.t`;
- the eye in an inline `Eye29(&out, off, MatTrans29(&out), &v, pe)`
  with its vector `w` local, and the result's address in a pointer
  local `pe = &e`.
Before that it was 67 off with the matrices' code in the function or in
other inline splits, and a permuter run found nothing.

`CModuleMr3::CameraBody`, the same view from the body the player follows (two
turns, then the eye and the aim raised by the view's height, or a text
box when there is no body), is written the same way and parked 6 off:
both turns and their translations in one inline (`Turn2_29`), whose
locals then get the original's four slots; the body's position read into
three ints and stored to two vectors; `px = &x` for the vector the
original keeps in `$s3`. Left: the bodies' array's address (the original
shifts `i` first and adds it to `g + 0x474`; an accessor gives the add
but not the order) and the two copies of `g + i * 4` with `$v0` and
`$v1` swapped.

### Group 2, second pass

`Track::DrawRecords` (the course's records: five times with their names and the
best lap, drawn between the display's virtual calls) is written and
parked. The calls, the strings, the colour changes (an inline that sets
`Font::s_colour` only when it differs) and the stack slots are the original's;
the display's no-argument calls and its one call taking 0 need two vtable
entry types. Left is the record loop: the original steps two pointers (the
time at +4 and the name at +8, in `$s4` and `$s3`) and keeps `y` in `$s0`;
GCC keeps one pointer and an offset for the other, spills that base, and
the three extra instructions shift everything after (257 off). Written
with the two pointers explicitly the pointer registers are right, the
rest not (276 off); a record pointer was worse, and a 15-minute permuter
run found only noise.

`CModuleMr3::CameraBody` stays parked at 6 off: a 15-minute permuter run found
nothing.

## Group 2, wave 2

`CModuleMr3::CameraBody` matches. Two changes:

- Its call to `Matrix::RotationY` had no declaration. cc1plus 2.91.66 only
  warns about that ("implicit declaration of function `int
  Matrix::RotationY(...)'"), and the implicit declaration returns `int`.
  Declared `void`, as chunk_30 and chunk_33 have it, the two copies of `g
  + i * 4` took the original's `$v0` and `$v1`.
- The bodies' array's address: `int k = i << 2; u8 *b0 = (u8
  *)g->m_474; pb = (Body29 **)(b0 + k);` shifts first and adds the index
  to `g + 0x474`, as the original. `g->m_474 + i` added 0x474 to the
  shifted index, an accessor shifted after the add, and with the shift
  inline the add came before the shift.

## Group 2, wave 4

`CModuleMr3::CameraRearView` matches (33 off before). The half turn's two matrices
are the caller's, in a block around the call, passed into `Turn29`; its
angle is a local of a small inline of its own, `Rot29(r, 0x800)`; and the
product's copy back into the view's matrix is the caller's (`p->m_00 =
out;` after the call). With the matrices as `Turn29`'s own locals the
product's address was merged with the copy's into `$s1`; with the angle
in `Turn29` (or passed in) its address went into a pseudo and the angle's
`vy` was stored through it. Each address is now computed straight into
its argument register, as the original does
(docs/matching_techniques.md, "Stack addresses kept or recomputed").

## Group 2b, wave 4

`TrackMemSize` and `TrackMemScale` match, both through one `Len29`
(`TrackMemSize` is `return Len29(o);`). The column's address the
original copies from register to register (the "inlines passing it on")
is one small inline, `W18_29(o, k)` for `m_18[k] * 31`, written second in
its sum: `(o->m_08[k] * 15 + W18_29(o, k)) * 4 + ...` (the decomp-permuter
found an inline for a term; which term and where took a few tries). The
weighted sum comes before the start (`Base29`), and the doubling is
`(k ? t * 2 : t) + b` (an `if` with two returns branched the other way).
In `TrackMemScale` the value's offset is its own statement, `x -= b;`,
before the division (as a local `d = x - b` it came one instruction
short).

## Group 2h, wave 4

`Race::PostModules` from 150 to 144 off: the seats' table `gGameP1Bike` declared
8 bytes long (`extern u8 D_800D5F50s[8] __asm__("gGameP1Bike");`, read
through a cast to `u8 (*)[4]`), as -G8 small data GCC adds the index
before the table's address. The constant 1 kept in a saved register by
the original is still the main difference. The same on `Track::DrawRecords`'s
two record tables (257 to 252) made it two instructions longer, so it
isn't kept.

## Group 2i, wave 4

`Race::PostModules` from 144 to 100: the seats' store in the loop in a
`do { } while (0)` (`tools/sweep.py dowhile`).


## Group 2j, greedy sweep by aligned count

`tools/sweep.py` run greedily (dowhile, swap, split; keep the best, sweep
again) with each variant scored by its *aligned* difference (difflib over
the two instruction lists, branch offsets ignored) instead of by position:
a variant one instruction longer reads as hundreds off by position while
it is closer. Counts are position / aligned, before -> after.
Swaps that moved a store or a read across a call it feeds were dropped
(checked against the original's order).

- `Track::DrawRecords`: 257/104 -> 271/58, the `Font::DrawText(font,
  b->m_04[i].m_name, 0x1E, y)` call in a `do { } while (0)`.
- `Race::PostModules`: 100/79 -> 212/65: the `gGameSeats[i].m_00` store in a
  `do { } while (0)` and `n1 = 1` after `gRaceArgsLaps = 1`.

### Second batch

- `Track::DrawRecords`: 271/58 -> 267/53, `ShowPicture` (defined `void` in
  chunk_72) called as returning an `int` through an alias.

## Group 2l, wave 4

`tools/try_func.py --fields`: the same counts for both parked functions.

- `Race::PostModules`: 212/60 -> 61/52. The constant 1 the original keeps in
  `$s0` across `Race::TrackKind` is a local set before the call (`one = 1;`)
  and stored by the first switch's case 0 (`n1 = one;`): the switch's
  compare with 1 then takes that register (and the shift of everything
  after it is gone). With `one` unused the 1 is made again. The three
  loops' counts are all taken before the first loop (`int k1 = n1 - 1, k3
  = n3 - 1, k2 = n2 - 1;`, the original's order), 60 to 52 aligned;
  decrementing `n1`..`n3` in place, in any order, or `while (n-- > 0)`
  loops are worse (71 to 78).

### Second batch

- `Race::PostModules`: 61/52 -> 12/10, registers only.
  - A greedy `tools/sweep.py` pass put `i = 0;` and the first loop's
    store in `do { } while (0)`s (32 aligned). The first one is dropped
    again later.
  - `m = 8;` is set before the test, with `m = 1` on its true branch: the
    original sets 8 in the delay slot.
  - The kinds' four loops store through the seats declared 8 bytes long
    (`extern Seat29 D_800D5E48s[1] __asm__("gGameSeats")`, as the
    colours' table already was), so GCC shifts the index before it adds
    the table's address, as the original does (15 aligned).
  - The colours' loop: the original loads `gGameBike` again in every
    pass, where GCC hoists `m * gGameBike`. That load is now read through
    a volatile, a workaround noted at the function (10 aligned). Reading
    it from the seats' table seen as ints, or stepping pointers through
    the seats or the colours, doesn't do it.

## Group 2m, wave 4

- `Race::PostModules` matches. The colours' loop has a counter of its own
  (`int j`): with the `i` of the three kinds' loops, `i`'s pseudo took
  `$a0` (its weight from all four loops) and the loop's two
  strength-reduced pointers came after it, the three the other way round
  from the original's (12 off, 10 aligned, to 2). The last two: the seats'
  table seen 8 bytes long in that loop too, as in the kinds' loops (the
  `%hi` then goes straight into the pointer's register). The two tables are
  now declared 8 bytes long once (no `__asm__` aliases). The volatile read
  of gGameBike stays (a workaround: the original reloads it in each pass;
  the plain read is hoisted, 57 off).

## Group 2n, wave 4

- `Track::DrawRecords`: 267/51 -> 261/10 (position / aligned).
  - The text's y is `i * 10 + 0x5B` at both calls, not a variable of
    its own stepped by 10. GCC strength-reduces it, and its start then
    comes after the loop's hoisted constants (`$fp`, `$s7`), as in the
    original (52 to 48).
  - The drawing state's vtable entries (`VtE29`, `VtE29a`) return `int`.
    Declared `void`, each of the ten calls had the function pointer and
    the table in each other's registers (48 to 10).
  - The `ShowPicture` alias returning `int` is no longer needed.
  - Left: the records' table's `lui` goes into the `bne`'s delay slot
    (the original leaves a `nop` there and reads `gGameTrack` first; it
    is two instructions longer). And the `-1` of the time's test and the
    last two formats' `%hi`s are in `$v0`/`$a1` where the original has
    `$t0`. None of these change it: indexing through `+`, a ternary, a
    `switch`, the index in a local in each arm, the table chosen into a
    pointer before one index, one `sprintf` with a ternary or a format
    local (12 aligned, 3 instructions short). A greedy sweep found
    nothing.
- `Race::PostModules` (side task: the volatile read of `gGameBike`): no
  natural form found, so the volatile stays.
  - The loop written with `goto` and two pointers stepped by hand keeps
    the load in the loop (loop.c doesn't see a loop, so it hoists
    nothing), but `$v0` and `$v1` swap in the body (9 off). The `goto`
    is no less a workaround than the volatile.
  - Seats and `gGameBike` as one struct (the same base, so the store
    may alias the read): the load stays in the loop, but GCC folds its
    address into the hoisted base (`lw 0xEC($t0)`, 13 aligned).
  - Other orders of the product, temporaries, and `n1 > j` give 9 too.
- `Track::DrawRecords`, the `$t0`s: an extra `t` argument to the two last
  `sprintf`s (as if the format took it) makes `t` the known `-1` there,
  set again in `$a2` (11 aligned).

## Group 2o, wave 4

- `Track::DrawRecords` (10): the record table's address with the index first
  (`gGameTrack + gGameRecords`, or as a byte offset either way round)
  gives the same code: the `lui` still fills the `bne`'s delay slot.
  The original's first instruction there sets `$v0`, which the branch
  reads, so reorg can't move it and leaves a `nop`.

## Group 2r

- `Track::DrawRecords`: 261 off by position (10 aligned) to 7 (7 aligned). The
  two records tables are declared small through asm labels, so each
  address is one `la`. That kept the `lui` out of the `bne`'s delay slot,
  and the arms then came out as the original's (6 off). The chunk is now
  built with `-fmove-all-movables`, and every other function still
  matches. With it the -1 and the two formats' `%hi` come out in `$t0`, a
  reload register, as the original. Left: `i` and the names' pointer swap
  `$s2`/`$s3`. sched1 puts the seven hoisted constants between `i = 0`
  and the givs' inits, so `i` lives 82 insns against the pointer's 70
  (9 and 8 references). No change from: `do`/`while` forms of the loop,
  `i = 0` set apart from the `for`, `if (i < 1)`, the name or the time
  through byte offsets, or `do { } while (0)`s around the counter's
  other uses. With `i = 0` before `VCALL29A` it was worse (231).

## Group 2s, wave 4

- `Track::DrawRecords`: 7 to 5 off (7 to 3 aligned). The names' pointer as a
  variable of its own, set in the `for`'s init after `i = 0` and stepped
  by a record's size with `i`: `i` and the pointer then take the
  original's `$s2`/`$s3`. Left: the pointer's `addiu $s3, $s6, 8` is
  scheduled right after `i = 0`, where the original sets it last, after
  the time's giv (as the giv version does). The original's order says
  the pointer is a giv there too, with a lower priority than `i`'s. No
  change from: `i <= 4`, `++i`, `register int i`, the name as `&...
  m_name[0]` or `(char *)&...m_time + 4`, the time through the name's
  pointer, sweep's swap/dowhile/split. Worse: the time as a stepped
  pointer too (6 aligned), the name's pointer set before the
  `Font::s_flags` block (228), the `do { } while (0)` around the first
  call dropped (7 aligned).
- Why the giv form loses: references are weighted by loop depth, and the
  names' giv is used in the first call, inside the `do { } while (0)`
  (depth 2 in the loop): init 1 + use 3 + step 4 = 8. Used at depth 1 it
  would have 7, and `floor_log2(7) * 7 / 70` is below `i`'s `3 * 9 / 82`
  (`i` would take `$s2`). Without the `do { }` the frame grows by 8 (31
  aligned); the name read into a local before the `do { }` is copy
  propagated back (7); `if (!i)` in a `do { }` as well is 27 aligned.

## Group 3ae (workarounds reviewed, none removed)

- `Race::PostModules`'s volatile read of `gGameBike`: the plain read, the store through a walked
  `Seat29 *` and colour pointer, a pointer to the word, and the word declared `int[1]`/`int[]`
  and read as `[0]` (the array-element form of "A scalar global's read moves past struct
  stores") all hoist the load and the product (88 off). Kept.
- `CModuleMr3::CameraChooseMode`'s `do { } while (0)` around the last test: without it `r` and `b` swap
  `$s2`/`$s3` (10 off; `r`'s register is CSE's 1 for the `== 1` test); `b` or `r` declared in
  another order (8), `b` as a `?:` (98), `return 0`/`return 1` for `r` (83). Kept.

## Group D3

`Track::DrawRecords` (5 off, 3 aligned, unchanged). The name read as
`b->m_04[i].m_name` in the first call (no `nm` pointer) gives the
original's preheader order with only registers off (7 off, 0 runs): the
counter `i` and the name's strength-reduced pointer swap `$s2`/`$s3`.
`tools/regprio.py`: the pointer has 8 references over 70 (3429), `i` 9
over 82 (3293), the display `d` 3568; `i` needs to land between. A `do`
around `if (!i)` gives `i` 10 references (3658) and it passes `d` too;
`i = 0` moved earlier, the loop as `do`/`while`, the pointer's copy
outside the `do`, `if (i == 0)`, `t` read in a `do`: no change or worse.
The permuter (20 and 25 minutes, both bases) found nothing.

## Group D3b

`Track::DrawRecords` matches (from 5 off, 3 aligned). The name read off
`b->m_04[i]` (no `nm` pointer), its address alone in the `do` (`do { n =
b->m_04[i].m_name; } while (0);`) and the call after it. The `do` keeps
CSE from sharing `i * 12` with the time's address, so loop gives each
field a pointer of its own (without any `do`, the time is read as `b + 4`
plus a reduced `i * 12`: 31 aligned). Around the whole call it also
weighted the name's pointer and the call's other arguments a loop deeper:
the pointer (8 references) outranked `i` and took `$s2`. Around the
address alone, the pointer has 7 and goes below `i`. Tried before that:
`i = 0` earlier in the block (duplicated into the font-mode `if`'s arms),
the `do` around the second call or the time's read (the time's giv not
reduced), the y in a local: 7 to 37 aligned.
