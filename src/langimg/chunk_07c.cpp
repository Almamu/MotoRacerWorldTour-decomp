#include "common.h"
#include "langimg/particle.h"

/* The game's code built with GCC 2.91.66, -G8, unsplit addresses, after SkidMarksDrawSeen
 * (docs/matching/issue-8-langimg-chunk07.md). */

extern "C" {
void PosFromVec_07(SVECTOR *out, Vector3 *in); // chunk_07's copy of anim.h's PosFromVec
int func_800B6318(void);                       // rand
}

/* particle.h's: the end of the particles' and skid marks' file (from chunk_06's
 * ParticlesReset), which RandomFractionsInit ends, so its uninitialized globals
 * (docs/data_map.md, ".bss"): in .sbss, in this order (nothing reads D_800CA964);
 * gParticles, over SBSS_MAX bytes, in .bss. */
int gRandomFractionsRefs;
int D_800CA964;
short gRandomFractions[256];
Particles gParticles;

/* The random table, made by its first user. */
void RandomFractionsInit(void) {
    u32 i;

    if (++gRandomFractionsRefs == 1) {
        for (i = 0; i < 256; i++) {
            gRandomFractions[i] = (func_800B6318() << 12) / 32767;
        }
    }
}

void PosFromVec_07(SVECTOR *out, Vector3 *in) {
    short *s = (short *)in;
    int x = s[0];
    int y = s[2];
    int z = s[4];

    out->vx = x;
    out->vy = y;
    out->vz = z;
}
