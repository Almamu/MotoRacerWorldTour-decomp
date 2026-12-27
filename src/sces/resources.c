/* The boot executable's resources (0x8019DC88-0x801BD884), linked after the
 * VLC decoder: the language choice's sound bank (a VAB's header and body)
 * and three BSx0 pictures (docs/formats/bs.md). Each is a whole file, and
 * each is followed by a NUL padded to a word, as a C array with a
 * terminating NUL (a string, or bin2c's) is: the files were compiled in as
 * arrays. Here the arrays' bodies are the files in src/sces/data/, written
 * as initialisers at build time (tools/bin2c.py). */

#include "common.h"

/* The language choice's sounds (SsVabOpenHead, SsVabTransBody) */
u8 gMenuVh[] = {
#include "data/menu.vh.inc"
    0,
};
u8 gMenuVb[] = {
#include "data/menu.vb.inc"
    0,
};

/* "Sony Computer Entertainment Europe Presents" (640x256), before the
 * intro movie */
u8 gPresentsBs[] = {
#include "data/presents.bs.inc"
    0,
};

/* The language choice (640x256) */
u8 gLanguageBs[] = {
#include "data/language.bs.inc"
    0,
};

/* The title and its copyright (512x256), as the game starts */
u8 gTitleBs[] = {
#include "data/title.bs.inc"
    0,
};
