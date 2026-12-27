#include "common.h"
#include "mulshift.h"
#include "langimg/motor.h"
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66: MotorApplySetup, alone between the bike model's file
 * (chunk_42, which ends with its copy of MatRotationSV) and the rumble's -G0 file (chunk_44b);
 * it reads no global, so its -G0 build is the same and it may be the rumble file's first function
 * (docs/source_files.md). (docs/matching/issue-45-langimg-chunk44.md) */

/* The motor set up from choice i of the parts: each gear's ratio (the gearbox's, final
 * drive's and wheel's factors multiplied, in 4096ths), the gear count, and its values scaled
 * by the engine's. */
void MotorApplySetup(MotorConfig *s, int i, Motor *m) {
    int j = 0;
    MotorSetup *c = &s->m_setups[i];

    if (s->m_gearCount > 0) {
        int *r = m->m_ratio;

        do {
            MotorParts *t = s->m_parts;

            *r++ = MathShlDiv(t->m_gearbox[j][c->m_gearbox[j]][0] *
                                  t->m_finalDrive[c->m_finalDrive][0] * t->m_wheel[c->m_wheel][0],
                              12,
                              t->m_gearbox[j][c->m_gearbox[j]][1] *
                                  t->m_finalDrive[c->m_finalDrive][1] * t->m_wheel[c->m_wheel][1]);
            j++;
        } while (j < s->m_gearCount);
    }
    {
        int v = m->m_horsepower * 736;
        int k;

        m->m_gears = s->m_gearCount;
        m->m_peakPower = v;
        {
            int sc = s->m_parts->m_atPeak[c->m_engine].a;

            m->m_peakPower = MULSHIFT(m->m_peakPower, sc, 12);
        }
        {
            int sc = s->m_parts->m_atPeak[c->m_engine].b;

            m->m_peakRpm = MULSHIFT(m->m_redline, sc, 12);
        }
        m->m_powerRedline = v;
        {
            int sc = s->m_parts->m_atRedline[c->m_engine].a;

            m->m_powerRedline = MULSHIFT(m->m_powerRedline, sc, 12);
        }
        m->m_power0 = v;
        {
            int sc = s->m_parts->m_atIdle[c->m_engine].a;

            m->m_power0 = MULSHIFT(m->m_power0, sc, 12);
        }
        {
            int sc = s->m_parts->m_atIdle[c->m_engine].b;

            k = MULSHIFT(m->m_redline, sc, 12);
        }
        m->m_idle = k;
        m->m_idle = (m->m_idle << 12) / m->m_redline;
    }
    MotorInit(m);
}
