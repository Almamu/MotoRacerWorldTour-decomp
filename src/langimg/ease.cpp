#include "langimg/ease.h"
#include "common.h"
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
void Ease::Reset(int value) {
  m_value = value;
  m_target = value;
  m_lastTarget = value;
  m_from = 0;
  m_to = 0;
  m_rate = EASE_DEFAULT_RATE;
  m_lead = EASE_DEFAULT_LEAD;
}

// The chunk's -fno-gcse keeps the last test's sums apart from the one after it;
// the target's copy into endCopy (the original's $t2) is what the last test
// reads.
/* The value eased towards its target for dt; the new value. */
int Ease::Step(int dt) {
  int value = m_value;
  int target = m_target;
  int lead;
  int step;

  if (target != value) {
    if (dt <= 0) {
      return value;
    }
    if (target != m_lastTarget) {
      m_from = value;
      m_to = target;
      m_lastTarget = target;
      lead = (target - value) * m_lead / ONE;
      if ((lead > 0 && !(value < value - lead)) ||
          (lead < 0 && !(value - lead < value))) {
        m_from = m_value - lead;
      }
      value = m_value;
    }
    int end = m_to;
    int endCopy = end;
    if (m_from != end) {
      step = MULSHIFT(m_rate * (end - value), dt * (m_from - value), 12);
      // 38: a tuning divisor (the rate's scale), meaning unknown
      step /= (m_from - end) * 38;
      if (step == 0) {
        if (value < end) {
          step = 1;
        } else if (end < value) {
          step = -1;
        }
      }

      if ((value < end && endCopy < value + step) ||
          (endCopy < value && value + step < endCopy)) {
        step = end - value;
      }
      {
        int newValue = value + step;

        m_value = newValue;
        value = newValue;
      }
    }
    {
      int newValue = value < -ONE ? -ONE : value > ONE ? ONE : value;

      m_value = newValue;
      value = newValue;
    }
  }
  return value;
}
