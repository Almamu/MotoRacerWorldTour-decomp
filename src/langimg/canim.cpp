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
  CanimKey *key;
  CanimKey *first;

  key = m_keys;
  first = key;
  if (key) {
    do {
      CanimKey *next = key->m_next;

      if (key) {
        delete key;
      }
      key = next;
    } while (key != first);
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

void CanimBase::Start(int duration, int dir, int snap, int late) {
  CanimKey *next;
  int keyTime;

  m_startTime = s_clockTimes[m_bits.m_clock];
  if (late != -1) {
    m_startTime -= late;
  }
  if (dir) {
    m_bits.m_dir = dir;
  }
  next = NextKey();
  m_nextKey = next;
  keyTime = -1;
  if (next) {
    keyTime = next->m_time[((u32)m_flags >> DIR_SIGN_SHIFT) & 1];
  }
  if (keyTime >= 0) {
    m_duration = keyTime;
  } else {
    m_duration = duration;
  }
  m_bits.m_snap = snap;
}

/* The current key set count keys in from the start (or, going backwards, from
 * the end of the first run of keys), then stepped while *time covers
 * each key's time. */
void CanimBase::Seek(int dir, int *time, int count) {
  if (dir) {
    m_bits.m_dir = dir;
  }
  if (m_bits.m_dir >= 0) {
    CanimKey *key = m_keys;

    int k = count;

    if (key && k > 0) {
      do {
        key = key->m_next;
      } while (--k);
    }
    m_key = key;
  } else {
    CanimKey *first = m_keys;
    CanimKey *key = first;
    int keys = 0;

    if (first && !first->m_last) {
      do {
        key = key->m_next;
        keys++;
      } while (!key->m_last);
    }
    keys++;
    if (keys > 0) {
      int fromEnd = count + 1;
      int k = keys - fromEnd;
      CanimKey *fromFirst;

      fromFirst = first;
      if (fromFirst && k > 0) {
        do {
          fromFirst = fromFirst->m_next;
        } while (--k);
      }
      m_key = fromFirst;
    }
  }
  if (time) {
    int more = 1;

    while (more) {
      CanimKey *next;
      int keyTime;

      if (*time <= 0) {
        break;
      }
      next = NextKey();
      keyTime = next->m_time[((u32)m_flags >> DIR_SIGN_SHIFT) & 1];
      if (keyTime >= 0 && keyTime < *time) {
        *time -= keyTime;
        m_key = next;
      } else {
        more = 0;
      }
    }
  }
}

/* The key |direction| steps along, the direction chosen first by the order. */
CanimKey *CanimBase::NextKey() {
  int flags = m_flags; // the flags word, kept for the flip
  int steps = abs(m_bits.m_dir);
  int mode = m_order;
  CanimKey *next;
  next = 0;

  switch (mode) {
  case ORDER_NEXT:
    break;
  case ORDER_BOUNCE: {
    CanimKey *current = m_key;

    if ((current->m_last && m_bits.m_dir > 0) ||
        (current->m_prev->m_last && m_bits.m_dir < 0)) {
      // the direction flipped in the word read first: as a bit-field store, GCC
      // copies the word into another register in both branches to it
      m_flags = (flags & ~DIR_MASK) | (-m_bits.m_dir & DIR_MASK);
    }
    break;
  }
  case ORDER_RANDOM:
    steps = Random::Next(5) & DIR_MASK; // generator 5: the animations'
    m_bits.m_dir = (Random::Next(5) & 2) - 1;
    break;
  }
  if (steps) {
    next = m_key;
    if (m_bits.m_dir > 0) {
      CanimKey *from = next;
      do {
        next = from->m_next;
      } while (--steps);
    } else if (m_bits.m_dir < 0) {
      CanimKey *from = next;
      do {
        next = from->m_prev;
      } while (--steps);
    }
  }
  return next;
}

/* CobjetLink's destructor: its list walked (its elements' destructors are
 * empty). */
CobjetLink::~CobjetLink() {
  CobjetLink *link = this;

  if (link) {
    do {
      link = link->m_next;
    } while (link);
  }
}

/* An animation stepped along its keys by its clock: when the step's time is
 * over, on to the next key (snapped to the run's start at its end, in
 * ORDER_NEXT), started again through its vtable, the progress in 16.16; again
 * while it's past the end. 1 while it runs. */
/* The ORDER_NEXT compared with m_order is a user variable (orderNext) set
 * before the test
 * of atRunEnd (loop.c then leaves it in the loop, set again in the test's delay
 * slot), the duration is in duration (read again after the calls, its one
 * register the division's), and the direction is read in the test at each use
 * (as a local it took a copy and other registers). */
int CanimBase::Update() {
  int now = s_clockTimes[m_bits.m_clock];
  int called = 0;
  int again;
  int running;

  do {
    running = 0;
    again = 0;
    m_endKey = 0;
    if (m_key && m_nextKey) {
      CanimKey *next = m_nextKey;
      int atRunEnd = 0;
      int elapsed;
      int duration;

      if ((m_bits.m_dir > 0 && next->m_last) ||
          (m_bits.m_dir < 0 && next->m_prev->m_last)) {
        atRunEnd = 1;
      }
      elapsed = now - m_startTime;
      duration = m_duration;
      if (elapsed >= duration || duration <= 0) {
        int rest = elapsed - duration;
        int orderNext;

        m_key = m_nextKey;
        orderNext = ORDER_NEXT;
        if (atRunEnd && m_order == orderNext) {
          Seek(0, &rest, 0);
          ApplyKey();
        }
        if (m_play == PLAY_ALWAYS || (m_play == PLAY_RUN && !atRunEnd)) {
          Start(m_duration, 0, called, rest);
        } else {
          m_endKey = m_nextKey;
          m_nextKey = 0;
        }
        duration = m_duration;
        if (duration <= 0) {
          goto done;
        }
      }
      m_progress = ((now - m_startTime) << PROGRESS_SHIFT) / duration;
    done:
      m_lastTime = now;
      running = m_nextKey || m_endKey;
      if (m_progress > PROGRESS_END) {
        if (m_nextKey) {
          again = 1;
        } else if (m_endKey) {
          again = 0;
          m_progress = PROGRESS_END;
        }
      }
    }
    called = 1;
  } while (again);
  return running;
}

void CanimBase::KeepState() {}

void CanimBase::ApplyKey() {}

/* The file's data (0x800C873C): the animation table and the object animated,
 * then CanimBase's vtable (GCC's). */
CanimTable *gCobjetAnims = 0;
Cobjet *gCobjetAnimated = 0;
