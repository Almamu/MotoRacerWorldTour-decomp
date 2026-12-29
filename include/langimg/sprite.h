#ifndef LANGIMG_SPRITE_H
#define LANGIMG_SPRITE_H

// chunk_51's sprites: a texture (ui.h's VrmTexture, a BLKS descriptor of the
// VRAM bank) drawn at a place on the screen, aligned, at its size or scaled
// (VrmTexture::Draw and DrawScaled), in the mode, brightness and colour the
// callers set in the gSprite globals before each. The HUD, the menus' buttons,
// the race's panels.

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

#ifdef __cplusplus
}
#endif

#endif
