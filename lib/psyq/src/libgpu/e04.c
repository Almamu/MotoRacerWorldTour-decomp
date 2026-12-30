/* libgpu's SetDefDispEnv: a display environment's defaults for an area of
 * the frame buffer. In 4.3's EXT.OBJ (the game) and 4.4's E04.OBJ (the boot
 * executable).
 *
 * Adapted from psy-q-decomp's src/gpu/ext.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the types written with
 * lib/psyq/include's. */

#include <libgpu.h>

DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h) {
    env->disp.x = x;
    env->disp.y = y;
    env->disp.w = w;
    env->disp.h = h;
    env->screen.x = 0;
    env->screen.y = 0;
    env->screen.w = 0;
    env->screen.h = 0;
    env->isrgb24 = 0;
    env->isinter = 0;
    env->pad1 = 0;
    env->pad0 = 0;
    return env;
}
