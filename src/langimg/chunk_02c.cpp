#include "common.h"
#include "langimg/cobjet.h"

/* chunk_02b's CobjetAnglesCache alone, built with split addresses: its tables'
 * addresses are lui + addiu into a register then added to the index, which
 * the unsplit chunk_02b and chunk_02d fold into sym(reg) addressing
 * (docs/matching/issue-3-langimg-chunk02.md). */

/* The angle table as a scalar (by its asm name): indexed from its address,
 * GCC loads the index before the address's lui, as the original. */
extern SVECTOR D_800CA780s asm("gCobjetAngles");

/* Caches an object's angles, over the oldest entry. */
void CobjetAnglesCache(Cobjet *o, SVECTOR *v) {
    Cobjet **p;

    if (++gCobjetAngleLast >= 10) {
        gCobjetAngleLast = 0;
    }
    p = &gCobjetAngleObjects[gCobjetAngleLast];
    (&D_800CA780s)[gCobjetAngleLast] = *v;
    *p = o;
}
