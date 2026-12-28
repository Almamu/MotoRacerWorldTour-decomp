#ifndef LANGIMG_SPRITE_H
#define LANGIMG_SPRITE_H

// chunk_51's sprites: a texture (ui.h's VrmTexture, a BLKS descriptor of the
// VRAM bank) drawn at a place on the screen, aligned, at its size or scaled,
// in the mode, brightness and colour the callers set in the gSprite globals
// before each. The HUD, the menus' buttons, the race's panels. Plain names: no
// class is known.

#include "common.h"
#include "langimg/ui.h"

#ifdef __cplusplus
extern "C" {
#endif

// How the next sprites are drawn: bits 0-1 the semi-transparency mode (or,
// opaque and not coloured, the one channel gSpriteLevel lights: 1 red, 2 green,
// 3 blue), bit 2 semi-transparent, bit 3 coloured by gSpriteRed-gSpriteBlue
// rather than grey at gSpriteLevel
extern u8 gSpriteMode;
extern u8 gSpriteLevel; // the grey level (0x80 the texture's own colours)
extern u8 gSpriteRed, gSpriteGreen, gSpriteBlue;
// The three as one word (0xBBGGRR), as most callers set them
extern int gSpriteColour asm("gSpriteRed");

// Placing: align's 0x10 centred and 0x20 right of x, 0x100 middle and 0x200
// above y. Each returns 1.
// Texture t at (x, y), at its size
int SpriteDraw(VrmTexture *t, int align, int x, int y);
// Texture t at (x, y), its size scaled by sx and sy (4.12; by their inverse
// when scaled)
int SpriteDrawScaled(VrmTexture *t, int align, int x, int y, int sx, int sy,
                     int scaled);

#ifdef __cplusplus
}
#endif

#endif
