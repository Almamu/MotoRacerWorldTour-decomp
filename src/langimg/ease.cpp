#include "langimg/ease.h"
#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/timer.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: a value eased towards a target (an
 * animation channel): its constructor, its set-up and its step, called from
 * many files. One original file (docs/source_files.md): it follows the HUD's
 * file (whose last functions are its items' IsUsed, inlines written at the end)
 * and comes before the replay's; the old chunk_45's tail and chunk_45b. Built
 * with -fno-gcse, which Ease::Step needs and the other two don't mind.
 * (docs/matching/issue-46-langimg-chunk45.md) */

/* The constructor: the value at 0. */
Ease::Ease() { Reset(0); }

/* The value and its target at a, with the default rate and lead. */
void Ease::Reset(int a) {
  m_value = a;
  m_target = a;
  m_lastTarget = a;
  m_from = 0;
  m_to = 0;
  m_rate = DEFAULT_RATE;
  m_lead = DEFAULT_LEAD;
}

// The chunk's -fno-gcse keeps the last test's sums apart from the one after it;
// the target's copy into t2 (the original's $t2) is what the last test reads.
/* The value eased towards its target for dt; the new value. */
int Ease::Step(int dt) {
  int cur = m_value;
  int tgt = m_target;
  int back;
  int step;

  if (tgt != cur) {
    if (dt <= 0) {
      return cur;
    }
    if (tgt != m_lastTarget) {
      m_from = cur;
      m_to = tgt;
      m_lastTarget = tgt;
      back = (tgt - cur) * m_lead / ONE;
      if ((back > 0 && !(cur < cur - back)) ||
          (back < 0 && !(cur - back < cur))) {
        m_from = m_value - back;
      }
      cur = m_value;
    }
    int tg = m_to;
    int t2 = tg;
    if (m_from != tg) {
      step = MULSHIFT(m_rate * (tg - cur), dt * (m_from - cur), 12);
      step /= (m_from - tg) * 38;
      if (step == 0) {
        if (cur < tg) {
          step = 1;
        } else if (tg < cur) {
          step = -1;
        }
      }

      if ((cur < tg && t2 < cur + step) || (t2 < cur && cur + step < t2)) {
        step = tg - cur;
      }
      {
        int v = cur + step;

        m_value = v;
        cur = v;
      }
    }
    {
      int v = cur < -ONE ? -ONE : cur > ONE ? ONE : cur;

      m_value = v;
      cur = v;
    }
  }
  return cur;
}
