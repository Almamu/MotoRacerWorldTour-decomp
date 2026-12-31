#ifndef LANGIMG_FONT_H
#define LANGIMG_FONT_H

#include "common.h"
#include "langimg/singleton.h"
#include "langimg/strutil.h"
#include <libgpu.h>

// The fonts and their texts (chunk_55; docs/formats/vrm.md, "FNTS"): a font's
// glyphs drawn as sprites, measured, kerned (by pairs or a table after the
// glyphs, or by a kerning table of the language's file), the text's colour
// and alignment set in Font's static members before drawing; and the small
// table of keys and values the menus keep their fonts in (gFontTable).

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

#define FONT_DEFAULT -1       // Font::s_spacing, s_palette: the font's own
#define FONT_TAB_SPACES 2     // a tab's width, in spaces
#define FONT_KERN_NONE 0xFFFF // Font::m_kernScale without a kerning table

// s_flags' parts: the lines' alignment (ALIGN_*), x's and y's anchors
// (ANCHOR_*), the drawer (DRAWER_*)
#define FONT_ALIGN_MASK 0xF
#define FONT_ANCHOR_X_MASK 0xF0
#define FONT_ANCHOR_Y_MASK 0xF00
#define FONT_DRAWER_MASK 0xF000
// s_mode's semi-transparency rate (and, without MODE_SEMI_TRANS and
// MODE_COLOUR, the grey's channels: GREY_*)
#define FONT_MODE_RATE_MASK 3

// A font (a .Vrm's FNTS chunk)
// Font::s_grey: the level that leaves the texture's colours as they are
#define FONT_GREY_NEUTRAL 0x80

struct Font {
  // s_flags: how a text is placed
  enum {
    ALIGN_LEFT, // each line of the text aligned on the widest
    ALIGN_CENTRE,
    ALIGN_RIGHT,
    ANCHOR_X_MIDDLE = 0x10,  // x is the text's middle
    ANCHOR_X_RIGHT = 0x20,   // x is its right
    ANCHOR_Y_MIDDLE = 0x100, // y is the text's middle
    ANCHOR_Y_BOTTOM = 0x200, // y is its bottom
    BLINK_EDITING = 0x8000,  // Font::DrawEditing's character blinks
    DRAWER_KERNED = 0        // Font::DrawText's drawer: Font::DrawKerned
  };
  // s_mode
  enum {
    MODE_SEMI_TRANS = 4,
    MODE_COLOUR = 8, // s_colour, not s_grey
    // Without MODE_SEMI_TRANS and MODE_COLOUR, the grey's channels (the rate's
    // bits)
    GREY_ALL = 0,
    GREY_RED = 1,
    GREY_GREEN = 2,
    GREY_BLUE = 3
  };
  // A text's control characters
  enum {
    CHAR_COLOUR = 1, // the next three bytes are the colour from here on
    CHAR_ICON = 2    // the next byte is an icon's Vrm::s_table index
  };
  // The font's symbols (Font::ToSymbol): '-', '+', ' ', then '0' to '9'
  enum {
    SYMBOL_MINUS = 0x5B,
    SYMBOL_PLUS = 0x5C,
    SYMBOL_SPACE = 0x5D,
    SYMBOL_DIGITS = 0x5E
  };
  // The fonts' settings (font.cpp's .data), set before a text is drawn:
  // s_flags (ALIGN_*, ANCHOR_*, BLINK_EDITING and DRAWER_*) and s_mode
  // (MODE_*); Font::SetColour makes s_primColour from s_colour or s_grey
  // (without MODE_SEMI_TRANS the mode's low bits pick grey, or only red, green
  // or blue). s_spacing and s_palette override the font's, or are FONT_DEFAULT.
  static int s_flags;
  static u8 s_mode;
  static u8 s_grey;
  static int s_colour;
  static int s_primColour;
  static int s_spacing;
  static short s_palette;
  // The editing character's grey, up and down (Font::BlinkUpdate)
  static int s_blinkGrey;
  static int s_blinkFalling;
  // Where DrawKerned's last text went, and its size (font.cpp's .sbss)
  static RECT s_box;

  u8 m_height;
  u8 m_count;    // its glyphs
  u8 m_first;    // the first glyph's character
  u8 m_unused03; // nothing reads or writes it as a field
  s8 m_spacing;  // added after every glyph
  u8 m_lineGap;  // added to the height between lines (signed)
  u8 m_space;    // a space's width
  // With m_pairs: a table of count * count kernings before the glyphs (else
  // m_pairs pairs); without: the language's kerning table it uses
  // (Singleton<KernTables>::Get()), unless m_kernScale is FONT_KERN_NONE
  u8 m_kern;
  u16 m_pairs;      // the kerning pairs before the glyphs
  u16 m_kernScale;  // what the kerning table's values are divided by (times the
                    // height)
  u8 m_unused0C[8]; // nothing reads or writes them as a field
  u16 m_palette;    // its CLUT
  u16 m_tpage;      // its texture page
  union {
    FontGlyph m_glyphs[1]; // after the pairs or the table, if any
    u32 m_glyphWords[1];   // the glyphs as words (Font::Draw reads them so)
    FontPair m_pairList[1];
    // With m_pairs and m_kern: the count * count kernings (by second, then
    // first character), the glyphs after them on a word
    s8 m_kerns[1];
  };

  void SetKerning(u16 table, u16 scale);
  int KernPair(u8 first, u8 second);
  int LineWidthKerned(const char *text);
  int TextSizeKerned(const char *text, u32 *size, short *first);
  int DrawKerned(const char *text, int x, int y);
  void Draw(const char *text, int x, int y, RECT *box);
  int TextWidth(const char *text);
  int DrawEditing(char *text, int x, int y, int editIndex, s8 *choice,
                  int *lastEdited);
  int DrawText(const char *text, int x, int y);

  // '-', '+', ' ' and the digits to the font's symbols (SYMBOL_*), and back
  static int ToSymbol(s8 character);
  static int FromSymbol(s8 character);
  // The editing character's grey stepped (s_blinkGrey), each frame
  static void BlinkUpdate(void);
  // s_primColour made from s_colour, or s_grey (MODE_*)
  static void SetColour(void);
  // The colour set to c if it isn't already (raceslots.cpp's)
  static inline void UseColour(int c);
  // A sprite packet's colour and code word (p[1]) from the mode (font.cpp's)
  static inline void SetSpriteColour(u32 *packet);
};

// A kerning table of the language's file (root 8: MR3, CENTURGI, CENTURYG): by
// first character from 32, the second characters' spans, each a character and
// its kerning
struct KernSpan {
  u8 m_char;
  s8 m_kern;
};
#define KERN_FIRST_CHAR ' ' // the first character with spans
#define KERN_LAST_CHAR 224  // the last one kerned
#define KERN_OUTSIDE 3      // the kerning past KERN_LAST_CHAR

struct KernTable {
  u8 m_header[0x30]; // its name at 4 (read as a NameItem's)
  u8 *m_counts;      // each first character's spans
  KernSpan **m_spans;

  // The kerning of the pair (first, second): a binary search of first's spans
  // for second
  int Get(short first, short second);
};
struct KernTables : NameList {
  KernTable *Table(int i) { return (KernTable *)m_items[i]; }

private:
  friend struct Database;
  friend struct Singleton<KernTables>;
  // The data file's (bound by Database::Load)
  static KernTables *s_instance;
};

// A table of fonts (0 for none) and their values (gFontTable; KeyTable a
// placeholder name)
struct KeyTable {
  Font **m_keys;
  int *m_values;
  int m_count;

  KeyTable();
  ~KeyTable(); // Free
  void Free();
  void Alloc(int count);
  int Add(Font *key, int value);
  void RemoveAt(int i);
  int Find(Font *key);
  int FirstFree();
  Font *Key(int i);
};

// The fonts' table (the menus' modules fill it; chunk_03 draws a text in its
// i-th key)
extern KeyTable *gFontTable;
// The language file's kerning tables (its root 8)
// A text built to be drawn (chunk_71b's; chunks 9-57): small data to its
// readers (-G5956), its address one la
extern char gTextWork[0x100];

#endif
