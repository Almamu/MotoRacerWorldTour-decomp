#include "common.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"

/* The game's code built with GCC 2.91.66: a value eased towards a target (an animation
 * channel): its constructor, its set-up and its step, called from many files. One original file
 * (docs/source_files.md): it follows the HUD's file (whose last functions are its items'
 * IsUsed, inlines written at the end) and comes before the replay's; the old chunk_45's tail and
 * chunk_45b. Built with -fno-gcse, which func_8006BBC4 needs and the other two don't mind.
 * (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {
// An animation channel (0x1C bytes)
struct AnimChan {
    int m_00, m_04;
    int m_08, m_0C; // 0x3AE, 0x333 to start with
    int m_10;
    int m_14, m_18;
};

AnimChan *func_8006BB70(AnimChan *c);
void func_8006BB9C(AnimChan *c, int a);
}

/* The channel's constructor. */
AnimChan *func_8006BB70(AnimChan *c) {
    func_8006BB9C(c, 0);
    return c;
}

void func_8006BB9C(AnimChan *c, int a) {
    c->m_00 = a;
    c->m_04 = a;
    c->m_10 = a;
    c->m_14 = 0;
    c->m_18 = 0;
    c->m_08 = 0x3AE;
    c->m_0C = 0x333;
}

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
