/* libgpu's SetDefDrawEnv: a drawing environment's defaults for an area of
 * the frame buffer. In 4.3's EXT.OBJ (the game) and 4.4's E03.OBJ (the boot
 * executable).
 *
 * Adapted from psy-q-decomp's src/gpu/ext.c (VERSION 40 on)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the types written with
 * lib/psyq/include's. */

#include <libgpu.h>

int GetVideoMode(void);

DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h) {
    int videoMode = GetVideoMode();

    env->clip.x = x;
    env->clip.y = y;
    env->clip.w = w;
    env->tw.x = 0;
    env->tw.y = 0;
    env->tw.w = 0;
    env->tw.h = 0;
    env->r0 = 0;
    env->g0 = 0;
    env->b0 = 0;
    env->dtd = 1;
    env->clip.h = h;
    env->dfe = videoMode ? h < 289 : h < 257;
    env->ofs[0] = x;
    env->ofs[1] = y;
    env->tpage = 10;
    env->isbg = 0;
    return env;
}
