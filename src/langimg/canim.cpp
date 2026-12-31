#include "langimg/canim.h"
#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/mesh.h"
#include "langimg/screen.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <stdarg.h>
#include <stdlib.h>

/* The scene's animations (canim.h), the first of their four files
 * (docs/source_files.md): CanimBase and its keys, the clocks (its .sbss), the
 * animation table and the object animated; then canimmove.cpp, canimside.cpp
 * and canimvertex.cpp. Each file's vtables end its data. GCC never writes a
 * synthesized destructor mid-file, and _._15CanimMoveCamera follows
 * CanimMove::AngleNear: a file ends there (docs/decomp.md, "Vtables"). All four
 * build with -G1024 for cc1 (Makefile).
 * (docs/matching/issue-50-langimg-chunk49.md) */

// The clocks (canim.h; uninitialized: this file's .sbss, docs/data_map.md
// ".bss")
int CanimBase::s_clockSteps[CLOCK_COUNT];
int CanimBase::s_clockTimes[CLOCK_COUNT];

CanimKey::CanimKey() {
  m_next = 0;
  m_prev = 0;
  m_last = 1;
  m_time[0] = -1;
  m_time[1] = -1;
}

CanimBase::CanimBase() {
  m_play = PLAY_RUN;
  m_order = ORDER_NEXT;
  m_keys = 0;
  m_bits.m_dir = 1;
  m_duration = 0;
  m_startTime = 0;
  m_key = 0;
  m_nextKey = 0;
  m_lastTime = 0;
  m_progress = 0;
  m_endKey = 0;
  m_unusedArray = 0;
  m_bits.m_hold = 0;
  m_bits.m_unused16 = 0;
  m_bits.m_clock = CLOCK_NOW;
}

/* The destructor: the ring of keys and m_1C deleted (GCC writes the delete
 * flag's test). */
CanimBase::~CanimBase() {
  CanimKey *n;
  CanimKey *first;

  n = m_keys;
  first = n;
  if (n) {
    do {
      CanimKey *next = n->m_next;

      if (n) {
        delete n;
      }
      n = next;
    } while (n != first);
  }
  if (m_unusedArray) {
    delete[] m_unusedArray;
    m_unusedArray = 0;
  }
  m_keys = 0;
}

void CanimBase::UpdateClocks() {
  CanimBase::s_clockTimes[CanimBase::CLOCK_NOW] = gTimer.m_now.m_t;
  CanimBase::s_clockTimes[CanimBase::CLOCK_RUN] = gTimer.m_runTime;
  CanimBase::s_clockSteps[CanimBase::CLOCK_RUN] =
      CanimBase::s_clockSteps[CanimBase::CLOCK_NOW] = gTimer.m_elapsed;
}

void CanimBase::UpdateGameClock() {
  CanimBase::s_clockTimes[CanimBase::CLOCK_GAME] = gTimer.m_gameTime;
  CanimBase::s_clockSteps[CanimBase::CLOCK_GAME] = gTimer.m_frameMs;
}

CanimKey *CanimBase::NewKey() { return 0; }

void CanimBase::Start(int dflt, int dir, int e, int sub) {
  CanimKey *l;
  int v;

  m_startTime = s_clockTimes[m_bits.m_clock];
  if (sub != -1) {
    m_startTime -= sub;
  }
  if (dir) {
    m_bits.m_dir = dir;
  }
  l = NextKey();
  m_nextKey = l;
  v = -1;
  if (l) {
    v = l->m_time[((u32)m_flags >> 3) & 1];
  }
  if (v >= 0) {
    m_duration = v;
  } else {
    m_duration = dflt;
  }
  m_bits.m_snap = e;
}

/* The current key set n keys in from the start (or, going backwards, from
 * the end of the first run of keys), then stepped while the time *t covers
 * each key's time. */
void CanimBase::Seek(int dir, int *t, int n) {
  if (dir) {
    m_bits.m_dir = dir;
  }
  if (m_bits.m_dir >= 0) {
    CanimKey *p = m_keys;

    int k = n;

    if (p && k > 0) {
      do {
        p = p->m_next;
      } while (--k);
    }
    m_key = p;
  } else {
    CanimKey *h = m_keys;
    CanimKey *p = h;
    int c = 0;

    if (h && !h->m_last) {
      do {
        p = p->m_next;
        c++;
      } while (!p->m_last);
    }
    c++;
    if (c > 0) {
      int m = n + 1;
      int k = c - m;
      CanimKey *r;

      r = h;
      if (r && k > 0) {
        do {
          r = r->m_next;
        } while (--k);
      }
      m_key = r;
    }
  }
  if (t) {
    int go = 1;

    while (go) {
      CanimKey *x;
      int d;

      if (*t <= 0) {
        break;
      }
      x = NextKey();
      d = x->m_time[((u32)m_flags >> 3) & 1];
      if (d >= 0 && d < *t) {
        *t -= d;
        m_key = x;
      } else {
        go = 0;
      }
    }
  }
}

/* The key |direction| steps along, the direction chosen first by the order. */
CanimKey *CanimBase::NextKey() {
  int w = m_flags; // the flags word, kept for the flip
  int n = abs(m_bits.m_dir);
  int mode = m_order;
  CanimKey *r;
  r = 0;

  switch (mode) {
  case ORDER_NEXT:
    break;
  case ORDER_BOUNCE: {
    CanimKey *c = m_key;

    if ((c->m_last && m_bits.m_dir > 0) ||
        (c->m_prev->m_last && m_bits.m_dir < 0)) {
      // the direction flipped in the word read first: as a bit-field store, GCC
      // copies the word into another register in both branches to it
      m_flags = (w & ~0xF) | (-m_bits.m_dir & 0xF);
    }
    break;
  }
  case ORDER_RANDOM:
    n = Random::Next(5) & 0xF;
    m_bits.m_dir = (Random::Next(5) & 2) - 1;
    break;
  }
  if (n) {
    r = m_key;
    if (m_bits.m_dir > 0) {
      CanimKey *l = r;
      do {
        r = l->m_next;
      } while (--n);
    } else if (m_bits.m_dir < 0) {
      CanimKey *l = r;
      do {
        r = l->m_prev;
      } while (--n);
    }
  }
  return r;
}

/* CobjetLink's destructor: its list walked (its elements' destructors are
 * empty). */
CobjetLink::~CobjetLink() {
  CobjetLink *p = this;

  if (p) {
    do {
      p = p->m_next;
    } while (p);
  }
}

/* An animation stepped along its keys by its clock: when the step's time is
 * over, on to the next key (snapped to the run's start at its end, in order 1),
 * started again through its vtable, the progress in 16.16; again while it's
 * past the end. 1 while it runs. */
/* The ORDER_NEXT compared with m_order is a user variable set before the test
 * of f (loop.c then leaves it in the loop, set again in the test's delay slot),
 * the duration is in t (read again after the calls, its one register the
 * division's), and the direction is read in the test at each use (as a local it
 * took a copy and other registers). */
int CanimBase::Update() {
  int now = s_clockTimes[m_bits.m_clock];
  int called = 0;
  int again;
  int r;

  do {
    r = 0;
    again = 0;
    m_endKey = 0;
    if (m_key && m_nextKey) {
      CanimKey *n = m_nextKey;
      int f = 0;
      int el;
      int t;

      if ((m_bits.m_dir > 0 && n->m_last) ||
          (m_bits.m_dir < 0 && n->m_prev->m_last)) {
        f = 1;
      }
      el = now - m_startTime;
      t = m_duration;
      if (el >= t || t <= 0) {
        int rest = el - t;
        int one;

        m_key = m_nextKey;
        one = ORDER_NEXT;
        if (f && m_order == one) {
          Seek(0, &rest, 0);
          ApplyKey();
        }
        if (m_play == PLAY_ALWAYS || (m_play == PLAY_RUN && !f)) {
          Start(m_duration, 0, called, rest);
        } else {
          m_endKey = m_nextKey;
          m_nextKey = 0;
        }
        t = m_duration;
        if (t <= 0) {
          goto done;
        }
      }
      m_progress = ((now - m_startTime) << 16) / t;
    done:
      m_lastTime = now;
      r = m_nextKey || m_endKey;
      if (m_progress > 0x10000) {
        if (m_nextKey) {
          again = 1;
        } else if (m_endKey) {
          again = 0;
          m_progress = 0x10000;
        }
      }
    }
    called = 1;
  } while (again);
  return r;
}

void CanimBase::KeepState() {}

void CanimBase::ApplyKey() {}

/* The file's data (0x800C873C): the animation table and the object animated,
 * then CanimBase's vtable (GCC's). */
CanimTable *gCobjetAnims = 0;
Cobjet *gCobjetAnimated = 0;
