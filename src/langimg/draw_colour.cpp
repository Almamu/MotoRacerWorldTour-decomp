/* The drawing code's last function and its global (docs/source_files.md): the
 * model's colour applied to its packets, then the environment map, whose
 * static initializer ends the drawing code. A file of its own, built without
 * the first scheduling pass (-fno-schedule-insns, the Makefile): the original
 * computes the colour in its source order, which GCC's first pass always
 * interleaves; no other function of the drawing code builds with the flag. */

#include "common.h"
#include "gte.h"
#include "langimg/envmap.h"
#include "langimg/frame.h"
#include "langimg/mesh.h"
#include "match.h"
#include "psyq.h"

/* The model's colour applied to the packets drawn since prim: each packet's
 * first colour depth-cued (DPCL, IR0 0) towards it, as 15 bits. */
void ModelApplyColour(u8 *prim, u32 c) {
  u8 *p = prim;
  u8 *end = gPacketNext;
  int z = 0;
  u32 k;

  GTE_MTC2(z, 8);
  {
    u32 r = (c >> 2) & 0x1F;
    u32 g = (c >> 5) & 0x3E0;

    c >>= 8;
    c &= 0x7C00;
    k = r | g;
    k |= c;
  }
  while (p < end) {
    int n = ((s8 *)p)[3];

    GTE_LWC2(6, 4, p);
    GTE_MTC2(k, 28);
    GTE_DPCL();
    GTE_SWC2(22, 4, p);
    p += n * 4 + 4;
  }
}

/* The file's uninitialized global (docs/data_map.md, ".bss"): the environment
 * map. The file is built with -fconserve-space (the Makefile), so it is a
 * common symbol built by GCC's static initializer under its sentry
 * (__sngEnvMap, in .sbss 0x800CBC98, then the map on 8): EnvMap's constructor
 * is empty, so the initializer is the sentry's count alone (was chunk_55's
 * first function). */
EnvMap gEnvMap;
// The map's fields other files read by names of their own (envmap.h)
__asm__(".globl gEnvMapIndex, gEnvMapTexture, gEnvMapModel, gEnvMapUV00, "
        "gEnvMapUV02, gEnvMapUV11, gEnvMapUVTx, gEnvMapUVTy");
SECOND_NAME("gEnvMapIndex", "gEnvMap");
SECOND_NAME("gEnvMapTexture", "gEnvMap + 4");
SECOND_NAME("gEnvMapModel", "gEnvMap + 0x14");
SECOND_NAME("gEnvMapUV00", "gEnvMap + 0x18");
SECOND_NAME("gEnvMapUV02", "gEnvMap + 0x1C");
SECOND_NAME("gEnvMapUV11", "gEnvMap + 0x20");
SECOND_NAME("gEnvMapUVTx", "gEnvMap + 0x2C");
SECOND_NAME("gEnvMapUVTy", "gEnvMap + 0x30");
