# The game's chunk_39: a player's controls (#40)

A player's controls, one entry (`Ent39`, 0x330 bytes) per pad:
- **The flags.** Two words of flags set from each control's state (0xFF
  pressed, 0 released), with the analogue values scaled to a byte
  (`x * 127 / 98`) and turned into directions past a threshold.
- **The bits set this frame.** `BikeControls::Press` sets them; the frame's
  reset copies them to the last frame's.
- **A ring of 32 key records.** Each has a key, the time pressed, and the
  time released (-1 while held). It is searched from the newest, pushed
  to, and its records closed.
- **The frame's input.** It turns the analogue values past ±85 into
  directions and feeds the pad's buttons to the ring.
- **The pause button.** Its menus are `"PauseTwoPlayers"`,
  `"PauseWithRestart"` and `"PauseRetire"`.
- **Around them.** A bike's reset, and a sprite's frame set on its
  primitives.

One file, `src/langimg/chunk_39.cpp`, 0x8005F464-0x80061484.

32 functions: 29 match, 1 is parked, 2 are still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, three
small globals (`D_800C75F6`, `D_800C75F7`, `gReplayIntroSkipFlag`).

## Notes

- **One family of setters.** Seventeen functions take `(int *state,
  Own39 *o, int *index)`. A dozen of them find the entry, set or clear a
  flag on 0xFF or 0 (sometimes a byte too), and pass a bit on to
  `BikeControls::Press`.
  Written the same way, they matched at once. The ones that clear a
  direction fall back to the opposite one's value with `else if`.
- **A division by 98.** `x * 127 / 98` is a multiply by `0x5397829D` and
  a shift of 37.
- **A padded struct moved a stride.** A bike's stride came out 0x56C, not
  0x568, because a 0x35-byte struct with a pointer in it pads to 0x38.
  Check the strides in the asm when a struct holds a smaller one.
- **A local read before the test.** `PadHandlers::Horn` reads the race
  pointer before testing the index (`Run39 *r = o->m_378; if (k >= 0) b =
  &r->m_2E8[k];`).
- **One counter per loop.** `BikeControls::Buttons`'s first loop has no call, so
  its counter belongs in `$v1`. One `i` for both loops put it in the
  second loop's saved register.
- **The original's own bug.** `PadHandlers::Frame` builds a copy of the pad
  with bit 8 masked, storing the masked fields twice. It then passes the
  pad itself on; the copy is never used.
- **`do { } while (0)`, twice (the permuter).** The ring's search
  (`BikeControls::FindKey`) has its loop inside one. GCC then keeps the counter
  live when the key is found, so it undoes the `i--` it took into the
  comparison's delay slot (`i++`), as the original does. The pause
  button (`PadHandlers::Start`) has its whole body inside one, for its
  registers. Workarounds, marked at the use.
- **The pause menus' order.** In `PadHandlers::Start` the restart menu's block
  comes first, so its condition is the `if`'s (`gGameBonus != none ||
  (gGameMode != 8 && gGameMode != 4)`).

## The functions

| Function | State | Notes |
|---|---|---|
| `BikeControls::NewFrame`, `BikeControls::Press` | match | the frame's bits reset and set |
| `BikeControls::FindKey` | matches | the ring searched from the newest (a `do { } while (0)`) |
| `BikeControls::Key` | matches | a key's record pushed on the ring, or closed |
| `BikeControls::Combos` | matches (group 3k) | the button sequences followed: the table declared small |
| `BikeControls::Buttons` | matches | the ring's held records closed, or the changed buttons passed on |
| `PadHandlers::SteerLeft`, `PadHandlers::SteerRight` | match | left and right |
| `PadHandlers::Frame` | matches | the frame's input |
| `PadHandlers::Up` to `PadHandlers::View` | match | the flags' setters |
| `PadHandlers::Horn` | matches | a bike flagged on a press |
| `PadHandlers::SteerAxis`, `PadHandlers::ThrottleAxis`, `PadHandlers::PitchAxis` | match | the analogue values scaled and turned into directions |
| `PadHandlers::NoGearDown`, `PadHandlers::NoGearUp`, `PadHandlers::NoAction` | match | empty |
| `PadHandlers::Start` | matches | the pause button (a `do { } while (0)`) |
| `PadHandlers::Connection` | matches | a pad's state reset and passed on |
| `IntCompare` | matches | a comparator |
| `RaceEntry::Animate` | matches (group 3m) | a bike's animation each frame |
| `RaceEntry::Restart` | matches | a bike's reset, then three of its fields |
| `RaceEntry::Reset` | matches | a bike's reset |
| `FaceAnimSetFrame` | matched (wave 14) | a sprite's frame on its primitives (the division by `asm` steps) |

## Inline helpers

- `RaceEntry::Reset` matches (from 73 off): the cameras placed through an
  inline function whose own local is the model's position (`Cams39`), so
  its address is computed again for each of the two calls (#289's
  finding), and the channel at 0x100 reached through an inline accessor
  (`Anim::RiderChannel`), as chunk_18's `CrashBody::End`.

## Group 3, wave 4

- The chunk is built with `-fmove-all-movables` (the Makefile): every
  matched function still matches.
- `BikeControls::Combos` (the button sequences followed) is written and parked,
  3 off. `Ent39`'s 0x1AC is now 24 `Combo39` (keys entered, when the
  last was taken, that key's press and release), 0x198 an `int` of a bit
  per sequence, and `D_800C6FD8` the sequences (`u16 [][9]`,
  0-terminated). Each sequence takes its next key from the ring when it
  was pressed after the last one and within 6 frames of now; a key that
  doesn't follow drops it unless it was the record before the newest one,
  once (the bit); a sequence waiting 14 frames is dropped. A finished one
  while 0x0E is let go is the frame's (0x0D) and resets them all.
  What it took:
  - the table read through a local `u16 *tab` set in the loop, with the
    offset in a local first (`o = n * 2 + i * 18; key = *(u16 *)(o +
    (char *)tab)`): the original keeps the address in `$t1` across the
    call to the next lookup (saved around it), which only a local gives;
    the second lookup's `n - 1` through a local too, as the original
    doesn't fold it into the load's offset;
  - `e->m_0D = -1;` before `best = -1;` (the techniques, CSE);
  - the loops at the end with their own counters, as temporaries;
  - the flags shifted into a local before the test, `s = f >> i; if (...
    && !(s & 1) ...)` (the permuter's), which put the previous key and the
    ring's address in the original's `$t2` and `$a3` and left the delay
    slot after `if (j < 0)` empty as in the original (11 off to 3).
  Left: `-fmove-all-movables` hoists the table's `%hi` out of the loop
  (`gccdump.lreg`: a pseudo with a `REG_EQUIV`, which gets no register
  and is rematerialized through `$t8`), where the original's `lui` is in
  the loop, into `$t1`; and the previous key's address adds the table
  last the other way round (`addu $v1, $t1, $v1`). Six spellings of the
  table's address and eight of the second lookup changed neither.

## Wave 4 (group 3)

- `BikeControls::Combos` (3 off): no `-fno-*` flag helps (a sweep of 24; the
  nearest is `-fno-force-mem`, 7). `-mno-split-addresses` gets the
  `lui` into the loop as the original's but 142 off elsewhere. Not it
  either: the table pointer declared at function scope, cast from the
  array, either operand order of the two adds.
- `FaceAnimSetFrame` (44 off): the original loads the frame's width
  (`$t7`) and both scales before the division's results. Locals for
  them, at the top or before the `if`, the quotient and remainder in
  locals in either order, the `|`'s operands swapped, `while (n--)`
  and an unsigned count all give 44 or more. No flag gets under 42
  (`-fno-rerun-cse-after-loop`).

## Wave 5 (group 3f)

`RaceEntry::Animate` (a bike's animation each frame: its pose, a crash's
and a trick's clips, the trick's name, the pose's next step) is written
and parked, 564 instructions. The bike (`Obj39`) gained its fields
(0x28 the pad entry, 0x2C the race, 0x360 the clip playing, 0x3E0 the
clips); `m_187` to `m_18A` are bytes of their own now. What it took,
from 550 off:

- `&o->m_328` as a pointer local set first (the original spills it to
  the stack) and `&o->m_360` as one set where the original computes it
  (in the trick's branch, before its test, and before the name's
  block): with both, the saved registers come in the original's order
  (541 to 195);
- the name's block guarded by a flag that is never set (`show = 0`;
  the original keeps the dead block and its 0 in `$s2`);
- the `-1` for "no clip" in a local set at the top of the `else`, not
  at the function's top (its `addiu` in the original's delay slot);
- the clip's half-time test written `now - start > len >> 1` (195 to
  101), the end `start + len - q` and `start + q` in locals, the halved
  sound id in an `int` passed on (no `andi 0xFFFF`) (101 to 84);
- the "model held" test as `int free = !d->m_14D; if (free) ... else if
  (d->m_14D && !d->m_14E)`: the original keeps the second, redundant
  test of the same register and its `&&` as a value (the permuter's;
  84 to 34);
- the text's coordinates read into locals before the call (34 to 17,
  the permuter's for the first).
- the dead vector copy (`v = d->m_11C`, never read) kept, at the top of
  the frame (declared first).

## Wave 7 (group 3k)

`BikeControls::Combos` matches (3 off to 0). The button table `D_800C6FD8`
(`u16 [24][9]`) is read through a small alias, `extern int D_800C6FD8_s
asm("D_800C6FD8");` used as `(u16 *)&D_800C6FD8_s`: GCC then emits one
`la` for it, which `-fmove-all-movables` leaves in the loop as the
original's `lui $t1` / `addiu $t1, $t1`, where the array's `%hi` was
hoisted out of the loop and rematerialized through `$t8`. The previous
key's address, the table added last (`addu $v1, $v1, $t1`), came from
`*(u16 *)(o + (int)tab)`; as `o + (char *)tab` (the first read's form,
which matches) or `(char *)tab + o` GCC put the table first.

`RaceEntry::Animate`: 17 to 5 off. Its three table addresses through small
aliases (`gCrashFallTrack`, the clip table, at both of its reads; the font
`gDisplayTable`; `gTrackPosePartIds`): each is one `la` in the original, which
keeps the `lui` and `addiu` together (the font's `jal` keeps its `nop`
delay slot). With the clip table's alias at only one of its two reads,
GCC built the other differently (447 off). Left: the trick's entry
(`&D_800C72C0[o->m_3DD]`) is added after the clip's length is loaded,
where the original adds it before; the declarations' order doesn't move
it (the permuter found nothing in 4000 iterations).

## Wave 8 (group 3l)

`FaceAnimSetFrame`: 44 to 39 off (greedy: a `do` around the frame's uv,
the corners' `u2` and `u3` read in the other order). Left: the original
issues the division with the frame size in `$t7` and loads the two
cell sizes between the `div` and its `mfhi`/`mflo`; ours reads them
after. The sizes and quotient in locals (in any order, before or after
the division), or the uv computed inside the loop for
`-fmove-all-movables` to hoist: 44-54.

`RaceEntry::Animate` (5 off): the trick table read through an `int` alias
(`&((Trick39 *)&D_800C72C0_s)[o->m_3DD]`, at one or both reads, as an
`la`) leaves the add where it was and swaps the table and the index's
registers (10 off); as `base + i`, `i + base`, byte offsets or the
index in a local, the same.

## Wave 9 (group 3m)

`RaceEntry::Animate` matches (5 off to 0). The first scheduling pass already
had the trick entry's `addu` before the clip's length loads, as the
original (`-dS`); it was the delay-slot pass that moved the `addu` into
`bnez $fp`'s slot. The original's slot holds `now - start` from the
`!still` arm, so the original computes it before the test: `u32 el = now
- start;` after `start` and `len`, then `if (el > len >> 1 && ...)`.
Other things tried: the three locals in every order, `len >> 1` in a
local (199 off), and a dowhile/swap/split sweep (none better).

## Wave 12 (group 3p)

`FaceAnimSetFrame` (39 off, 33 aligned): with the `u` reads in the
struct's order (`u2` before `u3`) and the uv without its `do`, it is 30
aligned (44 off by position, 56 instructions), and the loop body has the
original's shape but not its registers. Not kept, since what's left is the division: the
original has `div $zero, $a1, $t7`, two `lbu`s, then `mfhi` before
`mflo`. That is the only `div` in LANGIMG.DAT (of 380) followed by
anything but `mflo`/`mfhi` or a check's branch, and GCC 2.91.66's and
2.95.2's division patterns emit the moves with the `div` as one insn
(both compilers tried, 2.95.2 also with `-mno-check-zero-division`), so
nothing can be scheduled between them. Probably written in `asm`; left
parked.

## Wave 14 (group 3r)

`FaceAnimSetFrame` matches. Verdict on "probably written in `asm`": compiled
C, with the division written as `asm` steps (chunk_74's `DIV74`/`MFHI74`/
`MFLO74` recipe, docs/matching_techniques.md, "Divides and multiplies by
hand"): `DIV39(f, a->m_00)`, the two scales read into locals, then
`MFHI39(r)` and `MFLO39(q)` give the original's `div`, two `lbu`s,
`mfhi`, `mflo` (33 to 14 aligned). A single `asm` with `"=l"`/`"=h"`
outputs doesn't: GCC puts its moves right after it. Then the loop: with
each coordinate's add in its read (`int u0 = u->m_02 + uv;`), loop.c
leaves the fourth address read out of the combined pointer (the read of
`m_08` last leaves `m_08` out, the original's `$t3`, but the adds then go
in another order). Read all five into locals first and add after (`u0 +=
uv; ... c += clut;`), and it matches. The `uv`'s `|` is `(r * w) | ((q *
h) << 8)`.

## Group 3ae (workarounds reviewed, none removed)

- `BikeControls::FindKey`'s `do { } while (0)` around the `goto` search: the same `goto`s without it
  (14 off), a `while`/`for` loop returning from inside or through `found` (18 to 24 off). Kept.
