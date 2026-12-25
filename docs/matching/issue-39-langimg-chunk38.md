# The game's chunk_38: a race's bikes and their controls (#39)

The race of chunk_37 (`Own38`) and its run's five bikes (0x568 bytes):
- a counter at `D_800CB3C8`, a call when it reaches 1 and another when
  it's back to 0;
- a bike set up: its controls cleared (`func_8005F380`: 16 bytes, a
  table of 32 and one of 24, then `func_8005F464`), its body pointed back
  at it, then the calls for its kind (`func_8005DC10`, parked);
- a bike's calls by kind when its state's first byte is set;
- a bike's controls read into flags (the two shorts at 0 and 2 or'ed),
  two of them dropped by the value at 4, then set by its state
  (parked);
- the bikes of kind 1 in the race passed to chunk_45's table at 0x308
  (`ReplayInputSetControls`, `ReplayInputSetParity`, `ReplayInputPlay`, `ReplayInputCheckParity`),
  by the race's flags and the frame's time;
- a configuration's blocks copied into the run (parked).

One file, `src/langimg/chunk_38.cpp`, 0x8005D15C-0x8005F464.

17 functions: 13 match, 3 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, one small
global (`D_800CB3C8`).

## Notes

- **The callees' real prototypes.** chunk_45 defines the table's
  functions: `ReplayInputCheckParity` returns an `int`, and with that
  `func_8005E2A8` matched (declared `void`, one register differed);
  `ReplayInputSetControls` takes three arguments, and `func_8005DF6C` passes its
  own second and third on (the original keeps `$a1` and `$a2` free in
  its loop). `MotorApplySetup` (hand-written asm) also takes a third, the
  element whose fields its first two are.
- **Loops entered at their body.** The loops over the five bikes jump
  into their body and test the count at the top of the next pass: `i =
  0; b = o->m_378->m_2E8; do { ...; b++; } while (++i < 5);`. A `for`,
  with either step order, came out rotated.
- **A `continue` that skips the step.** `func_8005E2A8`'s path for a
  frame time of 0 counts on without moving to the next bike: `if
  (!gTimerFrameMs) continue;` before the `b++` at the end of the body.
- **Constants as locals.** The same loops keep 1 and 2 in registers:
  `int one = 1;` (and `two`) in the body.
- **The found path through the common return.** `func_8005E1D0` returns
  `$s2`, -1 until found: both paths of the found bike end in `break`, and
  one `return r;` follows the loop.
- **A return per test.** `func_8005E0D8`: `if (!o->m_308) return 0; if
  (!(o->m_378->m_00 & 0x54)) return 0; if (o->m_304) return 0;`.
- **The body read first.** `func_8005DD70` reads the bike's body
  pointer before testing its state's byte.
- **Parked.**
  - `func_8005DC10` (the calls for a bike's kind): the race's mode in
    `$a0` where the original has it in `$v1` (7 off). The slot's 11-byte
    name copies as a struct of `s8`.
  - `RaceEntryControls` (a bike's controls read into flags): its `switch` is
    a jump table for 0 to 4 (`case 0: case 2: break;` gave it); the
    original then loads the run's word at 0x1E08 before the last call
    and doesn't use it. GCC drops that load; read through a `volatile`
    pointer it was 13 off.
  - `func_8005E000` (a configuration copied): the 12-byte record's copy.
    The original loads and stores its two words at their offsets, then
    its two halves through the records' addresses, the result in `$v1`;
    an inline function copying the four fields takes the source's
    address after the first word.
- **Still asm.** `func_8005D15C` and `RaceEntryStep` (614 and 681
  instructions); `func_8005EE48` matched later (see the follow-up below).
- **`func_8005F0D4` (fifth pass).** The picks' table is indexed by bytes
  (the index shifted before the table's `lui`), and each struct copy goes
  through a pointer to its destination taken first (`Set38 *d =
  &D_800C71C4; *d = ...;`); assigned directly, the source's address came
  first and the copy loop's registers were swapped.

## The functions

| Function | State | Notes |
|---|---|---|
| `func_8005D15C` | parked | the race set up: registers |
| `func_8005DAF4` | matches | the counter down, a call at 0 |
| `func_8005DB30` | matches | the counter up, a call at 1 |
| `func_8005DB70` | matches | a bike set up |
| `func_8005DC10` | parked | the calls for a bike's kind: registers |
| `func_8005DD70` | matches | a bike's calls by kind |
| `RaceEntryControls` | matched (wave 4) | a bike's controls into flags |
| `func_8005DF6C` | matches | the bikes passed to `ReplayInputSetControls` |
| `func_8005E000` | matches | a configuration copied |
| `func_8005E0D8` | matches | a bike of kind 1 passed on with the time |
| `func_8005E1D0` | matches | a value read for a bike of kind 1 |
| `func_8005E2A8` | matches | a bike of kind 1 passed to `ReplayInputCheckParity` |
| `RaceEntryStep` | matched (wave 6) | a bike's step: the replay's or the physics' |
| `func_8005EE48` | matches | the bike's contact points against two shapes |
| `func_8005F0D4` | matches | the players' picks copied to the globals |
| `func_8005F358` | matches | a bike's controls cleared, returned |
| `func_8005F380` | matches | a bike's controls cleared |

## Second pass

- `RaceEntryControls` came from 83 to 39 off with its parameters copied into locals; still parked.

## Group B follow-up

- `func_8005EE48` matches: the bike's front and back contact points
  (0x234 and 0x240 of its body, each shifted by 5) looked up in the body's
  two collision sets with chunk_04's `func_8001B350`, the hits' normals
  fetched, and chunk_10's `MotoHitWall` called with the four vectors by
  value; tried again once when that call returns non-zero (and the
  bike's byte at 0x188 is clear). Three things made it
  match:
  - the retry is a `goto` back to a label, not a loop: as a `for (;;)`
    GCC hoisted the contact points' addresses out of it;
  - the front point's address is a pointer set right after the label
    (`top: pa = &a;`): `reorg` then copies that first instruction into the
    backward jump's delay slot, as in the original;
  - the early exits go through one `out: return r;`, so the result comes
    from its saved register; written as `return r;` GCC returned the
    constant 1.

## Large functions

- `func_8005D15C` (614 instructions, the race set up: the cameras from the
  ghost's model, the run's list, the racers' names "n_curmotoX" with their
  number, the bikes' values through chunk_41's `func_80064AA0`, the HUD's
  colours) is written in full and parked: 609 instructions against 614,
  529 off. The original rebuilds the tables' addresses (`gReplayPathPlayed`,
  `gReplayPathRecorded`) for each call where GCC keeps them in saved registers,
  keeps the cameras' copy loop in temporaries, and has the race and its
  argument in other saved registers. What came right:
  - the name copied as an 11-byte struct from `D_800C6AD4` (in `.data`),
    not a string literal (which would go to `.rodata` elsewhere);
  - the HUD's colour through a pointer to its three bytes and an inline
    copy (`Rgb38`); written through `gDisplay` each time GCC read it
    again after every byte;
  - the globals it stores declared plainly (`extern int D_...;`): the
    assembler's `$at` form, as the original's.
  Its struct `Arg38` is new; the file already had a `Set38`, and a second
  one changed the other functions' code.

## Small tables

- `func_8005D15C` from 529 to 504 off, and now the original's size (614
  instructions): the tables `gReplayPathPlayed` and `gReplayPathRecorded` declared as
  small objects (`extern int gReplayPathPlayed, gReplayPathRecorded;`, passed as
  `&gReplayPathPlayed`), so each address is one `la` that GCC builds again for
  each call instead of keeping it in a saved register. Left: the race and
  its argument in other saved registers from the start (`$s4`/`$s1`
  against `$s2`/`$s0`; copying the parameters into locals changed
  nothing) and the cameras' copy loop.

## Second wave, group 3

- `func_8005DC10`: the mode read into a local (`int` or `u32`), the tests
  nested, the global read once, the `1` compared as `kind` and a `switch`
  gave nothing better than the 7 off (the mode in `$a0`); nor did a
  15-minute permuter run (its only gain was a dummy constant).

## Third wave, group 3

- **`func_8005DC10`** (the calls for a bike's kind) matches with the slot
  picked through a block-local copy of the argument: `int slot = k; if
  (mode is 8, 4, 0x20 or 0x10, or gGameMode is 1 or 3) slot = 0;
  s->m_5A0 = &o->m_388[slot];`. Clearing `k` itself put the mode in
  `$a0` (7 off).

## Fourth wave, group 3

- **`func_8005E000`** (a configuration copied) matches with the run read
  into a block-local pointer, the record's two words copied as
  `run->m_1DF8.m_00 = c->m_F8.m_00` (stored at their offsets from the run)
  and its two halves through an inline taking both records' addresses
  (`RecHalves38`): the original's mix of offset stores and address
  registers, and the result in `$v1` (17 off with one inline copying all
  four fields).

## Wave 4 (group 3)

`RaceEntryControls` matches, in four steps (39 off before):

- the original's dead load, `lw $v0, 0x1E08($v1)` after the first call,
  is a volatile read, `*(volatile int *)&o->m_378->m_1E08;`: GCC drops
  a plain one. With it the function had the original's size (47 off);
- the flags written through the parameter `f_p` everywhere but in the
  `*f = 2` of modes 3 and 4 (the permuter's): GCC then copies the
  cleared flags into `$v1` (`addu $v1, $v0, $zero`) instead of loading
  them again after the first `if` (13 off);
- the volatile read in a `do { } while (0)`, which keeps the call's
  argument loads after it (9 off);
- the parameters copied into locals in the order `b`, `o`, `f`: `b` in
  `$s0` and `o` in `$s1`, as the original (0 off).

## Wave 5 (group 3g)

`RaceEntryStep` (a bike's step: the replay's bike placed from the
recording, with its speed from the distance moved; a player's bike run
through its physics calls, its wheels and body put back on the track,
each wheel's height raised by the surface's bump map, and the replay
recorded; it returns 1) written for the first time and parked, 2 off:
registers only, `len * 1000` ends in `$v1` (the shift's own source)
where the original moves it to `$v0` before the `div`. From the first
draft (227 off by position, 61 lines aligned):
- the return value: the original ends with `addiu $v0, $zero, 1`;
- locals declared in the frame's order (position, angles, matrix,
  difference);
- `int one = 1;` declared before the kind and compared as `kind == one`:
  the constant goes in `$a0`, and the parameters are copied in the
  prologue in the original's order (`o` first) (28 lines to 14);
- `VecSubTo` declared `void` for this chunk (sweep.py ret, 19 to 10
  instructions);
- in the bump's inline, the two halves of the index in locals, `x` first
  (`(map[z + x] - 0x80) * 4`), the null map as `if (!map) h = 0; else`;
  the surface byte read into an `int` first, or GCC loads it with `lbu`
  for the `& 7` (4 to 2).
Not it for the last two: the product in a local, `* 125` then `<< 3` or
`* 8`, `v /= dt` apart, the distance in a local (or in `do { } while
(0)`), an inline for the speed, `VecLength` as `long` or `u32`, the
permuter (1300 iterations).

## Wave 6 (group 3h)

`RaceEntryStep` matches. The speed written as three statements on one
variable, `v = VecLength(&d); v *= 1000; v /= dt;`: the product's
last shift then goes to `$v0` (the call's result register, free once the
multiply's last `addu` has read it) and the quotient to `$v1`, as the
original. Every one-expression form (`v = len * 1000 / dt`, the product
in a local, `v = v * 1000 / dt` after the call, `v = ...; v /= dt;`)
leaves the shift in `$v1`, its own source. Found by trying the forms
one after another; the `-dl` dump only showed that local alloc tied the
shift's result to its source in the other forms.

### Wave 8 (group 3l), third batch

The safe sweep kept: `func_8005D15C` (309 to 286 aligned).

## Group 3y (greedy sweep, aligned)

`func_8005D15C`: 243 to 242 aligned, `m_1E39 = 0` after the
`m_1E3C` clear.
