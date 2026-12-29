#include "common.h"
// sfx.h before bikesound.h: GCC writes the file's .sbss in the order its
// globals were first declared, and the original has sfx.h's first
#include "langimg/sfx.h"

#include "cdaudio.h"
#include "gte.h"
#include "langimg/bikesound.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/replay.h"
#include "langimg/scenesound.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

/* The sound entries' classes and their manager
 * (docs/matching/issue-47-langimg-chunk46.md) */

extern "C" {

// sfx.h's and bikesound.h's (uninitialized: this file's .sbss, in their
// headers' order, docs/data_map.md ".bss")
int gSfxRaceKind;
int gSfxTrack;
int gSndWorldUsers;
int gBikeSoundsUsers;
BikeSounds gBikeSounds[5];
int gSfxBike;
// over SBSS_MAX bytes: in .bss (0x800D11D0-0x800D2ED0)
SfxWorld gSndWorld;
}
// Two of its words, by the names chunk_45c and this file write them through
__asm__(".globl D_800D13D8");
SECOND_NAME("D_800D13D8", "gSndWorld + 0x208");
SECOND_NAME("D_800D2EC4", "gSndWorld + 0x1CF4");
extern "C" {

extern short gBikeSurfaceSoundsKind5[], gBikeSurfaceSoundsKind1[],
    gBikeSurfaceSounds[];
}

static inline void VecZero46(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

// A voice stopped, if there is one
static inline void StopVoice46(int *v) {
  if (*v != -1) {
    SndWorldStop(&gSndWorld, *v);
    *v = -1;
  }
}

#define VCALL46(p, i)                                                          \
  (((void (*)(void *))(p)->m_vt[i].m_func)((char *)(p) + (p)->m_vt[i].m_delta))

BikeSound *BikeSound::Init() {
  m_vt = (VtEntry *)gBikeSoundVtable;
  Setup();
  return this;
}

void BikeSound::Setup() {
  m_voice = -1;
  VCALL46(this, 2);
}

void BikeSound::Reset() {
  m_groundTime = 0;
  m_lastSurface = 0;
  m_surface = 0;
  VCALL46(this, 3);
}

void BikeSound::Stop() {
  if (m_voice != -1) {
    SndWorldStop(&gSndWorld, m_voice);
    m_voice = -1;
  }
}

// The voices' bank through a second name for its address (gSndWorldB: with one
// name CSE kept the first call's high half in $s1 for the later ones, which
// pushed the saved registers one along). The tables declared small through asm
// labels (their addresses one unsplit la each, the original's lui/addiu into
// the table's own register), the entry read once after the three arms (with it
// read in each arm, the scheduler kept that load ahead of the speed's sign,
// which then took a register the original leaves free), the speed's absolute
// value a variable of its own, and the -1 in a local kept in $s0 for the second
// test.
extern SfxWorld gSndWorldB asm("gSndWorld");
extern short gBikeSurfaceSoundsS asm("gBikeSurfaceSounds");
extern short gBikeSurfaceSoundsKind1S asm("gBikeSurfaceSoundsKind1");
extern short gBikeSurfaceSoundsKind5S asm("gBikeSurfaceSoundsKind5");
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
    m_groundTime = gTimerNow.m_t;
  }
  m_lastSurface = m_surface;
  {
    int n = r->RearSurface();

    m_surface = n;
    sp = r->m_forwardSpeed;
    g = n;
    if (gSfxRaceKind != 5) {
      t = &gBikeSurfaceSoundsS;
      if (gSfxRaceKind == 1) {
        t = &gBikeSurfaceSoundsKind1S;
      }
    } else {
      t = &gBikeSurfaceSoundsKind5S;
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
      StopVoice46(&m_voice);
    }
    if (m_voice == none) {
      int n = SndWorldPlay(&gSndWorldB, k, 0);

      m_voice = n;
      SndWorldRestart(&gSndWorldB, n);
    }
    SndWorldSetVolume(&gSndWorldB, m_voice, vol);
  } else {
    StopVoice46(&m_voice);
  }
}

void BikeSoundB::Setup() {
  BikeSound::Setup();
  m_voices[0] = -1;
  m_voices[1] = -1;
  m_voices[2] = -1;
  m_voices[3] = -1;
  VCALL46(this, 2);
}

void BikeSoundB::Reset() {
  BikeSound::Reset();
  m_20 = 1;
  m_24 = 0;
  m_rumbleTime = 0;
  m_rumbleOn = 0;
  VCALL46(this, 3);
}

void BikeSoundB::Stop() {
  BikeSound::Stop();
  StopVoice46(&m_voices[0]);
  StopVoice46(&m_voices[1]);
  StopVoice46(&m_voices[2]);
  StopVoice46(&m_voices[3]);
}

extern "C" {
// The surfaces' sounds, declared small (a table of shorts): its address is one
// unsplit la, which can't go in a delay slot, as the original's lui/addiu after
// the m_crashing test
extern short gBikeSoundBSurfaceSounds;
}

// A random number below n. The do { } while (0) keeps n's constant set before
// the call (in a saved register, as the original's): plain, local alloc's
// update_equiv_regs moves a constant set once and used once to its use, after
// the call.
static inline int Rand46(int n) {
  int r;

  do {
    r = rand() % n;
  } while (0);
  return r;
}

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
    if (!gSfxBike) {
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
    StopVoice46(&m_voices[1]);
    StopVoice46(&m_voices[2]);
  } else {
    int now;

    if ((c149 && !c14A) || t0) {
      mode = 2;
    } else {
      mode = 3;
    }
    k = SndWorldNoteLoop(&gSndWorld, 0x4A);
    if (m_voices[1] == -1) {
      int f = (r->m_human != 0) << 8;
      int h = SndWorldPlay(&gSndWorld, 0x4A, f);

      m_voices[1] = h;
      SndWorldSetLoop(&gSndWorld, h, k);
      SndWorldRestart(&gSndWorld, m_voices[1]);
      if (f) {
        h = SndWorldPlayPaired(&gSndWorld, 0x68, 0x200, m_voices[1]);
        m_voices[2] = h;
        SndWorldRestart(&gSndWorld, h);
      }
    }
    now = gTimerNow.m_t;
    if ((u32)m_rumbleTime < (u32)now) {
      int d;

      if (m_rumbleOn ^= 1) {
        d = Rand46(500);
        mode = 2;
        d += 500;
      } else {
        d = Rand46(6000);
        mode = 2;
        d += 4000;
      }
      m_rumbleTime = now + d;
    }
    SndWorldSetPitch(&gSndWorld, m_voices[2], m_rumbleOn << 12);
    SndWorldSetVolumePitch(&gSndWorld, m_voices[1], vol, pitch + m_24);
  }
  sk = slip >> 4;
  m_20 = mode;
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
    int id = *(short *)((surf << 1) + (int)&gBikeSoundBSurfaceSounds);

    if ((s8)m_lastSurface != surf) {
      StopVoice46(&m_voices[3]);
      if (id == 0x55) {
        int h = SndWorldPlay(&gSndWorld, 0x63, 0);

        SndWorldSetVolume(&gSndWorld, h, 0x7F);
        SndWorldRestart(&gSndWorld, h);
      }
    }
    if (m_voices[3] == -1) {
      int h = SndWorldPlay(&gSndWorld, id, 0);

      m_voices[3] = h;
      SndWorldRestart(&gSndWorld, h);
    }
    SndWorldSetVolumePitch(&gSndWorld, m_voices[3], vol, pitch);
  } else {
    StopVoice46(&m_voices[3]);
  }
}

void BikeSoundA::Setup() {
  BikeSound::Setup();
  m_voices[0] = -1;
  m_voices[1] = -1;
  m_voices[2] = -1;
  m_voices[3] = -1;
  m_voices[4] = -1;
  m_28 = 0;
  m_wasInAir = 3;
  m_2C = 0;
  m_2A = 0;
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
  VCALL46(this, 3);
}

void BikeSoundA::Stop() {
  BikeSound::Stop();
  StopVoice46(&m_voices[0]);
  StopVoice46(&m_voices[1]);
  StopVoice46(&m_voices[2]);
  StopVoice46(&m_voices[3]);
  StopVoice46(&m_voices[4]);
}

// A list of samples (with Set46, the layout of this file's gBikeSoundSets,
// read only here)
struct Smp46 {
  int *m_samples;
  int m_04; // how many
};
// The first kind's samples by mode and bike: idle, low, shift, high, air, then
// two more
struct Set46 {
  Smp46 m_00; // below 0x4CC
  Smp46 m_08; // above
  Smp46 m_10; // on a shift
  Smp46 m_18; // landing
  Smp46 m_20; // the idle sound's
  Smp46 m_28; // the skid's
};
extern "C" {
// The sets by mode and bike (Set46 [4][2]), declared 8 bytes long: GCC takes it
// for -G8 small data and so loads its address after the bike's index, as the
// original does
extern u8 gBikeSoundSets[8];
}

// A list's next sample (-1 when empty), the index stepped round
static inline int Next46(Smp46 *l, s8 *ix) {
  int r = -1;

  if (l->m_04) {
    int i = *ix;

    r = l->m_samples[i];
    i++;
    if (l->m_04 == i) {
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
  Set46 *set;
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
    h = SndWorldPlay(&gSndWorld, 0x60, 0);
    SndWorldSetVolume(&gSndWorld, h, vol);
    SndWorldRestart(&gSndWorld, h);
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
  bk = gGameBike;
  idle = 0;
  run = 0;
  skid = 0;
  set = &((Set46(*)[2])gBikeSoundSets)[k][bk];
  if ((rpm < r->m_idleRevs + 0x98 && !c149) || b->m_crashing) {
    idle = 1;
  } else if ((u32)(gTimerNow.m_t - m_34) >= 0x33 && !air) {
    skid = 1;
  } else if (c149) {
    eng = 1;
  } else {
    run = 1;
  }
  if (!eng) {
    StopVoice46(&m_voices[1]);
  } else {
    int pt;

    if (shift || !m_wasInAir) {
      StopVoice46(&m_voices[1]);
    }
    if (m_voices[1] == -1) {
      int smp;
      int h;
      Smp46 *l;
      s8 *ix;

      // in a do { } while (0): smp then outranks the sound table's address for
      // $s1
      do {
        smp = -1;
      } while (0);
      if (!m_wasInAir) {
        l = &set->m_18;
        ix = &m_sampleNext[3];
      } else if (shift) {
        l = &set->m_10;
        ix = &m_sampleNext[1];
      } else if (rpm < 0x4CC) {
        l = &set->m_00;
        ix = &m_sampleNext[0];
      } else {
        l = &set->m_08;
        ix = &m_sampleNext[2];
      }
      if (l->m_04) {
        int i = *ix;

        smp = l->m_samples[i];
        i++;
        if (i == l->m_04) {
          i = 0;
        }
        *ix = i;
      }
      h = SndWorldPlay(&gSndWorld, 0x4A, 0);
      m_voices[1] = h;
      if (smp != -1) {
        SndWorldSetLoop(&gSndWorld, h, smp);
      }
      SndWorldRestart(&gSndWorld, m_voices[1]);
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
    SndWorldSetPitch(&gSndWorld, m_voices[1], pt);
  }
  if (!skid) {
    StopVoice46(&m_voices[3]);
  } else if (m_voices[3] == -1) {
    int smp = Next46(&set->m_28, &m_sampleNext[5]);
    int h = SndWorldPlay(&gSndWorld, 0x53, 0);

    m_voices[3] = h;
    if (smp != -1) {
      SndWorldSetLoop(&gSndWorld, h, smp);
    }
    SndWorldRestart(&gSndWorld, m_voices[3]);
  }
  if (!run) {
    StopVoice46(&m_voices[2]);
  } else {
    if (m_voices[2] == -1) {
      int smp = Next46(&set->m_20, &m_sampleNext[4]);
      int h;

      m_idleLength = SndWorldNoteLength(&gSndWorld, 0x4E) - 1000;
      h = SndWorldPlay(&gSndWorld, 0x4E, 0);
      m_voices[2] = h;
      if (smp != -1) {
        SndWorldSetLoop(&gSndWorld, h, smp);
      }
      SndWorldRestart(&gSndWorld, m_voices[2]);
      m_idleStart = gTimerNow.m_t;
    }
    if (m_voices[2] != -1 &&
        (u32)m_idleLength < (u32)(gTimerNow.m_t - m_idleStart)) {
      idle = 1;
    }
  }
  if (!idle) {
    StopVoice46(&m_voices[0]);
  } else if (m_voices[0] == -1) {
    int h = SndWorldPlay(&gSndWorld, 0x48, 0);

    m_voices[0] = h;
    SndWorldRestart(&gSndWorld, h);
  }
  m_wasInAir = air;
  m_2C = q.vy;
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
    SndWorldStop(&gSndWorld, m_slideVoice);
    m_slideVoice = -1;
  }
}

void BikeSounds::Reset() {
  m_a.Reset();
  m_b.Reset();
}

/* The bikes' samples, this file's .data (0x800C7F94, after the header's
 * colours): the sets (gBikeSoundSets, by mode and bike) and the sounds by the
 * rear wheel's surface under second names, as the functions read them through
 * the small declarations above. D_800C7F94 isn't read. */
int D_800C7F94[18] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0, 0x599, 0x14CC,
                      0x400,    0x1333,   0x79,     0x800,    0x0,   0x333,
                      0x2666,   0x333,    0x1CCC,   0x79,     0x800, 0x0};
int D_800C7FDC[1] = {0};
int D_800C7FE0[2] = {365, 750};
int D_800C7FE8[2] = {748, 1528};
int D_800C7FF0[2] = {365, 750};
int D_800C7FF8[5] = {0, 192, 328, 972, 1649};
int D_800C800C[4] = {0, 139, 241, 483};
int D_800C801C[1] = {0};
int D_800C8020[1] = {0};
int D_800C8024[2] = {315, 1009};
int D_800C802C[2] = {315, 1009};
int D_800C8034[3] = {0, 157, 386};
int D_800C8040[3] = {0, 88, 194};
int D_800C804C[1] = {0};
int D_800C8050[4] = {1861, 2293, 2772, 3420};
int D_800C8060[5] = {477, 780, 1289, 4569, 5331};
int D_800C8074[3] = {3643, 6084, 4078};
int D_800C8080[5] = {0, 192, 328, 972, 1649};
int D_800C8094[5] = {0, 139, 241, 483, 757};
int D_800C80A8[2] = {0, 3516};
int D_800C80B0[6] = {3516, 6017, 6829, 6829, 7528, 9011};
int D_800C80C8[5] = {310, 1066, 1603, 2483, 4455};
int D_800C80DC[4] = {8410, 10068, 6863, 6017};
int D_800C80EC[3] = {0, 157, 386};
int D_800C80F8[3] = {0, 88, 194};
int D_800C8104[1] = {0};
int D_800C8108[2] = {760, 1228};
int D_800C8110[2] = {760, 1228};
int D_800C8118[2] = {760, 1228};
int D_800C8120[3] = {0, 201, 323};
int D_800C812C[2] = {0, 83};
int D_800C8134[6] = {0, 101, 145, 250, 282, 388};
int D_800C814C[6] = {0, 101, 145, 250, 282, 388};
int D_800C8164[6] = {0, 101, 145, 250, 282, 388};
int D_800C817C[6] = {0, 101, 145, 250, 282, 388};
int D_800C8194[1] = {0};
int D_800C8198[6] = {0, 101, 145, 250, 282, 388};
Set46 gBikeSoundSets_tab[8] __asm__("gBikeSoundSets") = {
    {{D_800C7FDC, 1},
     {D_800C7FE0, 2},
     {D_800C7FE8, 2},
     {D_800C7FF0, 2},
     {D_800C7FF8, 5},
     {D_800C800C, 4}},
    {{D_800C801C, 1},
     {D_800C8020, 1},
     {D_800C8024, 2},
     {D_800C802C, 2},
     {D_800C8034, 3},
     {D_800C8040, 3}},
    {{D_800C804C, 1},
     {D_800C8050, 4},
     {D_800C8060, 5},
     {D_800C8074, 3},
     {D_800C8080, 5},
     {D_800C8094, 5}},
    {{D_800C80A8, 2},
     {D_800C80B0, 6},
     {D_800C80C8, 5},
     {D_800C80DC, 4},
     {D_800C80EC, 3},
     {D_800C80F8, 3}},
    {{D_800C8104, 1},
     {D_800C8108, 2},
     {D_800C8110, 2},
     {D_800C8118, 2},
     {D_800C8120, 3},
     {D_800C812C, 2}},
    {{D_800C8104, 1},
     {D_800C8108, 2},
     {D_800C8110, 2},
     {D_800C8118, 2},
     {D_800C8120, 3},
     {D_800C812C, 2}},
    {{D_800C8134, 6},
     {D_800C814C, 6},
     {D_800C8164, 6},
     {D_800C817C, 6},
     {D_800C8194, 1},
     {D_800C8198, 6}},
    {{D_800C8134, 6},
     {D_800C814C, 6},
     {D_800C8164, 6},
     {D_800C817C, 6},
     {D_800C8194, 1},
     {D_800C8198, 6}},
};
short gBikeSurfaceSoundsKind5[8] = {-1, 101, 101, 101, 100, -1, -1, -1};
short gBikeSurfaceSoundsKind1[8] = {-1, -1, -1, 102, -1, -1, -1, -1};
short gBikeSurfaceSounds[12] = {-1, -1, -1, -1, -1, -1, -1, -1, 74, 0, 78, 0};
short gBikeSoundBSurfaceSounds_tab[16] __asm__("gBikeSoundBSurfaceSounds") = {
    85, 86, 86, 86, 85, 85, 85, 85, 0, 0, 0, 0, 0, 0, 0, 0};

/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

extern "C" {
extern int gSfxTwoPlayerPans;
extern short D_800D2EC4[];
extern s8 D_800C8388;
#define ENTS47 ((BikeSounds *)&gBikeSoundsSmall)
}

// The sine and cosine tables' lookups (a 12-bit angle)
/* The file's data, after the old chunk_46's: chunk_47's variables, then the
   bike sounds' vtables, last, as GCC writes a file's vtables at its end; their
   functions are chunk_46's above, which is how the two chunks show as one file
   (docs/data_map.md). */
s8 D_800C8388 = 0; // only read (0): nothing sets it
// Each player's pan in a two-player race (SfxBikeUpdate sets the engine's pan
// for new sounds, D_800D2EC4, from it). Declared an int (indexed from its
// address)
int D_800C838C_def[2] asm("gSfxTwoPlayerPans") = {14, 114};
// The volume groups' names (SfxSetVolume), declared an int
char *gSfxVolumeGroups_def[6] asm("gSfxVolumeGroups") = {
    "MOTO", "AMBIANCE", "EFFECT", "VOICE", "SPECIAL", 0,
};

// The vtables' entries and SfxBikeReset's cast: the methods by their
// symbols (a table can't take a method's address as a function)
void BikeSoundSetup(BikeSound *s) asm("Setup__9BikeSound");
void BikeSoundReset(BikeSound *s) asm("Reset__9BikeSound");
void BikeSoundStop(BikeSound *s) asm("Stop__9BikeSound");
void BikeSoundUpdate(BikeSound *s,
                     RaceEntry *b) asm("Update__9BikeSoundP9RaceEntry");
void BikeSoundASetup(BikeSoundA *s) asm("Setup__10BikeSoundA");
void BikeSoundAReset(BikeSoundA *s) asm("Reset__10BikeSoundA");
void BikeSoundAStop(BikeSoundA *s) asm("Stop__10BikeSoundA");
void BikeSoundAUpdate(BikeSoundA *s,
                      RaceEntry *b) asm("Update__10BikeSoundAP9RaceEntry");
void BikeSoundBSetup(BikeSoundB *s) asm("Setup__10BikeSoundB");
void BikeSoundBReset(BikeSoundB *s) asm("Reset__10BikeSoundB");
void BikeSoundBStop(BikeSoundB *s) asm("Stop__10BikeSoundB");
void BikeSoundBUpdate(BikeSoundB *s,
                      RaceEntry *b) asm("Update__10BikeSoundBP9RaceEntry");

// clang-format off
VtEntry gBikeSoundAVtable[5] = {
    {0, 0, 0},
    VT_FUNC(BikeSoundASetup),
    VT_FUNC(BikeSoundAReset),
    VT_FUNC(BikeSoundAStop),
    VT_FUNC(BikeSoundAUpdate),
};
VtEntry gBikeSoundBVtable[5] = {
    {0, 0, 0},
    VT_FUNC(BikeSoundBSetup),
    VT_FUNC(BikeSoundBReset),
    VT_FUNC(BikeSoundBStop),
    VT_FUNC(BikeSoundBUpdate),
};
VtEntry gBikeSoundVtable[5] = {
    {0, 0, 0},
    VT_FUNC(BikeSoundSetup),
    VT_FUNC(BikeSoundReset),
    VT_FUNC(BikeSoundStop),
    VT_FUNC(BikeSoundUpdate),
};
// clang-format on

static inline short Sin47(int a) { return gSinCosTable[a & 0xFFF][1]; }

static inline short Cos47(int a) { return gSinCosTable[a & 0xFFF][0]; }

static inline void VecZero(Vector3 *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

static inline void SVecZero(SVECTOR *v) {
  v->vx = 0;
  v->vy = 0;
  v->vz = 0;
}

// A vector's words as a short vector, all read before the stores
static inline void SVecFromL47(SVECTOR *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
  d->vx = s->vx;
  d->vy = s->vy;
  d->vz = s->vz;
}

// A bump's strength (0x80: a hard one) as a volume
static inline int Bump47(u8 h) {
  int v = h << 1;

  if (v >= 0) {
    if (v < 0x100) {
      return v;
    }
    return 0xFF;
  }
  return 0;
}

// A one-shot sound started at full volume
static inline void Play47(SfxWorld *w, int id) {
  int n = SndWorldPlay(w, id, 0);

  SndWorldSetVolume(w, n, 0x7F);
  SndWorldRestart(w, n);
}

/* A bike's sounds each frame: the listener, the engine, the bumps, the
 * skids and the wind. */
void BikeSounds::Update(RaceEntry *b) {
  SfxWorld *w = &gSndWorld;
  MotoBase *m;
  int k;

  w->m_1CF8 = 0x24E6;
  // m_cockpitView and m_eyeView tested together, as one word
  if (*(u32 *)&b->m_cockpitView & 0xFF00FF) {
    SfxListener *cam = w->m_listener;

    w->m_1CF6 = 0x1000;
    w->m_earPos = &cam->m_pos;
    w->m_facing = &cam->m_facing;
  } else {
    MotoBase *p = b->m_bike;

    w->m_1CF6 = 0xCCC;
    w->m_earPos = &p->m_pos;
    w->m_facing = &p->m_moveVel;
  }
  k = b->m_playerIndex;
  gSndWorld.m_1CFC = k;
  SndWorldSetupNote(&gSndWorld, k, 0x20);
  if ((u32)(b->m_info->m_category - 5) < 2) {
    int hard = (b->m_bike->RearSurface() & 7) >= 6;

    if (hard) {
      gSndWorld.m_03 = 1;
    }
    m_b.Update(b);
  } else {
    if (D_800C7F2E) {
      gSndWorld.m_03 = 1;
    }
    m_a.Update(b);
  }
  m = b->m_bike;
  if (m->m_human) {
    s8 f = m->m_onGround;

    if (!(m_lastOnGround & 1) && (f & 1)) {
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
      Play47(&gSndWorld, 0x67);
    }
    b->m_horn = 0;
  }
  if (b->m_crashStart) {
    Play47(&gSndWorld, 0x57);
  }
  if (m->m_wallHitVolume) {
    int h = m->m_wallHitVolume;
    int g = Bump47(h);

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
  gSndWorld.m_1CF8 = 0x48E;
  SndWorldSetPlace(&gSndWorld, &b->m_crash.m_riderPos,
                   &b->m_crash.m_moveVelocity);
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
        int n = SndWorldPlay(&gSndWorld, 0x6E, 0);

        SndWorldSetVolume(&gSndWorld, n, 0x7F);
        SndWorldRestart(&gSndWorld, n);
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
      SndWorldSetVolume(&gSndWorld, m_slideVoice, vol);
    } else if (m_slideVoice != -1) {
      SndWorldStop(&gSndWorld, m_slideVoice);
      m_slideVoice = -1;
    }
  } else if (m_slideVoice != -1) {
    SndWorldStop(&gSndWorld, m_slideVoice);
    m_slideVoice = -1;
  }
done:
  gSndWorld.m_1CF8 = 0;
  gSndWorld.m_1CF6 = 0x1000;
  gSndWorld.m_03 = 0;
}

void SfxRestartRace(void) {
  SfxStopRace();
  SndWorldFreeAll(&gSndWorld);
  SceneSoundSetupAll();
}

void SfxStopRace(void) {
  u32 i;

  for (i = 0; i < 5; i++) {
    (ENTS47 + i)->Reset();
  }
  SceneSoundStopAll();
}

void SfxBikeSetup(int i) { ENTS47[i].Setup(); }

void BikeSoundsReset_vt(BikeSounds *e) asm("Reset__10BikeSounds");

void SfxBikeReset(int i, RaceEntry *x) {
  // x goes on in $a1 untouched
  ((void (*)(BikeSounds *, void *))BikeSoundsReset_vt)(&ENTS47[i], x);
}

void SfxBikeUpdate(int i, RaceEntry *x, int d) {
  int v = 0x40;

  if (gSfxTwoPlayers) {
    v = *(int *)((i << 2) + (u8 *)&gSfxTwoPlayerPans);
  }
  D_800D2EC4[0] = v;
  if (x->m_putBack) {
    SfxBikeReset(i, x);
  }
  if (d <= 0x95FFF && !D_800C8388) {
    ENTS47[i].Update(x);
  } else {
    ENTS47[i].Stop();
  }
}

void SfxSetListener(int i, Vector3 *a, Vector3 *b, Vector3 *d, Vector3 *e) {
  SfxWorld *w = &gSndWorld;
  SfxListener *c = &w->m_listeners[i];

  SndListenerPlace(c, a, b, d, e);
  w->m_listener = c;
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
    SndSetGroupVolume(*(void **)((ch << 2) + (u8 *)&gSfxVolumeGroups), v * 2);
  }
  *(short *)((ch << 1) + (u8 *)&gSfxVolumes) = v;
}

short SfxGetVolume(int i) {
  i <<= 1;
  return *(short *)((u8 *)&gSfxVolumes + i);
}

short SfxAddVolume(int a, int b) {
  SfxSetVolume(a, SfxGetVolume(a) + b);
  return SfxGetVolume(a);
}

void SfxStaticFini(void) {
  if (--gSndWorldUsers == 0) {
    SndWorldQuit(&gSndWorld);
  }
}

/* The static objects' construction, by their first users: gSndWorld (its
 * arrays' elements have empty constructors), then the five entries. */
/* The static objects' construction, by their first users: gSndWorld (its
 * arrays' elements have empty constructors), then the five entries. */
void SfxStaticInit(void) {
  int i;
  BikeSounds *e;

  if (++gSndWorldUsers == 1) {
    SfxWorld *w = &gSndWorld;
    int j;
    int k;

    u8 *q = (u8 *)w;

    j = 63;
    do {
      q += 4;
    } while (--j != -1);
    k = 1;
    do {
      q += 4;
    } while (--k != -1);
    SndWorldInit(w);
  }
  if (++gBikeSoundsUsers == 1) {
    e = ENTS47;
    i = 4;
    do {
      e->m_a.Init();
      e->m_a.m_vt = (VtEntry *)&gBikeSoundAVtableSmall;
      e->m_b.Init();
      e->m_b.m_vt = (VtEntry *)&gBikeSoundBVtableSmall;
      e->Setup();
      e++;
    } while (--i != -1);
  }
}
