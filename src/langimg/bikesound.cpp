#include "common.h"
// sfx.h before bikesound.h: GCC writes the file's .sbss in the order its
// globals were first declared, and the original has sfx.h's first
#include "langimg/sfx.h"

#include "cdaudio.h"
#include "langimg/bikesound.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/replay.h"
#include "langimg/scenesound.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <stdlib.h>

/* The sound entries' classes and their manager
 * (docs/matching/issue-47-langimg-chunk46.md) */

// sfx.h's and bikesound.h's: commons (-fconserve-space), the static
// initializer building the objects in this order (the sound world, then the
// bikes' sounds); in .sbss in psylink's order of their names (maspsx_plus.py,
// "Commons"), gSndWorld (over SBSS_MAX bytes) in .bss (0x800D11D0-0x800D2ED0)
int gSfxRaceKind;
int gSfxRaceTrack;
SndWorld gSndWorld;
BikeSounds gSfxMotoSounds[5];
int gSfxRaceSelectedBike;

extern short gBikeSurfaceSoundsSpeed[8], gBikeSurfaceSoundsMotocross[8],
    gBikeSurfaceSounds[12];

BikeSound::BikeSound() { Setup(); }

void BikeSound::Setup() {
  m_voice = -1;
  Reset();
}

void BikeSound::Reset() {
  m_groundTime = 0;
  m_lastSurface = 0;
  m_surface = 0;
  Stop();
}

void BikeSound::Stop() {
  if (m_voice != -1) {
    gSndWorld.Stop(m_voice);
    m_voice = -1;
  }
}

// The voices' bank through a second name for its address (gSndWorldB: with one
// name CSE shares the address with SndWorldStopVoice's inlined gSndWorld and
// keeps the first call's high half in $s1 for the later ones (61 of 121 off),
// which pushes the saved registers one along; the file's -G5956 doesn't make
// the 0x1D00 bytes small, and -G8192 changes Stop's and others' order). The
// entry read once after the three arms (with it read in each arm, the scheduler
// kept that load ahead of the speed's sign, which then took a register the
// original leaves free), the speed's absolute value a variable of its own, and
// the -1 in a local kept in $s0 for the second test.
extern SndWorld gSndWorldB asm("gSndWorld");
/* The rolling sound: by the surface under the rear wheel
 * (MotoBase::RearSurface; the table by the race's kind), its volume from the
 * speed. */
void BikeSound::Update(RaceEntry *b) {
  MotoBase *r = b->m_bike;
  short *t;
  int k;
  int sp;
  int vol;
  int none;
  int a;
  s8 g;

  if (r->m_onGround) {
    m_groundTime = gTimer.m_now.m_t;
  }
  m_lastSurface = m_surface;
  {
    int n = r->RearSurface();

    m_surface = n;
    sp = r->m_forwardSpeed;
    g = n;
    if (gSfxRaceKind != 5) {
      t = gBikeSurfaceSounds;
      if (gSfxRaceKind == 1) {
        t = gBikeSurfaceSoundsMotocross;
      }
    } else {
      t = gBikeSurfaceSoundsSpeed;
    }
    k = t[g];
  }
  a = (sp ^ (sp >> 31)) - (sp >> 31);
  if (a > 0) {
    if (a > 0x13FFF) {
      vol = 0x7F;
    } else {
      vol = a * 127 / 0x14000;
    }
  } else {
    vol = 0;
  }
  none = -1;
  if (vol && k != none && !b->m_crashing) {
    if ((s8)m_lastSurface != g) {
      SndWorldStopVoice(&m_voice);
    }
    if (m_voice == none) {
      int n = gSndWorldB.Play(k, 0);

      m_voice = n;
      gSndWorldB.Restart(n);
    }
    gSndWorldB.SetVolume(m_voice, vol);
  } else {
    SndWorldStopVoice(&m_voice);
  }
}

void BikeSoundB::Setup() {
  BikeSound::Setup();
  m_voices[0] = -1;
  m_voices[VOICE_ENGINE] = -1;
  m_voices[VOICE_RUMBLE] = -1;
  m_voices[VOICE_SKID] = -1;
  Reset();
}

void BikeSoundB::Reset() {
  BikeSound::Reset();
  m_lastMode = 1;
  m_pitchAdd = 0;
  m_rumbleTime = 0;
  m_rumbleOn = 0;
  Stop();
}

void BikeSoundB::Stop() {
  BikeSound::Stop();
  SndWorldStopVoice(&m_voices[0]);
  SndWorldStopVoice(&m_voices[VOICE_ENGINE]);
  SndWorldStopVoice(&m_voices[VOICE_RUMBLE]);
  SndWorldStopVoice(&m_voices[VOICE_SKID]);
}

// The second kind's sounds by surface
extern short gBikeSoundBSurfaceSounds[16];

// The curves as if/else (each arm's shift straight into the variable, as the
// original's; as a ?: the shift is distributed into a temporary, then copied),
// the game's mode read into a local before the second curve, the shifted slip a
// variable of its own, and the surface's table indexed with the index first.
/* The second kind's sound: the engine's (from the base's), its pitch and volume
 * from the engine's speed against the gear's, a rumble toggled at random, and
 * the skid's by the wheel's slip. */
void BikeSoundB::Update(RaceEntry *b) {
  MotoBase *r;
  int rpm;
  int sp;
  s8 c149, c148, c14A;
  int e4;
  Vector3 p, q;
  int surf;
  int slip, mode, t0, base, vol, lo, hi, pitch, k;
  int lin;
  int sk;
  int kind;
  int e; // the curved engine speed again, for the comparisons (the original's
         // copy in $a2)

  BikeSound::Update(b);
  r = b->m_bike;
  rpm = r->m_revs;
  sp = r->m_forwardSpeed;
  c149 = r->m_throttleHeld;
  c148 = r->m_throttleOn;
  c14A = r->m_braking;
  e4 = r->m_wheelSpeed;
  p = r->m_pos;
  q = r->m_baseVelocity;
  surf = (s8)m_surface;
  if (sp < 0) {
    sp = 0;
  }
  slip = e4 - sp;
  mode = 0;
  if (slip < 0) {
    slip = 0;
  }
  lin = 0xB33;
  if (rpm < lin) {
    rpm = rpm * lin >> 12;
  } else {
    rpm = rpm * rpm >> 12;
  }
  t0 = 0;
  if (sp < 0x28 && c14A) {
    t0 = c148 != 0;
  }
  if (rpm < 0) {
    rpm = 0;
  }
  if (b->m_crashing) {
    rpm = 0;
    slip = 0;
  }
  kind = gSfxRaceKind;
  base = r->m_idleRevs + 0x98;
  if (base < lin) {
    base = base * lin >> 12;
  } else {
    base = base * base >> 12;
  }
  e = rpm;
  if (base < e) {
    if (e < base + 0x51) {
      vol = ((e - base) << 6) / 81 + 0x3F;
    } else {
      vol = 0x7F;
    }
  } else {
    vol = 0x3F;
  }
  lo = 0x666;
  if (kind == 6) {
    hi = 0x2999;
  } else {
    lo = 0x599;
    if (!gSfxRaceSelectedBike) {
      lo = 0x666;
      hi = 0x1E66;
    } else {
      hi = 0x2000;
    }
  }
  if (e > 0) {
    if (rpm < 0x1000) {
      pitch = lo + (hi - lo) * e / 4096;
    } else {
      pitch = hi;
    }
  } else {
    pitch = lo;
  }
  if (!vol) {
    SndWorldStopVoice(&m_voices[VOICE_ENGINE]);
    SndWorldStopVoice(&m_voices[VOICE_RUMBLE]);
  } else {
    int now;

    if ((c149 && !c14A) || t0) {
      mode = 2;
    } else {
      mode = 3;
    }
    k = gSndWorld.NoteLoop(0x4A);
    if (m_voices[VOICE_ENGINE] == -1) {
      int f = (r->m_human != 0) << 8;
      int h = gSndWorld.Play(0x4A, f);

      m_voices[VOICE_ENGINE] = h;
      gSndWorld.SetLoop(h, k);
      gSndWorld.Restart(m_voices[VOICE_ENGINE]);
      if (f) {
        h = gSndWorld.PlayPaired(0x68, 0x200, m_voices[VOICE_ENGINE]);
        m_voices[VOICE_RUMBLE] = h;
        gSndWorld.Restart(h);
      }
    }
    now = gTimer.m_now.m_t;
    if ((u32)m_rumbleTime < (u32)now) {
      // the rumble on or off for a random time; the range n is set in each
      // arm (a variable set twice: its constant stays in a saved register
      // across rand(), as the original's)
      int d, n;

      if (m_rumbleOn ^= 1) {
        n = 500;
        d = rand() % n;
        mode = 2;
        d += 500;
      } else {
        n = 6000;
        d = rand() % n;
        mode = 2;
        d += 4000;
      }
      m_rumbleTime = now + d;
    }
    gSndWorld.SetPitch(m_voices[VOICE_RUMBLE], m_rumbleOn << 12);
    gSndWorld.SetVolumePitch(m_voices[VOICE_ENGINE], vol, pitch + m_pitchAdd);
  }
  sk = slip >> 4;
  m_lastMode = mode;
  if (sk > 0) {
    if (sk < 0xCCC) {
      vol = sk * 127 / 0xCCC;
    } else {
      vol = 0x7F;
    }
  } else {
    vol = 0;
  }
  if (sk > 0) {
    if (sk < 0x800) {
      pitch = (0x1333 - 0x1599) * sk / 0x800 + 0x1599;
    } else {
      pitch = 0x1333;
    }
  } else {
    pitch = 0x1599;
  }
  if (vol && !b->m_crashing) {
    int id = gBikeSoundBSurfaceSounds[surf];

    if ((s8)m_lastSurface != surf) {
      SndWorldStopVoice(&m_voices[VOICE_SKID]);
      if (id == 0x55) {
        int h = gSndWorld.Play(0x63, 0);

        gSndWorld.SetVolume(h, 0x7F);
        gSndWorld.Restart(h);
      }
    }
    if (m_voices[VOICE_SKID] == -1) {
      int h = gSndWorld.Play(id, 0);

      m_voices[VOICE_SKID] = h;
      gSndWorld.Restart(h);
    }
    gSndWorld.SetVolumePitch(m_voices[VOICE_SKID], vol, pitch);
  } else {
    SndWorldStopVoice(&m_voices[VOICE_SKID]);
  }
}

void BikeSoundA::Setup() {
  BikeSound::Setup();
  m_voices[VOICE_IDLE] = -1;
  m_voices[VOICE_ENGINE] = -1;
  m_voices[VOICE_RUN] = -1;
  m_voices[VOICE_SKID] = -1;
  m_voices[4] = -1;
  m_unused28 = 0;
  m_wasInAir = 3;
  m_lastVy = 0;
  m_unused2A = 0;
  m_idleLength = 0;
  m_sampleNext[0] = 0;
  m_sampleNext[1] = 0;
  m_sampleNext[2] = 0;
  m_sampleNext[3] = 0;
  m_sampleNext[4] = 0;
  m_sampleNext[5] = 0;
}

void BikeSoundA::Reset() {
  BikeSound::Reset();
  Stop();
}

void BikeSoundA::Stop() {
  BikeSound::Stop();
  SndWorldStopVoice(&m_voices[VOICE_IDLE]);
  SndWorldStopVoice(&m_voices[VOICE_ENGINE]);
  SndWorldStopVoice(&m_voices[VOICE_RUN]);
  SndWorldStopVoice(&m_voices[VOICE_SKID]);
  SndWorldStopVoice(&m_voices[4]);
}

// A list of loop starts (with BikeSoundSet, the layout of this file's
// gBikeSoundSets, read only here): each time its sound starts, the next one is
// where it loops from (SndWorld::SetLoop)
struct SampleList {
  int *m_samples;
  int m_count; // how many
};
// The first kind's loop starts for a race kind and bike: the engine's (low
// revs, high revs, on a shift, landing), the run's and the skid's
struct BikeSoundSet {
  SampleList m_low;     // below 0x4CC
  SampleList m_high;    // above
  SampleList m_shift;   // on a shift
  SampleList m_landing; // landing
  SampleList m_run;     // the run sound's (off the throttle)
  SampleList m_skid;    // the skid's
};
// The sets by race kind (motocross, supercross, freestyle, the others; the
// bikes share the last two) and bike (gGameState.m_bike)
extern BikeSoundSet gBikeSoundSets[4][2];

// A list's next sample (-1 when empty), the index stepped round
static inline int NextSample(SampleList *l, s8 *ix) {
  int r = -1;

  if (l->m_count) {
    int i = *ix;

    r = l->m_samples[i];
    i++;
    if (l->m_count == i) {
      i = 0;
    }
    *ix = i;
  }
  return r;
}

/* The first kind's sound: the engine's (from the base's), a landing's, the
 * engine's samples by gear and speed, the skid's and the idle's. */
void BikeSoundA::Update(RaceEntry *b) {
  MotoBase *r;
  int air, c149, rpm, sp, shift, bk, eng;
  int idle, run, skid;
  Vector3 p, q;
  BikeSoundSet *set;
  int k;

  BikeSound::Update(b);
  r = b->m_bike;
  {
    s8 g1 = r->m_lastGearShown;
    s8 g0 = r->m_gearShown;

    air = r->m_onGround;

    c149 = r->m_throttleHeld;
    rpm = r->m_revs;
    sp = r->m_forwardSpeed;
    p = r->m_pos;
    q = r->m_baseVelocity;
    if (sp < 0) {
      sp = 0;
    }
    shift = 0;
    if (g1 != g0) {
      shift = g0 != 0;
    }
  }
  if (!m_wasInAir && air) {
    int y = q.vy >> 8;
    int vol;
    int h;

    y = (y ^ (y >> 31)) - (y >> 31);
    if (y > 0) {
      if (y < 0x80) {
        vol = y * 127 / 128;
      } else {
        vol = 0x7F;
      }
    } else {
      vol = 0;
    }
    h = gSndWorld.Play(0x60, 0);
    gSndWorld.SetVolume(h, vol);
    gSndWorld.Restart(h);
  }
  if (gSfxRaceKind != 1) {
    if (gSfxRaceKind != 2) {
      k = 3;
      if (gSfxRaceKind == 4) {
        k = 2;
      }
    } else {
      k = 1;
    }
  } else {
    k = 0;
  }
  eng = 0;
  bk = gGameState.m_bike;
  idle = 0;
  run = 0;
  skid = 0;
  set = &gBikeSoundSets[k][bk];
  if ((rpm < r->m_idleRevs + 0x98 && !c149) || b->m_crashing) {
    idle = 1;
  } else if ((u32)(gTimer.m_now.m_t - m_gripTime) >= 0x33 && !air) {
    skid = 1;
  } else if (c149) {
    eng = 1;
  } else {
    run = 1;
  }
  if (!eng) {
    SndWorldStopVoice(&m_voices[VOICE_ENGINE]);
  } else {
    int pt;

    if (shift || !m_wasInAir) {
      SndWorldStopVoice(&m_voices[VOICE_ENGINE]);
    }
    if (m_voices[VOICE_ENGINE] == -1) {
      int smp;
      int h;
      SampleList *l;
      s8 *ix;

      // A workaround: in a do { } while (0), smp then outranks the sound
      // table's address for $s1
      // (docs/decomp.md, "Steering that stays")
      do {
        smp = -1;
      } while (0);
      if (!m_wasInAir) {
        l = &set->m_landing;
        ix = &m_sampleNext[3];
      } else if (shift) {
        l = &set->m_shift;
        ix = &m_sampleNext[1];
      } else if (rpm < 0x4CC) {
        l = &set->m_low;
        ix = &m_sampleNext[0];
      } else {
        l = &set->m_high;
        ix = &m_sampleNext[2];
      }
      if (l->m_count) {
        int i = *ix;

        smp = l->m_samples[i];
        i++;
        if (i == l->m_count) {
          i = 0;
        }
        *ix = i;
      }
      h = gSndWorld.Play(0x4A, 0);
      m_voices[VOICE_ENGINE] = h;
      if (smp != -1) {
        gSndWorld.SetLoop(h, smp);
      }
      gSndWorld.Restart(m_voices[VOICE_ENGINE]);
    }
    pt = 0x1000;
    if (gSfxRaceKind != 3) {
      if (rpm > 0) {
        if (rpm >= 0x1000) {
          if (!bk) {
            pt = 0x1333;
          }
        } else if (!bk) {
          pt = rpm * 0x733 / 4096 + 0xC00;
        } else {
          pt = rpm / 4 + 0xC00;
        }
      } else {
        pt = 0xC00;
      }
    }
    gSndWorld.SetPitch(m_voices[VOICE_ENGINE], pt);
  }
  if (!skid) {
    SndWorldStopVoice(&m_voices[VOICE_SKID]);
  } else if (m_voices[VOICE_SKID] == -1) {
    int smp = NextSample(&set->m_skid, &m_sampleNext[5]);
    int h = gSndWorld.Play(0x53, 0);

    m_voices[VOICE_SKID] = h;
    if (smp != -1) {
      gSndWorld.SetLoop(h, smp);
    }
    gSndWorld.Restart(m_voices[VOICE_SKID]);
  }
  if (!run) {
    SndWorldStopVoice(&m_voices[VOICE_RUN]);
  } else {
    if (m_voices[VOICE_RUN] == -1) {
      int smp = NextSample(&set->m_run, &m_sampleNext[4]);
      int h;

      m_idleLength = gSndWorld.NoteLength(0x4E) - 1000;
      h = gSndWorld.Play(0x4E, 0);
      m_voices[VOICE_RUN] = h;
      if (smp != -1) {
        gSndWorld.SetLoop(h, smp);
      }
      gSndWorld.Restart(m_voices[VOICE_RUN]);
      m_idleStart = gTimer.m_now.m_t;
    }
    if (m_voices[VOICE_RUN] != -1 &&
        (u32)m_idleLength < (u32)(gTimer.m_now.m_t - m_idleStart)) {
      idle = 1;
    }
  }
  if (!idle) {
    SndWorldStopVoice(&m_voices[VOICE_IDLE]);
  } else if (m_voices[VOICE_IDLE] == -1) {
    int h = gSndWorld.Play(0x48, 0);

    m_voices[VOICE_IDLE] = h;
    gSndWorld.Restart(h);
  }
  m_wasInAir = air;
  m_lastVy = q.vy;
}

void BikeSounds::Setup() {
  m_a.Setup();
  m_b.Setup();
  m_lastOnGround = 1;
  m_slideVoice = -1;
}

void BikeSounds::Stop() {
  m_a.Stop();
  m_b.Stop();
  if (m_slideVoice != -1) {
    gSndWorld.Stop(m_slideVoice);
    m_slideVoice = -1;
  }
}

void BikeSounds::Reset() {
  m_a.Reset();
  m_b.Reset();
}

/* The file's .data (0x800C7F94): a header's colours nothing reads, then the
 * bikes' loop starts, each list named by its set (race kind and bike, as
 * BikeSoundA::Update picks it) and its sound; then the sets
 * (gBikeSoundSets) and the sounds by the rear wheel's surface. */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
// Two rows of seven, nothing reads them (0x1333 is the first bike's highest
// engine pitch in BikeSoundA::Update, 0x79 and 0x800 are in both)
static int sUnreadEngineParams[2][7] UNUSED = {
    {0x599, 0x14CC, 0x400, 0x1333, 0x79, 0x800, 0x0},
    {0x333, 0x2666, 0x333, 0x1CCC, 0x79, 0x800, 0x0}};
int gMotocrossBike0LowLoops[1] = {0};
int gMotocrossBike0HighLoops[2] = {365, 750};
int gMotocrossBike0ShiftLoops[2] = {748, 1528};
int gMotocrossBike0LandingLoops[2] = {365, 750};
int gMotocrossBike0RunLoops[5] = {0, 192, 328, 972, 1649};
int gMotocrossBike0SkidLoops[4] = {0, 139, 241, 483};
int gMotocrossBike1LowLoops[1] = {0};
int gMotocrossBike1HighLoops[1] = {0};
int gMotocrossBike1ShiftLoops[2] = {315, 1009};
int gMotocrossBike1LandingLoops[2] = {315, 1009};
int gMotocrossBike1RunLoops[3] = {0, 157, 386};
int gMotocrossBike1SkidLoops[3] = {0, 88, 194};
int gSupercrossBike0LowLoops[1] = {0};
int gSupercrossBike0HighLoops[4] = {1861, 2293, 2772, 3420};
int gSupercrossBike0ShiftLoops[5] = {477, 780, 1289, 4569, 5331};
int gSupercrossBike0LandingLoops[3] = {3643, 6084, 4078};
int gSupercrossBike0RunLoops[5] = {0, 192, 328, 972, 1649};
int gSupercrossBike0SkidLoops[5] = {0, 139, 241, 483, 757};
int gSupercrossBike1LowLoops[2] = {0, 3516};
int gSupercrossBike1HighLoops[6] = {3516, 6017, 6829, 6829, 7528, 9011};
int gSupercrossBike1ShiftLoops[5] = {310, 1066, 1603, 2483, 4455};
int gSupercrossBike1LandingLoops[4] = {8410, 10068, 6863, 6017};
int gSupercrossBike1RunLoops[3] = {0, 157, 386};
int gSupercrossBike1SkidLoops[3] = {0, 88, 194};
int gFreestyleLowLoops[1] = {0};
int gFreestyleHighLoops[2] = {760, 1228};
int gFreestyleShiftLoops[2] = {760, 1228};
int gFreestyleLandingLoops[2] = {760, 1228};
int gFreestyleRunLoops[3] = {0, 201, 323};
int gFreestyleSkidLoops[2] = {0, 83};
int gDefaultLowLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultHighLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultShiftLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultLandingLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultRunLoops[1] = {0};
int gDefaultSkidLoops[6] = {0, 101, 145, 250, 282, 388};
BikeSoundSet gBikeSoundSets[4][2] = {
    {{{gMotocrossBike0LowLoops, 1},
      {gMotocrossBike0HighLoops, 2},
      {gMotocrossBike0ShiftLoops, 2},
      {gMotocrossBike0LandingLoops, 2},
      {gMotocrossBike0RunLoops, 5},
      {gMotocrossBike0SkidLoops, 4}},
     {{gMotocrossBike1LowLoops, 1},
      {gMotocrossBike1HighLoops, 1},
      {gMotocrossBike1ShiftLoops, 2},
      {gMotocrossBike1LandingLoops, 2},
      {gMotocrossBike1RunLoops, 3},
      {gMotocrossBike1SkidLoops, 3}}},
    {{{gSupercrossBike0LowLoops, 1},
      {gSupercrossBike0HighLoops, 4},
      {gSupercrossBike0ShiftLoops, 5},
      {gSupercrossBike0LandingLoops, 3},
      {gSupercrossBike0RunLoops, 5},
      {gSupercrossBike0SkidLoops, 5}},
     {{gSupercrossBike1LowLoops, 2},
      {gSupercrossBike1HighLoops, 6},
      {gSupercrossBike1ShiftLoops, 5},
      {gSupercrossBike1LandingLoops, 4},
      {gSupercrossBike1RunLoops, 3},
      {gSupercrossBike1SkidLoops, 3}}},
    {{{gFreestyleLowLoops, 1},
      {gFreestyleHighLoops, 2},
      {gFreestyleShiftLoops, 2},
      {gFreestyleLandingLoops, 2},
      {gFreestyleRunLoops, 3},
      {gFreestyleSkidLoops, 2}},
     {{gFreestyleLowLoops, 1},
      {gFreestyleHighLoops, 2},
      {gFreestyleShiftLoops, 2},
      {gFreestyleLandingLoops, 2},
      {gFreestyleRunLoops, 3},
      {gFreestyleSkidLoops, 2}}},
    {{{gDefaultLowLoops, 6},
      {gDefaultHighLoops, 6},
      {gDefaultShiftLoops, 6},
      {gDefaultLandingLoops, 6},
      {gDefaultRunLoops, 1},
      {gDefaultSkidLoops, 6}},
     {{gDefaultLowLoops, 6},
      {gDefaultHighLoops, 6},
      {gDefaultShiftLoops, 6},
      {gDefaultLandingLoops, 6},
      {gDefaultRunLoops, 1},
      {gDefaultSkidLoops, 6}}},
};
short gBikeSurfaceSoundsSpeed[8] = {-1, 101, 101, 101, 100, -1, -1, -1};
short gBikeSurfaceSoundsMotocross[8] = {-1, -1, -1, 102, -1, -1, -1, -1};
short gBikeSurfaceSounds[12] = {-1, -1, -1, -1, -1, -1, -1, -1, 74, 0, 78, 0};
short gBikeSoundBSurfaceSounds[16] = {85, 86, 86, 86, 85, 85, 85, 85,
                                      0,  0,  0,  0,  0,  0,  0,  0};

/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

extern int gSfxTwoPlayerPans[2];
extern s8 gSfxBikesMuted;

// The sine and cosine tables' lookups (a 12-bit angle)
/* The file's data, after the old chunk_46's: chunk_47's variables, then the
   bike sounds' vtables, last, as GCC writes a file's vtables at its end; their
   functions are chunk_46's above, which is how the two chunks show as one file
   (docs/data_map.md). */
s8 gSfxBikesMuted = 0; // only read (0): nothing sets it
// Each player's pan in a two-player race (SfxBikeUpdate sets the engine's pan
// for new sounds, gSndWorld.emitterPan, from it)
int gSfxTwoPlayerPans[2] = {14, 114};
// The volume groups' names (SfxSetVolume)
char *gSfxVolumeGroups[6] = {
    "MOTO", "AMBIANCE", "EFFECT", "VOICE", "SPECIAL", 0,
};

static inline short TableCos(int a) { return rcossin_tbl[a & 0xFFF][1]; }

static inline short TableSin(int a) { return rcossin_tbl[a & 0xFFF][0]; }

/* A bike's sounds each frame: the listener, the engine, the bumps, the
 * skids and the wind. */
void BikeSounds::Update(RaceEntry *b) {
  SndWorld *w = &gSndWorld;
  MotoBase *m;
  int k;

  w->emitterFlags = 0x24E6;
  // m_cockpitView and m_eyeView tested together, as one word
  if (*(u32 *)&b->m_cockpitView & 0xFF00FF) {
    SndListener *cam = w->listener;

    w->emitterScale = 0x1000;
    w->earPos = &cam->pos;
    w->earDir = &cam->dir;
  } else {
    MotoBase *p = b->m_bike;

    w->emitterScale = 0xCCC;
    w->earPos = &p->m_pos;
    w->earDir = &p->m_moveVel;
  }
  k = b->m_playerIndex;
  gSndWorld.unk1CFCWord = k;
  gSndWorld.SetupNote(k, 0x20);
  if ((u32)(b->m_info->m_category - 5) < 2) {
    int hard = (b->m_bike->RearSurface() & 7) >= 6;

    if (hard) {
      gSndWorld.unk3 = 1;
    }
    m_b.Update(b);
  } else {
    if (gSfxFlagEmitters) {
      gSndWorld.unk3 = 1;
    }
    m_a.Update(b);
  }
  m = b->m_bike;
  if (m->m_human) {
    s8 f = m->m_onGround;

    if (!(m_lastOnGround & MotoBase::GROUND_FRONT) &&
        (f & MotoBase::GROUND_FRONT)) {
      int sp = -m->m_frontRiseSpeed;
      int v;

      if (sp > 0x1000) {
        if (sp < 0x2000) {
          v = (sp - 0x1000) * 255 / 4096;
        } else {
          v = 255;
        }
      } else {
        v = 0;
      }
      if (v) {
        SfxPlayRandom(v, 0x58, 0x59, 0x5A, -1, -1);
      }
    }
    m_lastOnGround = f;
  }
  if (b->m_horn) {
    if (gSfxHorn) {
      SndWorldPlayOnce(&gSndWorld, 0x67);
    }
    b->m_horn = 0;
  }
  if (b->m_crashStart) {
    SndWorldPlayOnce(&gSndWorld, 0x57);
  }
  if (m->m_wallHitVolume) {
    int h = m->m_wallHitVolume;
    int g = SndBumpVolume(h);

    if ((s8)m->m_wallHitVolume < 0) {
      SfxPlayRandom(g, 0x5E, -1, -1, -1, -1);
    }
    SfxPlayRandom(g, 0x5C, 0x5D, -1, -1, -1);
    m->m_wallHitVolume = 0;
  }
  if (m->m_bumpVolume) {
    SfxPlayRandom(m->m_bumpVolume, 0x5C, 0x5D, -1, -1, -1);
    m->m_bumpVolume = 0;
  }
  if (m->m_landVolume) {
    m->m_landVolume = 0;
  }
  gSndWorld.emitterFlags = 0x48E;
  gSndWorld.SetPlace(&b->m_crash.m_riderPos, &b->m_crash.m_moveVelocity);
  if (b->m_crashing) {
    if (b->m_crash.m_landed) {
      int d = b->m_crash.m_lastMoveVelocity.vy >> 6;
      int v;

      d = (d ^ (b->m_crash.m_lastMoveVelocity.vy >> 31)) -
          (b->m_crash.m_lastMoveVelocity.vy >> 31);
      if (d > 0x60) {
        if (d < 0x380) {
          v = (d - 0x60) * 255 / 800;
        } else {
          v = 255;
        }
      } else {
        v = 0;
      }
      if (b->m_crash.m_bounces < 4) {
        SfxPlayRandom(v, 0x6D, -1, -1, -1, -1);
      }
    }
    if (b->m_crash.m_groundFrames >= 3) {
      int cur = m_slideVoice;
      int s, vol;

      if (cur == -1) {
        int n = gSndWorld.Play(0x6E, 0);

        gSndWorld.SetVolume(n, 0x7F);
        gSndWorld.Restart(n);
        m_slideVoice = n;
        if (n == cur) {
          goto done;
        }
      }
      s = b->m_crash.m_speed;
      if (s > 0x666) {
        if (s < 0x1999) {
          vol = (s - 0x666) * 127 / 0x1333;
        } else {
          vol = 0x7F;
        }
      } else {
        vol = 0;
      }
      gSndWorld.SetVolume(m_slideVoice, vol);
    } else if (m_slideVoice != -1) {
      gSndWorld.Stop(m_slideVoice);
      m_slideVoice = -1;
    }
  } else if (m_slideVoice != -1) {
    gSndWorld.Stop(m_slideVoice);
    m_slideVoice = -1;
  }
done:
  gSndWorld.emitterFlags = 0;
  gSndWorld.emitterScale = 0x1000;
  gSndWorld.unk3 = 0;
}

void SfxRestartRace(void) {
  SfxStopRace();
  gSndWorld.FreeAll();
  SceneSoundSetupAll();
}

void SfxStopRace(void) {
  u32 i;

  for (i = 0; i < 5; i++) {
    gSfxMotoSounds[i].Reset();
  }
  SceneSoundStopAll();
}

void SfxBikeSetup(int i, RaceEntry *) { gSfxMotoSounds[i].Setup(); }

void SfxBikeReset(int i, RaceEntry *x) { gSfxMotoSounds[i].Reset(); }

void SfxBikeUpdate(int i, RaceEntry *x, int d) {
  int v = 0x40;

  if (gSfxTwoPlayers) {
    v = gSfxTwoPlayerPans[i];
  }
  gSndWorld.emitterPan = v;
  if (x->m_putBack) {
    SfxBikeReset(i, x);
  }
  if (d <= 0x95FFF && !gSfxBikesMuted) {
    gSfxMotoSounds[i].Update(x);
  } else {
    gSfxMotoSounds[i].Stop();
  }
}

void SfxSetListener(int i, Vector3 *a, Vector3 *b, Vector3 *d, Vector3 *e) {
  SndWorld *w = &gSndWorld;
  SndListener *c = &w->listeners[i];

  c->Place(a, b, d, e);
  w->listener = c;
}

void SfxSetOutput(int mode) {
  switch (mode) {
  case 0:
    CdDaMono();
    SndSetOutput(0);
    break;
  case 1:
    CdDaStereo();
    SndSetOutput(1);
    break;
  case 2:
    CdDaStereo();
    SndSetOutput(1);
    break;
  }
}

/* Sets one of the volumes (0 to 63): 5 the master, 6 the CD's, the others
 * a channel's. */
void SfxSetVolume(int ch, int vol) {
  int v;

  if (vol >= 0) {
    if (vol < 0x40) {
      v = vol;
    } else {
      v = 0x3F;
    }
  } else {
    v = 0;
  }
  if (ch == 5) {
    SpuSetCommonMasterVolume((short)(v << 6), (short)(v << 6));
  } else if (ch == 6) {
    CdDaSetVolume(v * 2);
  } else {
    SndSetGroupVolume(gSfxVolumeGroups[ch], v * 2);
  }
  gSfxVolumes[ch] = v;
}

short SfxGetVolume(int i) { return gSfxVolumes[i]; }

short SfxAddVolume(int a, int b) {
  SfxSetVolume(a, SfxGetVolume(a) + b);
  return SfxGetVolume(a);
}
