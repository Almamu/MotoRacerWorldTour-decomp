#include "common.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"
#include "langimg/ease.h"

/* The game's code built with GCC 2.91.66: a value eased towards a target (an animation
 * channel): its constructor, its set-up and its step, called from many files. One original file
 * (docs/source_files.md): it follows the HUD's file (whose last functions are its items'
 * IsUsed, inlines written at the end) and comes before the replay's; the old chunk_45's tail and
 * chunk_45b. Built with -fno-gcse, which EaseStep needs and the other two don't mind.
 * (docs/matching/issue-46-langimg-chunk45.md) */

/* The constructor: the value at 0. */
Ease *EaseInit(Ease *c) {
    EaseReset(c, 0);
    return c;
}

/* The value and its target at a, with the default rate and lead. */
void EaseReset(Ease *c, int a) {
    c->m_value = a;
    c->m_target = a;
    c->m_lastTarget = a;
    c->m_from = 0;
    c->m_to = 0;
    c->m_rate = 0x3AE;
    c->m_lead = 0x333;
}

// The chunk's -fno-gcse keeps the last test's sums apart from the one after it; the target's
// copy into t2 (the original's $t2) is what the last test reads.
/* The value eased towards its target for dt; the new value. */
int EaseStep(Ease *o, int dt) {
    int cur = o->m_value;
    int tgt = o->m_target;
    int back;
    int step;

    if (tgt != cur) {
        if (dt <= 0) {
            return cur;
        }
        if (tgt != o->m_lastTarget) {
            o->m_from = cur;
            o->m_to = tgt;
            o->m_lastTarget = tgt;
            back = (tgt - cur) * o->m_lead / 4096;
            if ((back > 0 && !(cur < cur - back)) || (back < 0 && !(cur - back < cur))) {
                o->m_from = o->m_value - back;
            }
            cur = o->m_value;
        }
        int tg = o->m_to;
        int t2 = tg;
        if (o->m_from != tg) {
            step = MULSHIFT(o->m_rate * (tg - cur), dt * (o->m_from - cur), 12);
            step /= (o->m_from - tg) * 38;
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

                o->m_value = v;
                cur = v;
            }
        }
        {
            int v = cur < -0x1000 ? -0x1000 : cur > 0x1000 ? 0x1000 : cur;

            o->m_value = v;
            cur = v;
        }
    }
    return cur;
}
