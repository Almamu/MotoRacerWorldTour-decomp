# The game's chunk_46: the sound entries' classes (#47)

The classes behind chunk_47's five sound entries: a sound (`Snd46`, its
vtable pointer at 0x0C) and two subclasses with four or five voices, the
entry made of one of each, the sound manager (`gSceneSounds`, two channels
of 0x4C0 bytes) and its wrappers, and the voices: started from a bank of
definitions with random spreads, their attributes set, stopped. One
file, `src/langimg/chunk_46.cpp`, 0x8006D388-0x8006F29C.

30 functions: 24 match, 6 are parked.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, four small
globals.

## Notes

- **Subclasses as C++.** The two kinds of sound derive from `Snd46`
  (`struct SndA46 : Snd46`); the virtual calls go through the vtable's
  entries (`VCALL46(p, i)`: the entry's delta added to `this`, one
  argument). The permuter's C has no inheritance: its base gets the
  parent as a first member instead.
- **Voices stopped one by one.** The subclasses' destructors stop each
  voice in turn, unrolled in the original: an inline (`StopVoice46`) per
  field matched.
- **A voice's setup.** `SceneSoundVoice::Setup` takes the bank's next definition
  and spreads its values with `rand() % spread` (`rand`); the
  time comes from `gTimerNow`'s 30-bit field (as in chunk_71).

## The functions

| Function | State | Notes |
|---|---|---|
| `SceneSounds::Free`, `SceneSounds::Update`, `SceneSounds::Trigger` | match | the manager's loops over its two channels |
| `SceneSoundVoice::Setup` | parked | a voice set up: the definition loaded late, two reads swapped (14 off) |
| `SceneSoundVoice::Apply` | parked | a voice's attributes: the original stores the mask three times (1, 9, 0x89) |
| `SceneSoundVoice::Start` | parked | a voice started: the mode without a branch |
| `SceneSoundVoice::Stop` | matches | a voice stopped |
| `SceneSoundVoice::Update` | matches | a voice's update: distance, tremolo, its envelope's states |
| `SceneSoundResolve` to `SceneSoundStop` | match | the manager's wrappers |
| `BikeSound::Init` to `BikeSound::Stop` | match | the sound's constructor, resets and voice stop |
| `BikeSound::Update` | matches | the engine's sound from the bike's gear and speed (group D11) |
| `BikeSoundB::Setup` to `BikeSoundB::Stop` | match | the second kind's constructor, reset and destructor |
| `BikeSoundB::Update` | matches | the second kind's update: engine pitch and volume, rumble, skid (group D13) |
| `BikeSoundA::Setup` to `BikeSoundA::Stop` | match | the first kind's constructor, reset and destructor |
| `BikeSoundA::Update` | matches | the first kind's update: landing, engine samples by gear, skid, idle |
| `BikeSounds::Setup`, `BikeSounds::Stop`, `BikeSounds::Reset` | match | the entry's constructor, destructor and reset |

## Second wave, group 3

- **`SceneSoundVoice::Start`** (a voice started; parked at 34 off) matches. The
  call is written in each branch (`if (f & 6) v->m_10 = f(..., mode);
  else v->m_10 = f(..., 0);`, cross-jumped into the original's one call
  with the world's `%hi` kept in `$s1`), and the mode's "not" goes
  through an inline function returning `x == 0`: `(Not46(f & 4) << 11) |
  0x56`. Written in place (`!(f & 4)`, `(f & 4) == 0`, a local, a
  ternary), GCC branched to pick 0x56 or 0x856 where the original
  computes the comparison with `sltiu`.
- `SceneSoundVoice::Apply`: the mask's three stores (1, 9, 0x89) stay one store
  of 0x89 here whether written as `|=`s, through a `u16 *` or as
  bitfields of a union.

## Third wave, group 3

- **`SceneSoundVoice::Apply`** (a voice's attributes) matches. The mask is
  stored three times through a `volatile u16 *` as it's built (`*mask =
  1; *mask = 1 | 8; *mask = 1 | 8 | 0x80;`), and the definition
  `v->m_04` is read into a local first. Without `volatile`, GCC keeps
  only the last store. With `|=` through the volatile pointer, it reads
  the mask back. With the definition read where it's used, its load
  comes after the mask's stores (14 off).

## Sixth wave, group 4

- **`SceneSoundVoice::Update`** (a voice's update: the listener set, the voice
  stopped beyond its definition's range, a tremolo from the sine table,
  then its envelope by state: wait, start, attack, sustain, release, stop,
  repeat) matches, written from the asm. What mattered:
  - **An empty case far out of range against a jump table.** The original
    tests its ten states with a balanced tree (`== 5`, `< 6`, `== 2`, ...);
    GCC made a jump table of the nine cases (0, 2 to 9). `case 0xFF:
    break;` makes the range too wide for a table, and as its code is the
    default's it isn't tested at all: the tree comes out as the original's.
  - The sound world's listener set through an inline taking the world's
    address (`Listen46((World46 *)gSndWorld, pos)`), so the stores go
    through the base (`addiu $v0, $t0, %lo(gSndWorld)`, `0x1CD4($v0)`,
    `0x1CD8($v0)`); written in place, GCC folded each offset into the
    symbol. The voice's start time read into a local before those stores
    (the original loads it first). `SndWorldIsPlaying` takes two arguments
    (m2c's third was a leftover `$a2`). The elapsed time is unsigned, which
    gives every `sltu` and `divu`; the one signed division casts it.
  - The two distances' declarations swapped (`dist` before `near`) put
    their zeroing before the first load (the swap sweep's find).
- `BikeSoundB::Update` (the second kind's update: the engine's pitch and volume
  from the engine speed against the gear's, a rumble toggled at random
  times, the skid's sound by the wheel's slip) written, 367 off to 237.
  Constants the original multiplies or divides by from a register: the
  0xB33 of the curve in a local set just before (`lin = 0xB33;` passed to
  an inline, `x < k ? x * k : x * x`; a literal gave shifts), the random
  ranges through an inline taking the divisor (`Rand46(500)`; a literal
  gave the multiply by the inverse). Left: registers from the second
  curve on (the original reads the game's mode before it and copies the
  engine speed for the comparisons; a mode local and a copy make it worse
  by count); a permuter run found little.
- `BikeSoundA::Update` (the first kind's update: a landing's thump by the fall's
  speed, the engine's samples picked in turn from lists by mode, bike, gear
  change and speed, the skid's and the idle's) written, 420 off to 16. What
  mattered: the bike's two gear bytes read before the rest (the original
  loads them first, before the air flag's spill); a never-used speed read
  kept, as the original's dead `lw`, by a clamp of it (`if (sp < 0) sp =
  0;`); the engine's list and index chosen in the branches and the sample
  read once after them, its -1 set before the branches (one inline per
  branch made four copies); the skid's and idle's through an inline
  (`Next46`, its wrap test `l->m_04 == i`). Left: the sample table's
  address is set before the bike's index is read (the original reads the
  index first and puts the table in `$a0`), and the comparison after it
  takes other registers; table expressions, statement orders, an inline
  and a permuter run (2400 iterations) don't move it.

## Seventh wave, group 4

- `BikeSoundA::Update` (16 off): every order of the six statements before the
  table's address (360, through `tools/sweep.py edits`), the table indexed
  as `gBikeSoundSets[k] + bk`, from `[0][0]`, through a cast, or with the
  global read in the index, and the sample read with `i++` in or out of
  the index: none moves it, and `tools/sweep.py ret` finds nothing.

## Wave 5, group 4

- `BikeSoundA::Update` matches. The sets' table is declared `extern u8
  gBikeSoundSets[8];` and indexed through a cast (`&((Set46(*)[2])gBikeSoundSets)[k][bk]`):
  at 8 bytes GCC takes it for `-G8` small data, its address is a valid
  memory address and isn't loaded ahead of the bike's index (16 off to 3).
  Then the sample read without the `do { } while (0)` (shape right, the
  sample and the sound table's address in each other's saved registers, 9
  off) and `smp = -1;` in one instead: one more reference for `smp`, which
  then takes `$s1` before the address.

## Wave 6, group 4j

- `BikeSound::Update` (100 off) stays. The original is the parked C's shape
  (`t = gBikeSurfaceSounds; if (== 1) t = gBikeSurfaceSoundsKind1;`, the third table in the
  else, `k = t[g]` after, the `sll` and `addu` duplicated into the arms by
  reorg); `k = X[g]` in each arm counts 79 but cross-jumps the address
  computation, and the tables or `gSndWorld` declared small (`[1]`, the
  index first) count 87 and 77 by moving the registers, not by the
  original's order. The saved registers are still in another order.
- The declaration sweep (every `extern` array of chunks 45 to 56 made
  `const`, or small) improved no parked function for a reason: the hits
  were register luck or, for a two-dimensional table, a changed stride.

## Wave 4, group 4k

- `SceneSoundVoice::Setup` from 56 to 14 off. One `x` for the four random values
  (16 references over 28 insns) outranked the definition (22 over 72)
  for `$s0`; each value in a block of its own (`{ int x = d->m_30; ...
  v->m_20 = x; }`) gives four short pseudos below it, all in `$s1`, the
  original's registers (27 off). The last two fields copied before the
  other stores (`v->m_24 = d->m_36; v->m_22 = v->m_20;` first) give the
  original's loads ahead of the stores (14). Left: the original loads the
  definition right after the prologue (GCC just before its test) and
  reads `d->m_36` into `$v1`, `v->m_20` into `$a0` (ours the reverse;
  the two statements the other way round cost 10 more).
- `BikeSound::Update` from 100 to 29 off. The bank's address for the calls
  after the stop through a second name (`extern u8 D_800D11D0b[]
  asm("gSndWorld");`): written plainly, CSE kept the first call's high
  half in `$s1` for the later ones, and every saved register moved one
  along; with it they're the original's (90 off). The gear set in each
  arm of the table's choice (`if (gSfxRaceKind != 5) { g = n; t = ...`):
  set once before the test, the scheduler puts its sign extension first,
  which frees `$v0` for the 5 and gives the constants and the table other
  registers, and the per-arm shifts of the original go (29 off, every
  instruction there). Left: the call's result copied out of `$v0` for the
  arms (the original shifts it there once and sign-extends it in the first
  test's delay slot) and the registers that follow from it.

## Group 4, wave 4l

- `SceneSoundVoice::Setup` matches (from 14 off). The time's bit-field read into a
  local between the second and third constant stores and stored after the
  fourth (`t = gTimerNow.m_t; v->m_28 = 0; v->m_20 = 0x1000; v->m_14 =
  t;`) puts its load and the definition's above the stores, as in the
  original (4 off). The tail's two loads then took each other's registers
  until `v->m_26 = 0x40;` was written before `v->m_04 = d;` (found by
  trying every order of the last seven statements).
- `BikeSound::Update` (29 off): the table's entry read in each arm with the
  gear set once before the test (`g = n; if (gSfxRaceKind != 5) { t =
  gBikeSurfaceSounds; if (gSfxRaceKind == 1) t = gBikeSurfaceSoundsKind1; k = t[g]; } else k =
  gBikeSurfaceSoundsKind5[g];`) gives the original's per-arm shifts and the table in
  `$v1` (22 off counted), but the sign extension is scheduled before the
  5's constant rather than in the test's delay slot, and the mode, the
  speed and the gear are in `$a2`, `$a0`, `$a3` (the original's `$a0`,
  `$a1`, `$a2`). Kept in the second batch (29 to 22 off, 23 to 16
  aligned).


## Group 4, wave 4m

- `BikeSound::Update` from 22 to 14 off (13 aligned), two permuter finds:
  the mode read into `vol` (`vol = gSfxRaceKind; if (vol != 5) ... if (vol
  == 1)`; `vol`, set again for the volume, is one variable for both)
  puts the gear's sign extension in the first test's delay slot, as the
  original; and the `-1` in a local (`int none;` declared before `g`,
  `none = -1;` before the voice's tests) keeps it in `$s0` for the second
  test, where GCC loaded it again. Left: the mode in `$s1` (the
  original's `$a0`), and the speed and the table in `$a0`/`$a1` (the
  original's `$a1`/`$v1`); a separate `mode` local, at any place among
  the declarations, is 18 off.

## Group 4, wave 4o (notes)

- `BikeSoundB::Update` (81 aligned): the first difference is at the reads
  after `BikeSound::Update`. The original has the engine speed in `$a1` and
  `c148` in `$a0`, the other way round from ours, and the registers
  differ from there on.

## Group 4, wave 4p

- `BikeSoundB::Update` from 81 aligned to 66 (by position 237 to 231). The
  original copies the curved engine speed (`$a1`) into `$a2` once the
  second curve is done and compares through the copy (`base < e`, `e <
  base + 0x51`, `e - base`, `e > 0` and the pitch's product), the
  `< 0x1000` test still on `$a1`: a second variable `e = rpm;` after the
  second curve gives that. `t0 = 0;` after the first curve (the
  original's delay slot) is 80. Tried: the game's mode in a local read
  before the second curve, which the original's early `lw $a3,
  gSfxRaceKind` suggests, puts the lo/hi branches in the original's
  registers but swaps the mode and `lin` (75 aligned, the read after the
  curve 74); the curves written out, no change.

## Group 4, wave 4q

- `BikeSoundB::Update` (66 aligned): `Curve46` written out at either use (as
  a `?:` or with the sum in a block local), its limit as a literal, and
  `Rand46` written out all leave it at 66 to 68 aligned (116 for the
  random); the `if`/`else` form of the curve, 65. The differences start
  at the slip's and the mode's registers (the original's `$s7` and
  `$s6`, set `mode = 0` in the slip test's delay slot) and the game's
  mode read before the second curve.

## Group 4v (tries, nothing kept)

- `BikeSound::Update` (13 aligned): the original's mode is a short-lived
  register (`$a0`), but a `mode` local of its own (declared at the top,
  in the block, or in a block of its own around the tests; the speed read
  before or after it) is 19 aligned: the gear's sign extension is then
  scheduled before the 5, not in the test's delay slot, and every
  argument register shifts. The speed read after the mode with `vol`
  kept is the same 13.


## Group 4z (greedy sweeps, aligned ranking)

- `BikeSoundB::Update` (66 aligned) and `BikeSound::Update` (13): nothing better.

## Group 3ae (workarounds reviewed, none removed)

- `SceneSoundVoice::Apply`'s volatile mask pointer: `a.m_00 = 1; a.m_00 |= 8; a.m_00 |= 0x80;`,
  through a plain `u16 *` or an `Attr46 *`: the first two stores are deleted (26 off). Kept.
- `BikeSoundA::Update`'s `do { smp = -1; } while (0)`: plain or as the initialiser, 9 off. Kept.

## Group 3ah (permuter, sweep)

`BikeSound::Update` (13 aligned): 35 min (`-j1`), 23.8k iterations, base
score 350, best 260. The 260 copies the mode into `sp` for the second
test, overwriting the speed (invalid); the 345 is `k = vol =
gBikeSurfaceSoundsKind5[g];` with the abs's operands swapped (13, unchanged). From
the 260's lead, the mode and a copy for the second test in every valid
pair of variables (`vol`, `k`, `none`, a fresh local), the copy at the
top or in the arm: 36 variants, all 13.

## Group D10

- `BikeSound::Update` from 13 to 7 aligned. The two gear tables are read
  through small aliases (`extern short D_800C8350s asm("gBikeSurfaceSounds"),
  D_800C8340s asm("gBikeSurfaceSoundsKind1");`, `t = &D_800C8350s;`). cc1 doesn't
  split their addresses, so each is one `la` in one register (`lui
  $v1`/`addiu $v1`), the original's. Split, the first one's `%hi` went
  to `$v0` with its `%lo` in `$a1`, above the compare's constant (13 to
  11, every insn then in the original's order). With the tables as one
  `la`, the mode no longer needs to be read into `vol`. Read into a
  local of its own, it's no longer kept in `$s1`. The best of the 24
  orders of the block's four statements reads the speed, sets the gear,
  reads the mode, then stores the gear (7). `gBikeSurfaceSoundsKind5` through an
  alias too changes nothing.
- Left: the mode and the speed are in each other's registers (`$a1` and
  `$a0`; the original has the mode in `$a0`). Both live across blocks,
  so this is global alloc. Writing the abs into a new variable, or as
  `sp < 0 ? -sp : sp` or `if (sp < 0) sp = -sp;`, all stay at 7.

## Group D11

`BikeSound::Update` matches, from D10's 7 aligned: the mode read from the
global in both tests (no local), the third table through a small alias
too (`t = &D_800C8330s;`), and the entry read once after the three arms
(`k = t[g];`) rather than in each, with the speed's absolute value in a
variable of its own (`a`). Read in each arm, the mode and the speed were
in each other's registers (`$a1`/`$a0`); read after the arms, the load
sits in the join block with the abs, where its address keeps `$v0` busy
and the abs's temporaries take the original's `$a0`/`$v1`. Dropping
`none` (the `-1` local) is 3 aligned, so it stays.

## Group D13

`BikeSoundB::Update` matches, from 66 aligned, in five steps:

- The two curves as `if`/`else`, each arm assigning the variable (`rpm =
  rpm * lin >> 12;`): as a `?:` (the inline or written out), fold puts
  the shift into each arm, into the `?:`'s temporary, and the result was
  copied into `rpm` after the join (57).
- The game's mode read into a local (`kind`) before the second curve, as
  the original's early `lw $a3` (49; with the curves still a `?:` this
  had swapped the mode and `lin`).
- The slip's shift (`slip >> 4`) a variable of its own: the original's
  `sra $a0, $s7, 4` (23).
- The skid's pitch as an interpolation, `(0x1333 - 0x1599) * sk / 0x800 +
  0x1599`: a negative constant, whose product GCC synthesises another
  way than `-(sk * 0x266)` (17).
- `Rand46`'s body in a `do { } while (0)`: the original sets the
  divisor before the call (in `$s0`, the call's delay slot), which the
  inline's parameter pseudo does, but plain it's set once and used once
  and `update_equiv_regs` moves it after the call (6). `do { r =
  rand(); } while (0); return r % n;` matches too.
- The gears' table declared small (`extern short gBikeSoundBSurfaceSounds;`, one `la`
  that can't go into the `m_189` test's delay slot, so it stays after it
  with a nop, as the original's) and indexed with the index first
  (`*(short *)((gear << 1) + (int)&gBikeSoundBSurfaceSounds)`, the `addu`'s operands
  the original's way round): a match. Through the small table with the
  base first (`(&gBikeSoundBSurfaceSounds)[gear]`), 5.
