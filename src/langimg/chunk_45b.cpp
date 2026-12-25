#include "common.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"

/* (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {
// A value eased towards a target
struct Ease45 {
    int m_00; // the value, within -0x1000..0x1000
    int m_04; // the target
    int m_08; // the rate
    int m_0C; // how far back from the value the ease starts (/4096)
    int m_10; // the target last seen
    int m_14; // the ease's start
    int m_18; // its end
};

int func_8006BBC4(Ease45 *o, int dt);
}

// The chunk's -fno-gcse keeps the last test's sums apart from the one after it; the target's
// copy into t2 (the original's $t2) is what the last test reads.
/* The value eased towards its target for dt; the new value. */
int func_8006BBC4(Ease45 *o, int dt) {
    int cur = o->m_00;
    int tgt = o->m_04;
    int back;
    int step;

    if (tgt != cur) {
        if (dt <= 0) {
            return cur;
        }
        if (tgt != o->m_10) {
            o->m_14 = cur;
            o->m_18 = tgt;
            o->m_10 = tgt;
            back = (tgt - cur) * o->m_0C / 4096;
            if ((back > 0 && !(cur < cur - back)) || (back < 0 && !(cur - back < cur))) {
                o->m_14 = o->m_00 - back;
            }
            cur = o->m_00;
        }
        int tg = o->m_18;
        int t2 = tg;
        if (o->m_14 != tg) {
            step = MULSHIFT(o->m_08 * (tg - cur), dt * (o->m_14 - cur), 12);
            step /= (o->m_14 - tg) * 38;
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

                o->m_00 = v;
                cur = v;
            }
        }
        {
            int v = cur < -0x1000 ? -0x1000 : cur > 0x1000 ? 0x1000 : cur;

            o->m_00 = v;
            cur = v;
        }
    }
    return cur;
}
