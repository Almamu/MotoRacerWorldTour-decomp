# The game's chunk_47: a replay recorder, sounds, static objects (#48)

A replay's recorder: an object with a bit stream at 0x08 and two
histories of five vectors (positions at 0x34, angles at 0x70), frames
written to the stream and read back. Around it: five sound entries
(`gSfxMotoSounds`, 124 bytes each) and their volumes, the static objects'
construction, sines and cosines from the 4096-entry table, and small list
helpers. One file, `src/langimg/chunk_47.cpp`, 0x8006F29C-0x8007142C.

39 functions: 35 match, 2 are parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, six small
globals, `-fmove-all-movables` (for `TrackSection::Walk`'s loop constant; the other
functions don't change with it).

## Notes

- **Tables as scalars.** Several tables are read with the index's shift
  before the address's `lui`, and some addresses land in the registers an
  unsplit `la` would give. Declaring the tables scalars (`extern short
  gSfxVolumes;`, used through `&gSfxVolumes` and byte offsets) matched
  `SfxStopRace`, `SfxBikeUpdate`, `SfxSetVolume` and `SfxStaticInit`
  (whose two vtables are scalars too). `SfxGetVolume` matched with the
  shift written out.
- **Sines and cosines.** `TrackPathPoint::Edges` reads both through inlines
  (`Sin47`, `Cos47`, found by the permuter): two address computations of
  one entry. `TrackPathPoint::Ahead` reads them straight into two locals.
- **A loop that isn't rotated.** The list search (`TrackSection::FindLink`)
  matched only as a `goto` loop.
- **Static construction.** `SfxStaticInit` builds `gSndWorld` (two
  arrays of elements with empty constructors leave empty count-down
  loops, matched with a dead pointer stepped inside) and the five
  entries (two base constructors, two vtables, an init).
- **Vectors read first.** The recorder's reset and its histories copy
  vectors with all three loads before the stores (`VecCopyL`); a local
  zero vector copied in leaves dead stores on the stack
  (`ReplayPath::Reset`).
- **The bit stream.** Frames are written with a presence bit per part and
  values through a varargs writer that takes the bit widths to try
  (`BitStream::WriteVar(s, v, 4, 7, 10, 0x20, -1)`); reading back matched with
  `o->m_08` named at every call.
- **`void` callees.** chunk_68's vector functions return their
  destination, but the history functions matched with them declared
  `void`.

## The functions

| Function | State | Notes |
|---|---|---|
| `BikeSounds::Update` | matches | a bike's sounds each frame |
| `SfxRestartRace` to `SfxSetListener` | match | the entries' init and calls, an entry started near or far, a camera set |
| `SfxSetOutput` | matches | a mode's two setups |
| `SfxSetVolume`, `SfxGetVolume`, `SfxAddVolume` | match | the volumes (0 to 63) |
| `SfxStaticFini`, `SfxStaticInit` | match | the static objects' construction and destruction counts |
| `ReplayPathInit` to `ReplayPath::Rewind` | match | the recorder's constructor, destructor, sound calls, copy and reset |
| `ReplayPath::WriteFrame`, `ReplayPath::ReadFrame` | match | a replay frame written and read back |
| `ReplayPath::Record` | matched (group D23c) | the recorder each tick: the original saves `$s5`, unused (a block move's fourth scratch) |
| `ReplayPath::Play` | matches | the replay player: frames read to the time reached, position and angle interpolated (group 4p) |
| `ReplayHist::FromDiff`, `ReplayHist::FromValue` | match | a history pushed, by sums or by differences |
| `TrackPathPoint::Edges`, `TrackPathPoint::Ahead`, `TrackPathPoint::Dir` | match | points along an angle, a distance along it, its sine and cosine |
| `TrackSection::Point` to `TrackSection::IsBehind` | match | a list's elements, a key searched for |
| `TrackSection::Walk` | matches | a walk along a list's points to the one level with a position (group D4) |

## Group B large functions, third pass

`BikeSounds::Update` matches. Each frame it sets a bike's sounds:

- the listener (the camera or the bike's model);
- the engine (`BikeSoundB::Update` or `BikeSoundA::Update` by the game mode);
- a landing scaled by the fall's speed;
- the one-shot sounds (`Play47`);
- the bumps, skids and wind (the wind is a looping voice kept at the
  entry's 0x78).

The new structs are `Bk47`, `Mdl47` and `Mode47`, and `World47` and
`Ent47` gained the fields used here. Everything matched quickly except the
bump's volume. There the original masks the byte at 0x5C again
(`andi 0xFF`) before doubling it. That needed two things:

- the strength computed in an inline helper that takes a `u8`;
- the hard-bump test written as a fresh signed read, `(s8)m->m_5C < 0`,
  not a cast of the local.

With one local doing both jobs, GCC dropped the mask (4 off). The
permuter found the re-read.

## Sixth wave, group 4

- `ReplayPath::Play` (the replay player, the recorder `ReplayPath::Record`'s
  counterpart: frames read until the time reached, each pushed through the
  histories, then the position interpolated with `MULSHIFT` and the angle
  with the GTE's `gpl`, the difference wrapped to +-0x800 first) written
  from the asm, 300 off to 210 with every call and test in order. The
  frames are `Frame47`s at 0xAC (the last) and 0xC4 (the newest); the
  position history push is `ReplayHist::FromDiff`'s body inline, the angle's a
  call. Left: the original keeps the frames' position and angle pointers
  (0xB0, 0xC8, 0xD4) in saved registers through the loop but reads their
  first word through the object (`lw 0xC8($s3)`), as when an inline's
  pointer parameter is folded by CSE and then hoisted by the loop pass.
  Written that way (a `while`) GCC hoists the position history's addresses
  instead, and with the pointers as locals (a goto loop, closer) the first
  words go through the pointers too. The angle history's words are read with
  `lw` where ours has `lhu`. No `-O2` pass switch changes the `while` form.

## Seventh wave, group 4

- **`TrackSection::Walk`** (a walk along a list's points, forward or back, to
  the one a position is level with, with `TrackPathPoint::Between` agreeing when
  asked) written and parked, 243 off. m2c can't structure it, so it's
  written with gotos in the original's block order. Each walk's entry
  tests (`done`, `r != -1`) are repeated at its bottom before an
  unconditional `j` back to the index test, the shape of a loop whose exit
  test isn't duplicated. Points about the C:
  - The two `TrackPathPoint::Between` tests at the start are one `||` expression.
    That's what gives the two copies of the position at 0x18 and 0x28,
    and the frame of 0x60: the first copy's slot is still in use for the
    second.
  - The first walk back is a `for (;;)` loop. With `-fmove-all-movables`
    (now the chunk's flag) its -1 is hoisted into `$s1`, as in the
    original. As a goto loop, its bottom test was cross-jumped into the
    entry's.
  - The other walks written as loops too lose their hoisted -1, and two of
    them (identical in the original too) came out merged, so they stay
    goto loops.
  - Left: the saved registers of `end`, `pt`, `done` and the list are
    rotated, and the other walks' -1 is loaded at each test.

## Seventh wave, group 4, second pass

`TrackSection::Walk` went from 243 off to 56. Only `pt`, `done` and the list
are left, rotated among `$s5` to `$s7`. What helped:
- **Statement order around the tests, for the delay slots.** The index
  steps come before the `done` test (`i++; if (done) goto fail;`), and so
  does `i = pt + 1` at a walk's start. The original's delay slots hold
  them there.
- **The -1 put in `pt` after the walk's entry test.** The order is
  `if (r != -1) goto out; pt = -1;`, not before it. With `pt = -1` first,
  GCC compared with `pt` at the entry too, and the saved registers came
  out rotated (233 off to 66).
- **The first walk's index and distance as their own variables.** These
  are `j` and a block-local `e`. They take `$s0` and `$v0`, as in the
  original, so `step` and `end` get `$s1` and `$s3`.
- **The "none" exit where the original has it.** `r = -1` sits at the
  first test of the forward walk (`pt == n - 1`), and the end of the
  walk's first loop jumps back to it.

Written as `for (;;)` loops, the other walks compile the same as with
gotos.

## Group 4, wave 4

`TrackSection::Walk` went from 56 off to 19. The -1 the last three walks
compare `r` with is a variable of its own (`m = -1;`), not `pt` set to -1:
`pt` is dead in those walks, so `m` takes `pt`'s register (`$s7`) anyway,
but `pt`'s own live range and references no longer include the walks', and
`done` and the list fall into the original's `$s5` and `$s6`. Left: `pt`
and `lo` swapped between `$s3` and `$s7`. Statement swaps, `do { } while
(0)` wraps, copies of the parameters, and the goto walks written as loops
(any of the three: 42 to 51 off) don't fix it.

`TrackSection::Walk` (19 off) in the same wave: `pt` and `lo` are swapped
between `$s3` and `$s7`. Global alloc's dump (`--cflags=-dlg`) gives `pt`
13 references over 174 insns and `lo` 7 over 456, so `pt` is allocated
long before `lo`; in the original `lo` must come first. The goto walks
written as loops (to weight `lo`'s references inside them), a copy of
`pt`, and a permuter run (10,000 iterations) didn't change the order.

## Wave 4, group 4 (tries, nothing kept)

- `TrackSection::Walk` (19 off): `pt` must lose `$s3` to `end` (the stack
  argument at 0x78, `regprio.py`'s pseudo 86, not `lo`: the name column is
  off by one there). `end` has 3 references over 68 insns (441) against
  `pt`'s 13 over 174 (2241). A `do { } while (0)` around the `f` test gives
  `end` 5 (1471) and changes nothing; two or more, or a statement
  expression around the calls, raise `step`, `p` and `cur` too and are
  worse (59 to 121 off); `pt` reused for the walks' -1 is the old 56 off;
  a copy of `end` in the block coalesces. A permuter run (8000 iterations)
  found nothing.

## Wave 6, group 4j

- `ReplayPath::Record` from 152 to 147 off. The parked C has the original's
  calls, copies and stack layout (the frame at 0x10, `p` at 0x28, `a` at
  0x38, the two `t`s and `sv` sharing 0x40); `VecCopyL` is right for the
  history's copies (the first load folded, the next two through the
  address kept for the call), and struct assignments fold every offset
  (no change). The angle's copy into `sv` reads the three words of
  `o->m_70.m_00` with `lw` through `&o->m_70` (the address kept from the
  `ReplayHist::FromValue` call) and stores them with `sh`: an inline reading all
  three before the stores (`SVecFromL47`); field by field, GCC narrowed
  the loads to `lhu`. Left: the original saves `$s5` (never used; its
  frame is 0x70) and keeps `&f` in `$s3` from the first scaling call,
  and its block moves use `$t5`-`$t7` where ours use `$t4`-`$t6`: one
  more value live there in the original, which none of the pointer
  locals tried gave.
- `TrackSection::Walk` (19 off, `pt` and `lo` swapped between `$s3` and
  `$s7`): the `dowhile` and `swap` sweeps change nothing.

## Group 4, wave 4o (tries, nothing kept)

- `ReplayPath::Record` (147 off, 68 aligned): `&f` in a local at the block's
  top (`Frame47 *pf = &f;`, passed to `ReplayPath::WriteFrame`) gives the
  original's frame (0x70, `$s5` saved), and `&f` is set in the first
  call's delay slot, as the original does. But `pf` takes a sixth saved
  register (the original saves `$s5` and never uses it), the object moves
  to `$s5`, and that's 82 aligned, so it wasn't kept. `&t` (sp + 0x40) is
  a pseudo in ours (`$s3`). The original computes it at each of its three
  uses. Two blocks for the two `VecSubTo` calls change nothing.
  Moving `e`/`old` before the frame's copies compiles the same (the
  scheduler puts the loads back after the block move). The original loads
  `o->m_E8`, `m_E4` and `m_E0` (`old` in `$t4`) before the frame's stores,
  so `$t4` is taken there and its block moves start at `$t5`.
  Lead: the unused `$s5` and the `&t` computed at each use could both
  come from a pseudo for `&t` that got `$s5` and was then replaced by its
  constant address.

## Group 4, wave 4o, third batch (tries, nothing kept)

- `ReplayPath::Record` (68 aligned): the history's two copies written out as
  ints in place of `VecCopyL` lose the destination pointers the original
  stores through (`$s1`, `$s2`): 86 aligned, 58 with `pf`. One `t` at the
  top for the three uses is 88 aligned (109 with `pf`). Passing
  `(Vec47 *)&t.vx` to the copies gives the same code. `&t` stays a
  pseudo in `$s3` whichever way: the original computes it at each of its
  three uses.

## Group 4, wave 4p

- **`ReplayPath::Play` matches** (123 aligned before), no workarounds. In
  order of what each took off (aligned):
  - the frames' fields passed to the inlines as their own addresses
    (`Prev47(o, &o->m_AC.m_04, &o->m_C4.m_04)`, `Push47(&o->m_34,
    &o->m_C4.m_04)`, ...) instead of pointer locals set before the loop,
    which are now set after it: the loop hoists the inlines' parameters
    into `$s6`, `$s4` and `$s5`, and CSE, which saw each parameter set
    from `o + 0xC8` in the same block, reads the first word through the
    object (`lw $v1, 0xC8($s3)`) and the others through the pointer, the
    original's mix;
  - the angle's three steps as inlines taking the angle's address as well
    (`PushA47(&o->m_70, &o->m_C4.m_10)`, `GetA47(&o->m_C4.m_10,
    &o->m_70)`, `Shl47(&o->m_C4.m_10)`), the history's words and the
    angle's read into `int`s first (the original's `lw` and `lh`; the
    fields assigned directly narrow to `lhu`; 116 to 110);
  - the interpolation's six words read into locals before the three
    `MULSHIFT`s (110 to 33);
  - the frame's time sums stored in the order `m_DC`, `m_E0`, `m_E4`,
    `m_E8` (33 to 26);
  - the loop a `while` (the old `goto` form's preheader got scheduled
    into the load delay of `o->m_EC += dt`; 26 to 5);
  - `VecMulFix` declared as returning its vector (`Vec47 *`), as
    chunk_10 and chunk_68 have it: `$v0` set by the call moves the
    shift's temporaries (the `ret` sweep's find; 5 to 0).


## Group 4u (notes)

- `TrackSection::Walk` (17 aligned): `tools/regprio.py` gives the allocation
  order: `pt` (13 refs over 174) takes `$s3` before `l` (1532) and `end`
  (441), sharing it with `prev`. The original's `pt` in `$s7` and `end`
  in `$s3` mean `pt` came after `l` there and overlapped `prev`; neither
  was tried yet (a later use of `pt` to lengthen it, `prev` set earlier).

## Group 4v (tries, nothing kept)

- `TrackSection::Walk` (17 aligned): the original's `pt` in `$s7` shares it
  with `m`, so `pt` must stay dead in the walks where `m` lives; a later
  use to lengthen `pt`'s life would make the two conflict. `end` has to
  be allocated before `pt` (then `pt` conflicts with it in `$s3` and
  falls to `$s7`) and `l` before `pt` too (or `pt` takes `$s6`). The
  `do { } while (0)` around the `f` test raises `end` to 1471, still
  below `pt`'s 2241, which its 13 references over 174 insns fix.


## Group 4w (tries, nothing kept)

- `TrackSection::Walk` (17 aligned): nested `do { } while (0)`s around the
  `f` test, to weight `end`'s references by loop depth: one level gives
  `end` 5 references (1471), two 7 (2059), still under `pt`'s 2241, and
  every pseudo used in the test (`ok`, `step`, `p`, `cur`, `dist`) gains
  too: 19, 68, 71 and 121 off for one to four levels. `pt`'s 12 uses and
  its copy from `$a1` are all in the original, so its 13 references are
  right; what's left is a longer life for `pt` (over 265 insns for 13
  references to drop under 1471) that doesn't overlap `m`'s walks, or
  `prev` overlapping `pt` (then `prev` holds `$s3` first) with `l`
  allocated before `pt`.

## Group 4z (greedy sweeps, aligned ranking)

- `ReplayPath::Record` from 68 to 64 aligned (138 off): a `do { } while (0)`
  around `e = o->m_E8 - o->m_E4;`, `old`'s store after `m_E4`'s, `t.vy`
  before `t.vx`. The sweep's third round put `t.vz = a.vz;` after the
  `ReplayHist::FromValue(&o->m_70, &t)` that reads it (63 aligned); dropped.
- `TrackSection::Walk` (17 aligned): nothing.

## Group 3aj: the player as the recorder's mirror

`ReplayPath::Record` (the recorder, 64 aligned) was written in the shape of its
matched mirror `ReplayPath::Play` (the player): the position's push as an
inline copy of `ReplayHist::FromValue` (the player inlines `ReplayHist::FromDiff`), the
angle's push, read and shift as inlines. Using the parameters directly is
19 instructions short (111 aligned). With `p` and `a` copied as now, it is
79 aligned. Opcode ranking puts the two at only 0.34 as wholes, so they
are not twins. Kept as it was.

## Group D4

**`TrackSection::Walk` matches** (17 aligned before). The original's `$s3`
holds only `end` and the walks' previous point, and its `$s7` only `pt`
and the walks' -1. With `prev` its own variable, global alloc took `pt`
(priority 2241) before `end` (441) and gave it `$s3`, which `prev` held
without conflicting with it; no priority change could fix that, because
`pt` needed a conflicting value already in `$s3`. Two changes together
match it:
- **the parameter `end` is the walks' previous point** (no `prev`): `end
  = cur; cur = TrackSection::Point(l, i); ...`. It is then one pseudo with 13
  references, allocated before `pt` and conflicting with it, so it keeps
  `$s3` and `pt` falls to `$s7`;
- **the last three walks as `for (;;)` loops** like the first (the goto
  label at the top and the `goto X_top;` at the bottom gone), comparing
  `r` with a plain -1: `-fmove-all-movables` hoists each loop's -1 into a
  pseudo of its own, which shares `pt`'s register as the original's do.
  The `m` variable that stood for it is gone.
Either change alone is 35 to 65 aligned; the loops with `m` kept, or with
`pt = -1` reused for it, are 35 and 50. Found by a scripted grid (base x
which walks are loops x how `r` is compared), 42 variants.

## Group D23

`ReplayPath::Record` 64 to 47 aligned. The position's push
(`VecCopyL` x3, `VecSubToV`, ...) as an inline, `FromValue47`
(`ReplayHist::FromValue`'s body): its scratch vector's address is then
built at each call and the history's address (`o + 0x34`) kept in `$s2`,
as the original's (82 alone, the rest of the layout following). The
frame's address in a pointer local set at the top of the `if` block and
passed to the final write (`ReplayPath::WriteFrame(o, pf)`) is kept in
`$s3` as the original's (52); the angle's copy in `vx`, `vy`, `vz` order
and the `m_DC` and `m_E4` stores before `f.m_00`'s (47). Left: the
original saves `$s5` and never uses it, so its frame is 8 bytes larger
(and the incoming argument slots 8 further); its block moves' scratch
registers start at `$t5`; and it loads the write's arguments and the
three time sums before the frame's copies are stored, where ours loads
them after (wherever the statement is written; the `do { } while (0)`
from group 4z doesn't change that). A second pointer to the frame, an
inline for the write or for the whole tail, or a copy of `o` gave no
phantom `$s5`.

## Group D23b

`ReplayPath::Record` 47 to 10 aligned. The original's unused `$s5` is a
block move's fourth scratch register: `gccdump.greg` shows each
`movstrsi_internal` clobbering four registers, and when a value is live
across the angle's copy in `$t4`, reload takes `$t5`-`$t7` and `$s5`
(the original's copies use `$t5` onward, and its `old` sum is in `$t4`).
The sums (`e` in its `do { } while (0)`, then `old`) moved before the
frame's copies give that, the original's 0x70 frame and every register.
Left: the sums' loads come first, in the do-while's block (the original
loads them after the histories' six words, all one block, with the
write's `a0`/`a1` first), and the sums' stores come before the frame's
stores (the original's after the block move). Not better: the sums
without the do-while (they sink below the block move, 48), anywhere
else (47-48), each order of `e` and `old` in or out of it (10-20), a
do-while around the sums' stores (47), `DELAY_SLOT_BARRIER()` between
the sums and the copies (72-74), an inline filling the frame and
returning its pointer for the write (48-77), a dead pinned `$s5` (no
save) or `o` copied into one (42, a real copy), and a greedy sweep.

## Group D23c

`ReplayPath::Record` matches (10 aligned to 0). The sums go back after the
frame's copies, without the `do { } while (0)`, and `old` is pinned to the
original's `$t4` (`register int old asm("$12")`). Pinned, it is live across
the angle's block move in `$t4` whatever the scheduler does, so the move's
scratch registers are still `$t5`-`$t7` plus the phantom `$s5`; with the
`do` gone the sums' loads join the histories' block (above the move, which
they can't pass) and their stores come after it. The stores' order came out
as the original's with `o->m_DC = old;` before `o->m_E0 = e;` (8 of the 24
orders tried were within 3; this one is exact). Without the pin the same
source is 18 aligned: `old` as a pseudo outranks the histories' words in
local-alloc (3 refs over a short life) and takes `$v1`, which pushes the
words one register up and `E8`'s value into `$t4`. Also tried: `e` set twice
(`e = o->m_E8 + dt; o->m_E8 = e;` at the top, so its `subu` isn't boosted by
sched1: 7 aligned, with `E8`/`old` in each other's register), `old` set twice
(4), `E8` read into a pinned `$v1` as well (3), tail stores in a `do` (47+).
