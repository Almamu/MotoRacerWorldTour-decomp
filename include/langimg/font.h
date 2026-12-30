#ifndef LANGIMG_FONT_H
#define LANGIMG_FONT_H

#include "common.h"
#include "langimg/strutil.h"

// The fonts and their texts (chunk_55; docs/formats/vrm.md, "FNTS"): a font's
// glyphs drawn as sprites, measured, kerned (by pairs or a table after the
// glyphs, or by a kerning table of the language's file), the text's colour
// and alignment set in globals before drawing; and the small table of keys
// and values the menus keep their fonts in (gFontTable).

// A glyph: its corner in the texture page (u in the low byte, v in the high:
// a sprite's UV) and its size
struct FontGlyph {
  u16 m_uv;
  u8 m_width;
  u8 m_height;
};

// A kerning pair: the two characters and what's added between them
struct FontPair {
  s8 m_first;
  s8 m_second;
  short m_kern;
};

// A font (a .Vrm's FNTS chunk)
struct Font {
  // gFontFlags: how a text is placed
  enum {
    ALIGN_LEFT, // each line of the text aligned on the widest
    ALIGN_CENTRE,
    ALIGN_RIGHT,
    ALIGN_MASK = 0xF,
    ANCHOR_X_MIDDLE = 0x10, // x is the text's middle
    ANCHOR_X_RIGHT = 0x20,  // x is its right
    ANCHOR_X_MASK = 0xF0,
    ANCHOR_Y_MIDDLE = 0x100, // y is the text's middle
    ANCHOR_Y_BOTTOM = 0x200, // y is its bottom
    ANCHOR_Y_MASK = 0xF00,
    BLINK_EDITING = 0x8000, // Font::DrawEditing's character blinks
    DRAWER_KERNED = 0,      // Font::DrawText's drawer: Font::DrawKerned
    DRAWER_MASK = 0xF000
  };
  // gFontMode
  enum {
    MODE_RATE_MASK = 3, // the semi-transparency's rate (and the grey's channels
                        // without MODE_SEMI_TRANS and MODE_COLOUR)
    MODE_SEMI_TRANS = 4,
    MODE_COLOUR = 8 // gFontColour, not gFontGrey
  };
  // A text's control characters
  enum {
    CHAR_COLOUR = 1, // the next three bytes are the colour from here on
    CHAR_ICON = 2    // the next byte is an icon's gVrmTable index
  };

  u8 m_height;
  u8 m_count;   // its glyphs
  u8 m_first;   // the first glyph's character
  u8 m_03;      // no use as a field (only its place in the struct)
  s8 m_spacing; // added after every glyph
  u8 m_lineGap; // added to the height between lines (signed)
  u8 m_space;   // a space's width
  // With m_pairs: a table of count * count kernings before the glyphs (else
  // m_pairs pairs); without: the language's kerning table it uses
  // (gKernTables), unless m_kernScale is 0xFFFF
  u8 m_kern;
  u16 m_pairs;     // the kerning pairs before the glyphs
  u16 m_kernScale; // what the kerning table's values are divided by (times the
                   // height)
  u8 m_0C[8];
  u16 m_palette; // its CLUT
  u16 m_tpage;   // its texture page
  union {
    FontGlyph m_glyphs[1]; // after the pairs or the table, if any
    u32 m_glyphWords[1];   // the glyphs as words (Font::Draw reads them so)
    FontPair m_pairList[1];
    // With m_pairs and m_kern: the count * count kernings (by second, then
    // first character), the glyphs after them on a word
    s8 m_kerns[1];
  };

  void SetKerning(u16 table, u16 scale);
  int KernPair(u8 a, u8 b);
  int LineWidthKerned(char *s);
  int TextSizeKerned(char *s, u32 *size, short *first);
  int DrawKerned(char *s, int x, int y);
  void Draw(char *s, int x, int y, short *r);
  int TextWidth(char *s);
  int DrawEditing(char *s, int x, int y, int n, s8 *a, int *b);
  int DrawText(char *s, int x, int y);
};

// A kerning table of the language's file (root 8: MR3, CENTURGI, CENTURYG): by
// first character from 32, the second characters' spans, each a character and
// its kerning
struct KernSpan {
  u8 m_char;
  s8 m_kern;
};
struct KernTable {
  u8 m_00[0x30]; // its name at 4
  u8 *m_counts;  // each first character's spans
  KernSpan **m_spans;

  // The kerning of the pair (a, b): a binary search of a's spans for b
  int Get(short a, short b);
};
struct KernTables : NameList {
  KernTable *Table(int i) { return (KernTable *)m_items[i]; }
};

// A table of keys (0 for none) and their values (KeyTable a placeholder name)
struct KeyTable {
  int *m_keys;
  int *m_values;
  int m_count;

  KeyTable();
  ~KeyTable(); // Free
  void Free();
  void Alloc(int n);
  int Add(int key, int value);
  void RemoveAt(int i);
  int Find(int key);
  int FirstFree();
  int Key(int i);
};

extern "C" {

// Set before a text is drawn: gFontFlags (Font::ALIGN_*, ANCHOR_*,
// BLINK_EDITING and DRAWER_*) and gFontMode (Font::MODE_*); FontSetColour
// makes gFontPrimColour from gFontColour or gFontGrey (without MODE_SEMI_TRANS
// the mode's low bits pick grey, or only red, green or blue). gFontSpacing and
// gFontPalette override the font's, or are -1.
extern int gFontFlags;
extern u8 gFontMode;
extern u8 gFontGrey;
extern int gFontColour;
extern int gFontPrimColour;
extern int gFontSpacing;
extern short gFontPalette;
// The fonts' table (the menus' modules fill it; chunk_03 draws a text in its
// i-th key)
extern KeyTable *gFontTable;
// The editing character's grey, up and down (FontBlinkUpdate)
extern int gFontBlink;
extern int gFontBlinkFalling;
// The language file's kerning tables (its root 8)
extern KernTables *gKernTables;
// A text built to be drawn (0x100 bytes, chunk_71b's; chunks 9-57), declared a
// char: small, its address one la
extern char gTextWork;
// Where Font::DrawKerned's last text went, and its size
extern short gFontBoxX;
extern short gFontBoxY;
extern short gFontBoxW;
extern short gFontBoxH;

int FontToSymbol(s8 c);
int FontFromSymbol(s8 c);
void FontBlinkUpdate(void);
void FontSetColour(void);
}

#endif
