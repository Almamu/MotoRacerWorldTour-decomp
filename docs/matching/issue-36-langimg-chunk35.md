# The game's chunk_35: the race's restart, collisions and camera (#36)

More of the race (`Own35`, chunk_34's `Own34`), its run and bikes:
- a call passed through to `SfxRestartRace` (`CModuleMr3::RestartSounds`);
- two bikes' models passed to chunk_12's `CobjetMotoHumain::Slipstream` when they're
  within 0x31000, the one whose model has its value at 0x59 set first
  (`CModuleMr3::Slipstream`);
- the camera's bike (`Cam35` at the race's 0x3EC, its bike at 0x74) of
  kind 2: its model passed to a run of functions (`MotoAi::PickLane`,
  `MotoAi::Behave`, `MotoAi::Speeds` by the bike's state, then
  `MotoAi::Steer`, `MotoAi::Ground`, `MotoAi::Turn`, `MotoAi::Wheels`,
  `MotoAi::Lean`), and the bikes of kind 2 in the race to the group at
  0x3F4 (`CModuleMr3::AiFrame`);
- parked: the bikes' states and times reset for a start
  (`CModuleMr3::RaceStart`), the clamped squared distance of two positions
  (`Race::DistanceSq`), the bikes' collisions pair by pair (`CModuleMr3::Collide`),
  the places after a step and the text when one changes
  (`CModuleMr3::UpdatePlaces`), the race restarted with the second bike placed on the
  first (`CModuleMr3::LapRestart`).

One file, `src/langimg/chunk_35.cpp`, 0x800574EC-0x800593CC.

12 functions: 7 match, 4 are parked, 1 is still asm.

## The settings

GCC 2.91.66, `-G8`, split addresses, divisions without checks, small
globals `gSkidSounds` and `gReplayCaptionEntry`.

## Notes

- **A case with its own call.** `CModuleMr3::AiFrame` calls `MotoAi::Speeds`
  with 0 for the state 1 and with a value for 2 to 4; the original's
  compare tree tests 2 first, then below 3. `case 2:` with its own call
  (the same as `case 3: case 4:`'s) gave it; with the three cases
  together GCC tested 1 first. The value is set in an `if`/`else` (`v =
  0xFF; ... else v = 0;`), not before.
- **Variables reused across loops.** `CModuleMr3::Collide`'s inner loop over
  the bike pairs uses the first loop's counter and pointer (the same saved
  registers), the outer loop new ones.
- **Parked.**
  - `CModuleMr3::Collide`: the constant 3 for the kinds' tests. The original
    loads it in `$t0` in the outer loop and hoists it to `$fp` for the
    inner loop only; GCC hoists it out of the outer loop, which shifts the
    rest by one instruction (119 off, the registers otherwise right).
    Written with `continue` or a `do` loop it didn't change.
  - `CModuleMr3::UpdatePlaces`: the race and a flag in swapped saved registers (27
    off).
  - `Race::DistanceSq`: registers and scheduling (39 off; 4 after wave 2). Matched in wave 3 (below).
  - `CModuleMr3::RaceStart`: the original keeps -1 in a saved register for the
    laps; GCC loads it in the loop (116 off).
  - `CModuleMr3::LapRestart`: the track pointer and the second argument in
    swapped saved registers, and the scheduling around three calls (155
    off, most of it shifted).
- **Still asm.** `CModuleMr3::EntryGateTime` (193 instructions), `CModuleMr3::SoundsUpdate` (172,
  with `$fp` and spills), `CModuleMr3::BikeEffects` (398) and `CModuleMr3::BikesFrame`
  (391), not tried.
- **`CModuleMr3::EntryGateTime` (fifth pass), parked.** Written with pointers to the two
  gate entries and no early returns; the racer at the other end of the gap
  is in `$t1` where the original has `$a3` (where it also compares with
  -1), and the lap in `$a3` where it has `$t2` (63 off).

## The functions

| Function | State | Notes |
|---|---|---|
| `CModuleMr3::LapRestart` | matches (group D6) | the race restarted |
| `CModuleMr3::EntryGateTime` | matches (group D29) | a gate passed, the gap shown |
| `CModuleMr3::RaceStart` | matches | the bikes reset |
| `CModuleMr3::RestartSounds` | matches | a call passed through |
| `CModuleMr3::SoundsUpdate` | matches | a bike's axes from its matrix |
| `Race::DistanceSq` | matches | a squared distance (wave 3) |
| `CModuleMr3::Collide` | matches | the collisions (a fourth argument to RaceEntry::Bump) |
| `CModuleMr3::Slipstream` | matches | two bikes' models, in order |
| `CModuleMr3::BikeEffects` | matches (group D6b) | the bikes' sounds and smoke |
| `CModuleMr3::BikesFrame` | matches | the race's frame of the bikes |
| `CModuleMr3::AiFrame` | matches | the camera's bike's model |
| `CModuleMr3::UpdatePlaces` | parked | the places: registers |

## Second pass

- `CModuleMr3::UpdatePlaces` matches: its parameter copied into a local first (`Own35 *o = race;`), which swapped the two saved registers back.
- Built with `-fmove-all-movables` (the Makefile's CFLAGS for the chunk, group A's finding in the techniques): every matched function still matches, and the parked ones it touches come closer. `CModuleMr3::RaceStart` went from 120 to 40 off and `CModuleMr3::Collide` from 119 to 34.

## Group B, more $fp functions

- `CModuleMr3::SoundsUpdate` (a bike's three axes turned by its matrix) is parked at
  167 off with the original's stack locals and calls: the original keeps
  five stack addresses in spill slots (the matrix, its translation, both
  unit vectors and the last axis) where ours folds the translation into the
  matrix plus 0x14, one slot less, which shifts every slot after.

## Group 2, wave 2

`CModuleMr3::BikesFrame` (391 instructions, untouched before) matches: the race's
frame of the bikes, nine loops over the five bikes with calls between,
several of them on the scratchpad's stack. Two things made it:

- **The scratchpad's stack**, `SPAD_STACK(top)` / `SPAD_STACK_END()` in
  `include/langimg/spadstack.h`: `$sp` stored to `gSpadStackSave` and read
  back through a register variable (`register int sp_ __asm__("$29");
  gSpadStackSave[0] = sp_;`), so GCC splits the global's address and keeps
  its `%hi` in a saved register as the original; the new `$sp` from an
  asm with `$sp` as its output (`__asm__("li\t%0, %1" : "=r"(sp_) :
  "i"(top))`), which the scheduler moves other instructions around but
  can't split. An asm `sw`/`lw` with an `"m"` operand addressed through a
  full `la`; the `li` written in C was split into `lui` and an `ori` that
  went into the call's delay slot; a volatile asm `li` stopped the
  argument loads moving above it.
- **A counter and a bike pointer of their own for each loop** (block
  locals), stepped `b++, i++`: with one `i` and one `b` for the whole
  function every loop's registers were off by one or two (100 off), and
  with `i++, b++` the counter's `addiu` came before the field pointers'.

`Race::DistanceSq` (a squared distance) from 39 to 4 off: the vectors read
into three locals and subtracted in place (`dx = a->x; ...; dx -= b->x;`),
the absolute value and the shift as two statements (`dx = IABS35(dx); dx
>>= 6;`), and the second and third squares into their own variables
(`dy *= dy;`, `return r + dy + dz;`). Left: the second square's register
(`$t1` for `$v0`); the permuter's only exact results take `dy`'s address.

## Group 2, wave 3

`Race::DistanceSq` matches: the second square into a variable of its own, `t
= dy * dy;` and `return r + t + dz;`. Squared in place (`dy *= dy;`) it
stayed in `dy`'s pseudo, which global-alloc gave `$v0`; a new pseudo is
born and dies in the block and local-alloc gives it `$t1`, as the
original, which frees `$v0` for the third test. Found by a script of
eight variants of the sums (an inline helper for the clamp and square was
much worse, 42 off).

## Fourth wave, group 3

- **`CModuleMr3::RaceStart`** (the bikes reset) matches. The gate times are cleared
  through an inline taking each one's address (`PairClear35`), so the
  address is built once per pass (the row, then the column, then 0x1A8) and
  the -1 isn't hoisted; the two tables are declared as `int`s (small
  objects, as in chunk_38), so their addresses are one `la` each, left out
  of the calls' delay slots as in the original; and the bikes' loop steps
  `b++, i++` in that order (38 off before).
- The tables' new declarations also take `CModuleMr3::LapRestart` from 155 to 143
  off.
- **`CModuleMr3::Collide`** (the collisions) is 3 off, from 33: the target bike
  is read by index (`o->m_378->m_2E8[k].m_30`, its fields at 0x2E8 plus
  their offsets) where a pointer added 0x2E8 first. Left: its model in
  `$a2` where the original has `$a3`; argument temporaries, the outer `k`
  and statement order didn't change it.

## Group 3, wave 4

- **`CModuleMr3::Collide`** (the collisions) matches: chunk_40's `RaceEntry::Bump`
  takes the other bike's model as a fourth argument (it saves `$a3` on
  entry and reads 0x10C, 0x59 and 0x64 through it), so the call is
  `RaceEntry::Bump(b, &m->m_64, &m->m_11C, m)` and the model is in `$a3` as
  in the original. No change to the function itself.

## Wave 4 (group 3d)

`CModuleMr3::BikeEffects` (381 instructions, never written before) written and
parked. For each bike in the race: a crash's sound (5, or 6 for the
bike of kind 1), then, unless it has crashed, the point ahead and the
point behind and below (a 30-degree turn, `MatRotationSV_37`), the skid
when braking hard (by the race's kind: sound 4 above some revs, or
`gSkidSounds` for the kind-0 bike), the smoke (`gSkidMarks`'s particles,
the handle in the bike's 0x538), and the engine by its revs (sounds 4
and 9, or `gEngineSounds` by the bike's kind at a random pitch). It
needed `Body35` and `Bike35` split into the fields it uses (offsets
unchanged).

What's left (about 195 instructions in an aligned diff, try_func's 324
counts the shift):
- the frame: the original's is 0x10 bigger. Its second block has the
  vectors at 0x48 and 0x58 (over the first block's matrix), the SVECTOR
  at 0x68 again, the matrix at 0x80 and the last vector at 0xA0; GCC
  reuses the first block's vector at 0x70 for it. Inline helpers for the
  turned point (locals in either order, the SVECTOR by value or in a
  nested inline) give 0xF8 or 0x100 frames instead;
- the bike's pointer in `$s4` (the original's `$s6`), the two vectors
  passed to the sounds swapped, and the constant 0x1000 loaded twice
  where the original reuses it for the sound's pitch;
- `rand() & 3` in the skid's case, computed by the original and not
  used (GCC drops the `andi`).

## Wave 7 (group 3k)

`CModuleMr3::SoundsUpdate`: 167 to 152 off. `gDisplayTable` (the font) passed through
a small alias (`extern int D_800CBC94_s asm("gDisplayTable");`): the
original's `la` with the call's delay slot left to the next statement.
The spill slot for the matrix's translation is still missing (frame 0xE0
against 0xE8): `&m.t[0]`, `&m.t`, `(char *)&m + 0x14` and the calls
written out of the inline all keep it as the matrix plus 0x14.

## Wave 8 (group 3l)

The greedy pass kept, parked: `CModuleMr3::LapRestart` (143 to 109: the camera's
`m_20` set after its position copy, a `do` around the time's
`TimeToStr`), `CModuleMr3::EntryGateTime` (63 to 53: a `do` around `gp->m_01 =
other`). Dropped: `CModuleMr3::SoundsUpdate`'s best (152 to 105) swapped
`VecSubTo(&w, ...)` after `d = VecLength(&w)`, which the
original calls the other way round; `CModuleMr3::BikeEffects`'s (324 to 305) swaps
calls that read and write the same vectors.

### Wave 8 (group 3l), second batch

`CModuleMr3::SoundsUpdate`: 152 to 11 off. The matrix's translation through a
pointer local (`Vec35 *tr = (Vec35 *)m.t;`, passed to both `Axis35`s):
the original spills it to a slot of its own, and GCC kept `(Vec35 *)m.t`
as the matrix's address plus 0x14 (a frame 8 bytes short, every slot
after it shifted). Left: the matrix's, the first unit vector's and `tr`'s
spill slots come in another order (ours `tr` at 0xA8, the matrix at
0xAC, the vector at 0xB0; the original 0xB0, 0xA8, 0xAC), whether `tr` is
set at the top of the loop, after any of the copies, or after the first
`VecRotate`, and with the first call passing `m.t` and only the
second `tr` (8 off, but the first call then builds the address again).
The permuter from the 11-off base found nothing better in 3700
iterations.

`CModuleMr3::BikeEffects`: `VecNegTo` called as returning `void` and a `do`
around `rand()` (183 to 170 aligned).

### Wave 8 (group 3l), third batch

`CModuleMr3::SoundsUpdate` matches (11 off): `tr` declared in a block around the
two `Axis35` calls instead of at the loop's top. The spill slots follow
the pseudos' order, and declared at the top `tr` came before the matrix's
and the first vector's addresses.

The safe sweep (`do`s, splits and return types only, aligned) kept:
`CModuleMr3::LapRestart` (82 to 67 aligned: `do`s around the bike's position copy
and `c->m_22`).

## Wave 11 (group 3o)

`CModuleMr3::LapRestart`: 119 to 4 off (55 to 2 aligned).
- The restart's (`Restart35`) loops through a row pointer read in each
  pass (`u32 *tt = o->m_378->m_54[n].m_t; tt[j] = -1;` and `struct
  Run35::Pair35 *row = o->m_378->m_1A8[n]; row[j].m_00 = -1; ...`): with
  the row inlined as a constant (`n` is 1 or 0) GCC had strength-reduced
  `j * 4` and `j * 8` with the row's offset folded into the counters; the
  original indexes from `j` in each pass (`sll $v0, $a1, 2`).
- The second bike's start fields in order with no `do`s (`m_22`, `m_20`,
  `m_327`, then the position copy), and `m_327` as `s8` (the original
  stores -1 from `addiu $v0, $zero, -1`).
- The lap time's `-1` test in an `if` of its own inside `if (tm > 0)`:
  with `&&` GCC drops it, the original keeps it (`beq $a1, $s3`, the -1
  in `$s3` and passed again as the last argument). That also put the
  track pointer and `k` back in `$s4`/`$s3`.
- No `do` around `TimeToStr(buf, tm, 0)`: the next call's arguments
  then come in the original's order.

Left: the second loop's address is `(m_378 + 0x1E8) + j * 8`, the
original's `(j * 8 + m_378) + 0x1E8` (and 0x1A8 in the second restart).
Not it: the pair through a pointer (`&...[n][j]`, `row + j`, from a
`Run35 *` local; 12-18 aligned), a flat index (`[0][n * 8 + j]`, 18),
`int *` with `j * 2`, the two stores swapped, `PairClear35` (the shape
right but the loop laid out one instruction longer, 5).

`CModuleMr3::EntryGateTime` (53 off, 28 aligned) tried: the place's `+ '1'` added
where it's read (`int p = r->m_40[other] + '1';`, 25 aligned but 87 by
position and one instruction more), the call's argument read in place,
the hook in a local, `other = -1` at its declaration (28-29). `other`
still takes `$t1` though nothing allocated before it holds `$a3`
(`tools/regprio.py`); the greedy sweep finds nothing on either.

## Wave 12 (group 3p)

`CModuleMr3::LapRestart` (4 off, 2 aligned): the second loop's address is
`(j * 8 + m_378) + 0x1E8` in the original (the index first, then the
race, then the row's offset). What GCC gives for each form:
- `row = o->m_378->m_1A8[n]; row[j]...` (as now): `(m_378 + 0x1E8) + j * 8`.
- `&o->m_378->m_1A8[n][j]` through a pointer, a reference, `m_1A8[n] + j`,
  `&j[m_1A8[n]]`, `(j << 3) + (char *)row`, `m_1A8[0] + (j + n * 8)`:
  the same order (12-20 aligned, some strength-reduced).
- The two stores written out in full (`o->m_378->m_1A8[n][j].m_00 = -1;`
  and the same for `m_04`): `m_378 + j * 8` with the offset in the store, but `j * 8` is
  strength-reduced and `m_378` read twice (21 aligned).
- `Restart35` as a template on `n` (the row constant in the tree):
  the offset folds into the reduced `j * 8 + 0x1E8` (18-20 aligned).
The combine dump shows the row's `m_378 + 0x1E8` is never reassociated
past `j * 8`, so the order has to come from the expression itself.
chunk_31's `Race::ResetTimes` fix (the row as `char *row = (char *)r + i *
0x40`, the pairs off `row + 0x1A8`) doesn't carry over: with `n`
constant, `row + j * 8 + 0x1A8` and `((Pair *)(row + 0x1A8))[j]` give 6-12
aligned, and the row from `j * 8` first, 12.

## Wave 13 (group 3q)

`CModuleMr3::BikeEffects` (147 aligned): checked against the matrix-idiom sweep. It
already stores its up vector through `SetVec35(&a, 0, 0x1000, 0)` (`sw
$t0, 0x4($v1)` with `$v1 = sp + 0x18`, as the original). Its frame is
otherwise the original's except one slot. The second turn block's `z`
is at 0xA0, where GCC reuses the first block's at 0x70; nothing in the
second block reads 0x70. So the first block's `z` (or a 12-byte
temporary at 0x70) is still allocated when the second block's `r` (0x80)
and `z` are, while the first block's `r` (0x48) is free again for `h` and
`k`. The `e`, `r`, `z` declaration order in either block doesn't change it.
That suggests `r` is an inline's local (a temp slot freed
after the call) with `e`/`z` the caller's, or that `z` is a temporary (not tried).

## Wave 14 (group 3r)

`CModuleMr3::BikeEffects`: 147 to 39 aligned (381 of 382 instructions), the frame
now the original's.
- The turns. It's the other way round: `z` is the inline's local, and an
  inline's local keeps its slot after the inline (a caller's block local
  doesn't). The first block declares `MATRIX r; SVECTOR e;` and calls
  `Rot35r(&r, &e, &d)` (z inside, 0x70, still taken later); the second
  declares only `e` and calls `Rot35(&e, &k)` with `r` and `z` the
  inline's: `e` 0x68, `r` 0x80, `z` 0xA0 (147 to 99). The same inline for
  both, or both inlines' forms in one block, moved other slots.
- The crash's sound: `id = m->m_58 ? 5 : 6; if (m->m_58 || kind == 1)
  ...`. The original tests `m_58` twice (`beqz` with the 6 in its slot,
  then a `bnez` with the 5): the second test is the `||`'s (to 88).
- The dead `andi $v0, $v0, 0x3` after the skid's `rand()`: two identical
  arms, `if (rand() & 3) { call; } else { call; }` (to 81; a
  workaround, commented).
- The smoke: `b->m_53C` and `m->m_34` in locals before the tests (the
  original loads both before `m_14B`'s), the `m_14B && m_538 != -1` case
  first so `SkidMarks::Start` is laid out last, and `|x|` as `(x ^ s) - s`
  (`sra`, `xor`, `subu`; `__builtin_abs` branches) (to 54).
- The engine: `g = m->m_E4;` read before `s`'s test, `g -= s;` after (to
  48); the first turn's translation zeroed as `t[0] = t[1] = t[2] = 0`
  (to 39).
- The loop body inside `if ((b->m_00 >> 6) & 1)` (`srl`, `andi`, `beqz`;
  `!b->m_f.m_in` gave `andi 0x40`, a `continue` on the test an `xori`).
Left: the revs' drop (`dr`) and the position swap `$s4`/`$s5`, the
engine's `s` and `g` are in `$s3`/`$s4` where the original has `$s1`/`$s3`
(declaration order changes nothing), the spill slots of `&mat->t` and
`&m->m_138` (0xBC, 0xC0) are swapped, the first turn's zeros are stored
two insns late, and the second block keeps `&d` in `$s0` where the
original rebuilds it. A `Pool35 *` local for `gSkidMarks` changes nothing
yet (kept: the original loads it once into `$t0`).

## Wave 15 (group 3r)

`CModuleMr3::BikeEffects`: 39 to 33 aligned.
- The spill slots: `&m->m_138` in a local `ang` declared after `pos` and
  `vel` and set just before its first call gets 0xBC and `&mat->t` 0xC0,
  as the original (to 35). Set at the top of the loop, or declared first,
  it gets the right slot but its register moves (38-46).
- The second turn's zeros as `r.t[0] = r.t[1] = r.t[2] = 0` (to 33). The
  first turn keeps the same form (`Rot35r`).
Left, all registers: `dr` and `pos` in `$s4`/`$s5` swapped; the engine's
`s` and `g` in `$s3`/`$s4` where the original has `$s1`/`$s3` (it loads
`m_E4` into `$v0` and subtracts on both sides of `s`'s clamp); the second
block's `&d` kept in `$s0`; the kind's reload two insns later.

## Wave 16 (group 3s)

`CModuleMr3::BikeEffects`: 33 to 10 aligned, every register now the original's.
- The engine: `m_E4` into its own local before `s`'s clamp and `g = top -
  s;` after: the subtraction on both sides of the branch (one in the
  delay slot), as the original (33 to 36 alone: `g` moved to `$s6`).
- The second block's `&d`: the transform as an inline, `Xform35(mat, &h,
  &d)` (`VecRotate(m, in, out); VecAdd(out, m->t);`). The
  inline's `out` is the argument itself, so `&d` is built for each call
  instead of a pseudo that local alloc put in `$s0`; `&h` then gets `$s0`
  and `s`/`g` `$s1`/`$s3` (to 17). A `Vec35 *pd = &d;` local instead
  gets a register or a stack slot of its own (24-36). The same inline for
  the first block's transform (`&c` to `a`) is worse (24).
- `dr = rev - m->m_114;` after `VecNegTo` (to 10): `dr`'s priority
  (8 refs over 73 insns before) then passes `b`'s and it takes `$s5`.
  The original computes it before the call (its `subu` is in the call's
  delay slot), so seven insns there are scheduled differently; a load of
  `m_114` into `dr` before the call and the subtraction after is 20.
Left: that schedule, and the kind's reload (`lw $t1, 0xB4($sp)`) after
the table's `lui` instead of before (index forms `kind[gEngineSounds]`,
`*(gEngineSounds + kind)`, an unsigned index: no change). The skid's two
identical arms are still the workaround.

## Group 3t's pass

- `CModuleMr3::BikeEffects` (10 to 1 aligned). `dr = rev - m->m_114;` back before
  `VecNegTo` (its `subu` in the call's delay slot, as the original):
  the seven insns' schedule is right, but `dr`'s priority (3 * 8 / 73)
  falls below `b`'s (4 * 29 / 327) and they swap `$s5`/`$s6` (17 aligned).
  A `do { } while (0)` around the first skid arm's `if (dr < -0x800)`
  weighs that use as a loop's, `dr` passes `b` and takes `$s5`: 1 aligned,
  a workaround (commented). A `do` around `dr`'s set instead is 278 off.
  Left: the kind's reload after the engine table's `lui` (2 insns
  swapped). The `.greg` shows the table's `high`/`lo_sum` emitted before
  the reload in every form tried (a pointer to the table, an inline taking
  the index, the index computed in a statement of its own, `*(T + kind)`,
  `(char *)T + (kind << 2)`, `kind` unsigned or `u8`, the id's test
  folded into the `if`).
- `CModuleMr3::EntryGateTime` (28): the `.greg` says why `other` skips `$a2`/`$a3`:
  it conflicts with `b` (prefers `$a1`/`$a2`), `who` (`$a2`) and `g * 8`
  (pseudo 93, `$a1`/`$a3`: its `sll $a1, $a3, 3` reads the parameter's
  `$a3`), all of lower priority. `g * 8` lives from the entry to both
  `q`s (the original reuses `$a1` there too), so its preference can't be
  dropped by shortening it. `who`/`other` set in another order, `w !=
  other` and `t != (u32)other` in the else arm (CSE canonicalises the
  -1): no change. In the else arm ours compares with `who` (`$a2`), the
  original with `other`: CSE picks the class head by the longer life, so
  in the original `other` likely outlives `who`.
- `CModuleMr3::LapRestart` (2 aligned): `PairClear35` (moved above `Restart35`)
  for the second loop gives the original's index-first `addu` and
  `addiu` (a local pointer or a direct `m_1A8[n][j]` adds the base first),
  but the loop's `slti` lands after the stores so the delay slot is
  filled from the loop's top (5 aligned): not kept.

## Group 3u

- `CModuleMr3::BikeEffects` (1 aligned, unchanged). The scheduler's verbose dumps
  (`-fsched-verbose=5`, docs/matching_techniques.md) explain the swap.
  Expand emits the table's `high`/`lo_sum` before the index's `sll`
  whatever the form, and sched1 keeps that order (equal priorities, ties
  by insn order). With `int off = kind << 2;` in a statement before the
  lookup, sched1 does put the `sll` first and reload's `lw $t1` of `kind`
  goes before it. But sched2 then has that load and the `lui` ready in
  the same cycle and places the load later (the hazard tie-break), so
  the output is still `lui`, `lw`, `addiu`, `sll` (5 aligned: the
  registers move too). A pointer to the table set at the top
  (`int *tab = gEngineSounds;`) is rematerialized by reload next to the
  `addu`, after the `sll` and into `$t1`, the reload register of `kind`
  (6 aligned). Also no change: the table as a struct member
  (`gEngineSounds.a[kind]`) or a row of a 2-D array (`[0][kind]`).
- `CModuleMr3::LapRestart` (2 aligned): `PairClear35(&o->m_378->m_1A8[n][j])` in
  the restart loop gives `(plus run (j * 8))`, and local alloc ties the
  sum to the run's register (`$v0`). The loop's `slt` also wants `$v0`,
  so it has to wait for the stores (an anti-dependence), and the delay
  slot is filled from the loop's top. The original adds into the
  index's register, with `run` in `$v1`, so its `slt` is free to go
  before the stores. Spelling the address `j + row`, `&j[row]`, by
  bytes either way round, or through a local `Run35 *`: the same (5). Casts
  that put `j * 8` first change the loop (200 instructions).

## Group 3v

`CModuleMr3::BikeEffects` (1 aligned): in sched2, the case block's reload (`lw $t1,
0xB4($sp)`) only feeds the `sll`. Scheduling backward from the `addu`,
the `sll` is placed first, and the reload is then ready together with
the table's `addiu` and `lui`. At equal priority the load always wins
the tie, so it comes out after the `lui`. The original's order (`lw`,
`lui`, `addiu`, `sll`) needs the `lui` to have a higher priority than
the reload in that block, which none of the earlier forms of `T[kind]`
give.

## Group 3y

`CModuleMr3::BikeEffects` (2 off, the kind's reload after the table's `lui`): the
table read as a struct's array field, through a cast to `int (*)[9]`,
through its address cast, by a byte offset, or with the index `(u32)`:
all 2.

Greedy sweeps on `CModuleMr3::LapRestart` (2) and `CModuleMr3::EntryGateTime` (28): nothing better.

## Group 3ag (permuter)

- `CModuleMr3::BikeEffects` (1 aligned): 35 min (`-j1`), about 16k iterations,
  best = base (score 60). Nothing to write up.
- `CModuleMr3::LapRestart` (2 aligned): an earlier run was stopped after about 240
  iterations. Rerun for 35 min: 25.2k iterations, nothing beat the base
  (score 140).

## Group 3ah (assignment sweeps)

- `CModuleMr3::BikeEffects` (1 aligned, unchanged). Two exhaustive sweeps of
  variable assignment (`tools/sweep.py edits`, `-j1`): the engine case's
  three values (the table's id, the rand result, the pitch) in every
  assignment to a fresh local or a variable dead there (`s`, `g`, `v`,
  `top`, `dr`, `rev`, `f`, `kind`), the rand result inline or in its own
  statement: 666 variants; the engine block's four values (the clamped
  revs, the top, the gap, the volume) over the same variables, every
  assignment their lives allow: 1259 variants. None better: the
  registers already match, and the swap is sched2's tie (Group 3v).
- `CModuleMr3::LapRestart` (2 aligned, unchanged). The restart's two clearing
  loops, every way of holding their values: the first loop through `tt`,
  direct or a run pointer; the pair's address as `row[j]`, a pointer to
  `&m_1A8[n][j]` or `m_1A8[n] + j`, direct, or through an inline taking
  it; the run in a local or not; the second loop's index `j` or its own;
  the -1 a literal or a local (216 variants). Also chunk_31's matched
  `Race::ResetTimes` form (the race at the row as bytes, `0x1A8` added for
  the pairs) and six byte-offset spellings: 6 to 19 aligned. None better.

## Group 3ak (long permuter runs, `-j4`, 90 min)

Weights favouring natural rewrites, `--keep-prob 0.7` (see chunk_40's
write-up).

- `CModuleMr3::BikeEffects` (1 aligned, unchanged): 71k iterations, base score 60,
  best 10, invalid: it puts `g = kind;` under `case 7:` (before `case 8:`'s
  label, so case 8 reads a stale `g`) and indexes the table with `g`,
  plus a dead `if` and a temp for `pos`. That puts the kind's reload
  before the table's `lui` as the original (the order is right, 2 aligned
  with the copy alone), but in `g`'s `$s3` rather than `$t1`. The copy
  inside the case block (`g = kind;` or a fresh local before the lookup)
  is the base's 1; the shared case moved first in the switch is 28.
- `CModuleMr3::LapRestart` (2 aligned, unchanged): 107k iterations, nothing beat
  the base (score 140).
- `CModuleMr3::BikeEffects` again, 60 min (`-j4`) with the default weights and
  `--keep-prob 0.85`: 36k iterations, best 10 with the same invalid idea
  (`g = kind;` under `case 3:`, before the other labels, the lookup
  through `g`).

## Group D5

- `CModuleMr3::EntryGateTime` (28 aligned, unchanged). The lap compared as
  `q->m_04 == e->m_04` (or `e->m_04` stored straight from `b->m_lap` with
  no `lap`): CSE folds it to the same code. `lap`, `who` and `other`
  each `int`, `s8`, `short`, `u8` or `unsigned` (124 variants): none
  better. The `-1` tests written against `other` (`w != other`, `t !=
  (u32)other`, `who != other`) and `who` set before or after `other`: 28
  or 29. `other` as the parameter `g` (its hard register preference is
  `$a3`, the original's `other`; the row index through a copy): 34. A
  60-minute `-j4` permuter run (base score 1280, best 710): its finds
  drop the `gRaceGap` test or compute `p + '1'` in a function-scope
  variable before it (25 aligned but 194 instructions).

## Group D5c

- `CModuleMr3::EntryGateTime` (28 aligned, unchanged). `lap`, `who`, `other` and `dt`
  declared in all 24 orders give 28 each, so the pseudo numbers don't
  decide anything here. The `-dg` dump agrees with Group 2's reading.
  `other` (priority 3462) conflicts with `g * 8` (pseudo 93, 1509, which
  prefers `$a1`/`$a3`), `who` and `b` (`$a2`). All three rank below it, so
  `prune_preferences` puts their registers in its `regs_someone_prefers`
  and pass 0 skips `$a2` and `$a3`. For the original's `$a3`, either
  `g * 8` would have to outrank `other` (about 2.3 times its references
  per insn), or `other` would need a preference of its own for `$a3`.

## Group D6

- `CModuleMr3::LapRestart` matches. In the restart's second loop the original
  adds `j * 8` to the race first, then the row's base (`addu $v0, $v0,
  $v1`, `addiu $v0, $v0, 0x1E8`), and stores at 0 and 4. Two things had
  to hold. The sum's first operand must be `j * 8`: local alloc ties the
  sum to its first operand when that dies, so `race + j * 8` takes the
  race's register and the loop's `slt` has to wait. That needs integer
  arithmetic, `(RaceSplit *)(j * 8 + (int)o->m_race)`, because pointer
  arithmetic always puts the pointer first. And the base must be added
  to the same variable, `q = ((Race *)q)->m_1A8[n];`. Written as one sum,
  or through a second variable, CSE finds `(plus t 0x1E8)` still valid
  and folds the base into the stores' offsets (`sw 0x1E8($v0)`, 6
  aligned). Reassigning `q` changes the register the sum lives in, so
  that equivalence is gone and the `addiu` stays.
- `CModuleMr3::BikeEffects` (1 aligned, unchanged), why the swap is sched2's. The
  case block is the reload `lw $t1` (kind), the `lui`/`addiu` of the
  table, `sll`, `addu`, `lw`, `bltz`. sched.c schedules backwards, and
  priorities only grow along true dependences, so the reload and the
  `lui` (no inputs in the block) are both priority 1. The reload is ready
  two cycles after the `sll` is placed (the load's latency). The `lui`
  is ready one cycle after the `addiu`. For the original order (`lw`,
  `lui`, `addiu`, `sll`), the cycle that places the `lui` must come
  before the reload is ready. That needs `lui`'s cycle to be at most
  `sll`'s plus 1. But the `lui` is two insns above the `sll`, so its
  cycle is at least `sll`'s plus 2. At that point both are ready, and
  `schedule_select` takes the load (the greater potential hazard). No C
  gets past this while the address is split. With the table's address as
  one insn (an unsplit `la` that the assembler expands), the `la` goes
  right after the `sll` and the reload after it, which is the original's
  order. In this split-address chunk (2.91.66), only reload makes such a
  `la`, when it puts a pseudo's equivalent constant back in. A pointer
  to the table set once per bike (`tab = gEngineSounds;` after `m =
  BIKE35(b);`, `tab[kind]` in the case) is spilled with `REG_EQUIV`
  (no saved register is free), and reload puts the `la` back in. It
  goes into `$t1`, though, the function's only spill register (`Spilling
  reg 9` in `-dg`). That makes it anti-dependent on the `sll`'s read of
  the kind's reload, so it is placed after the `sll` (4 aligned). The
  original's `la` is in `$v1`, so it was most likely a copy of such a
  pseudo into a local, `(set (reg v1) (reg tab))`, which reload turns
  into `la $v1`. CSE and combine remove every copy of that kind found so
  far. The whole function with `-mno-split-addresses` is 28 aligned.

## Group D6b

- `CModuleMr3::BikeEffects` matches (1 aligned before). Group D6 found that only a
  one-insn `la` of the engine's table lets sched2 put the kind's reload
  above the address. Declaring the table small to cc1 gives that `la`
  without reload: `extern int D_800C68DC_s asm("gEngineSounds");`, read as
  `(&D_800C68DC_s)[kind]`. mips.md's `movsi` only splits an address that
  `mips_check_split` accepts, and it refuses small-data symbols. The
  chunk's `--small-externs=gSkidSounds,gReplayCaptionEntry` keeps maspsx from
  putting the alias in `$gp`, so the assembler expands the `la` to the
  original's `lui`/`addiu` in `$v1`. The chunk's cc1 `-G` is unchanged
  (the alias does it for this one table).

## Group D8

- `CModuleMr3::EntryGateTime`: 28 -> 25 aligned. The gap's block read the race
  through a local (`Race *r = o->m_race;`); written `o->m_race->...` at
  both uses, as #916's `CobjetMotoHumain::PoseParts`. Group X1's sweep measured it
  (docs/matching_techniques.md, "Pointers and locals") but left the
  chunk to group D6b; applied here.

## Group D29

- `CModuleMr3::EntryGateTime` matches (25 aligned before). Two changes, then one
  reuse of a variable:
  - the `do { } while (0)` around `gp->m_01 = other;` (wave 8's sweep)
    dropped: 25 aligned still, 4 runs out of place, one instruction
    short;
  - the place passed with its `'1'` added before the hook's test (`int p
    = o->m_race->m_placeOf[other] + '1';`): the original adds it in the
    test's delay slot. 21 aligned, 0 runs out of place, so registers
    only: `other` in `$t1` where the original has `$a3`, the lap in
    `$a3` for `$t2`;
  - that sum written back into `other` (`other = ... + '1';`, passed as
    the call's fourth argument). `other` then dies into the argument's
    `$a3`, and global alloc gives it that preference of its own, so the
    lower-priority `g * 8` and `who` (whose preferences for `$a3` and
    `$a2` made pass 0 skip them, groups 2 and D5c) no longer keep it
    out. With `other` in `$a3`, `j`/`w` take `$t1` and the lap `$t2`.
  Writing the gate index `g` itself as `other` (its `$a3` from the
  entry) gives `other` the register too, but the row offset `g * 8` then
  takes `other`'s place in the preferences: 22 aligned with the offset
  in a local of its own, 60 through a copy of `g`. The two placement blocks (`{ int p2 =
  ...; gp->m_02 = p2; }`) stay: assigned directly, 4 runs out of place.
