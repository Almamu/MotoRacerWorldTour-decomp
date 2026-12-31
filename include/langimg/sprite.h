#ifndef LANGIMG_SPRITE_H
#define LANGIMG_SPRITE_H

// chunk_51's sprites: a texture (ui.h's VrmTexture, a BLKS descriptor of the
// VRAM bank) drawn at a place on the screen, aligned, at its size or scaled
// (VrmTexture::Draw and DrawScaled), in the mode, brightness and colour the
// callers set in the gSprite globals before each. The HUD, the menus' buttons,
// the race's panels.

#include "common.h"
#include "langimg/ui.h"

// How the next sprites are drawn: bits 0-1 the semi-transparency mode (or,
// opaque and not coloured, the one channel gSpriteLevel lights: 1 red, 2 green,
// 3 blue), bit 2 semi-transparent, bit 3 coloured by gSpriteColour rather
// than grey at gSpriteLevel: the bits of the text's mode (Font::MODE_*)
extern u8 gSpriteMode;
extern u8 gSpriteLevel; // the grey level (0x80 the texture's own colours)
// gSpriteMode's bits
enum {
  SPRITE_RATE_MASK = 3,  // the semi-transparency mode (or the channel lit)
  SPRITE_SEMI_TRANS = 4, // semi-transparent
  SPRITE_COLOURED = 8    // coloured by gSpriteColour
};
#define SPRITE_LEVEL_NEUTRAL 0x80 // gSpriteLevel: the texture's own colours
// The colour the sprites are drawn in: its three channels, or the three as
// one word (0xBBGGRR), as most callers set them
union SpriteColour {
  struct {
    u8 m_red, m_green, m_blue;
  } m_rgb;
  int m_word;
};
extern SpriteColour gSpriteColour;

#endif
