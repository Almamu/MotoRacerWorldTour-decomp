#ifndef GPU_H
#define GPU_H

// The GPU's packet codes (a primitive's first colour word's top byte) and the
// draw mode word's bits, as the game's packets write them (the SDK's libgpu
// sets them through its setPoly*/setSprt* macros, which this build doesn't
// have).
enum {
  GPU_SEMI_TRANS = 0x02,  // a code's bit: semi-transparent
  GPU_RAW_TEXTURE = 0x01, // a code's bit: the texture not shaded

  GPU_POLY_F3 = 0x20,
  GPU_POLY_FT3 = 0x24,
  GPU_POLY_F4 = 0x28,
  GPU_POLY_FT4 = 0x2C,
  GPU_POLY_G3 = 0x30,
  GPU_POLY_GT3 = 0x34,
  GPU_POLY_G4 = 0x38,
  GPU_POLY_GT4 = 0x3C,
  GPU_TILE = 0x60,
  GPU_SPRT = 0x64,

  GPU_DRAW_MODE = 0xE1,        // the texture page, rate, dithering
  GPU_DRAW_RATE = 0x60,        // the draw mode's semi-transparency rate bits
  GPU_DRAW_RATE_SHIFT = 5,     // and their place
  GPU_DRAW_DITHER = 0x200,     // the draw mode's dithering
  GPU_DRAW_TO_DISPLAY = 0x400, // the draw mode's drawing to the shown area
  GPU_CODE_SHIFT = 24          // a code's place in its word
};

#endif
