#ifndef LANGIMG_FONT_H
#define LANGIMG_FONT_H

#include "common.h"

// The fonts and their texts (chunk_55; docs/formats/vrm.md, "FNTS"): a font's
// glyphs drawn as sprites, measured, kerned (by pairs or a table after the
// glyphs, or by a kerning table of the language's file), the text's colour
// and alignment set in globals before drawing; and the small table of keys
// and values the menus keep their fonts in (gFontTable).

extern "C" {
// A glyph: its corner in the texture page and its size
struct FontGlyph {
    u8 m_u;
    u8 m_v;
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
    u8 m_height;
    u8 m_count; // its glyphs
    u8 m_first; // the first glyph's character
    u8 m_03;
    s8 m_spacing; // added after every glyph
    u8 m_lineGap; // added to the height between lines (signed)
    u8 m_space;   // a space's width
    // With m_pairs: a table of count * count kernings before the glyphs (else m_pairs pairs);
    // without: the language's kerning table it uses (gKernTables), unless m_kernScale is 0xFFFF
    u8 m_kern;
    u16 m_pairs;     // the kerning pairs before the glyphs
    u16 m_kernScale; // what the kerning table's values are divided by (times the height)
    u8 m_0C[8];
    u16 m_palette; // its CLUT
    u16 m_tpage;   // its texture page
    union {
        FontGlyph m_glyphs[1]; // after the pairs or the table, if any
        FontPair m_pairList[1];
    };
};

// A kerning table of the language's file (root 8: MR3, CENTURGI, CENTURYG): by first
// character from 32, the second characters' spans, each a character and its kerning
struct KernSpan {
    u8 m_char;
    s8 m_kern;
};
struct KernTable {
    u8 m_00[0x30]; // its name at 4
    u8 *m_counts;  // each first character's spans
    KernSpan **m_spans;
};
struct KernTables {
    KernTable **m_tables;
    int m_count;
};

// A list of named items, the name at 4 (chunk_65's NameListFind; KernTables is one)
struct NamedItem {
    int m_00;
    char m_name[1];
};
struct NameList {
    NamedItem **m_items;
    int m_count;
};

// A table of keys (0 for none) and their values
struct KeyTable {
    int *m_keys;
    int *m_values;
    int m_count;
};

// Set before a text is drawn: gFontFlags' low four bits align each line of a text (0 left,
// 1 centred, 2 right on the widest), 0x10 and 0x20 put x at the middle or the right, 0x100
// and 0x200 y at the middle or the bottom, 0x8000 makes FontDrawEditing's character blink,
// and 0xF000 picks FontDrawText's drawer. gFontMode's bits 0-1 are the semi-transparency's
// rate; FontSetColour makes gFontPrimColour from gFontColour (bit 3; with bit 2
// semi-transparent) or gFontGrey (bit 2 semi-transparent, else bits 0-1: grey, or only red,
// green or blue). gFontSpacing and gFontPalette override the font's, or are -1.
extern int gFontFlags;
extern u8 gFontMode;
extern u8 gFontGrey;
extern int gFontColour;
extern u8 gFontColourG, gFontColourB; // gFontColour's second and third bytes
extern int gFontPrimColour;
extern int gFontSpacing;
extern short gFontPalette;
// The fonts' table (the menus' modules fill it; chunk_03 draws a text in its i-th key)
extern KeyTable *gFontTable;
// The editing character's grey, up and down (FontBlinkUpdate)
extern int gFontBlink;
extern int gFontBlinkFalling;
// The language file's kerning tables (its root 8)
extern KernTables *gKernTables;
// The index of the item named name (any case) in l, or -1 (chunk_65)
int NameListFind(NameList *l, const char *name);
// Where FontDrawKerned's last text went, and its size
extern short gFontBoxX;
extern short gFontBoxY;
extern short gFontBoxW;
extern short gFontBoxH;

void FontSetKerning(Font *f, u16 table, u16 scale);
int FontKernPair(Font *f, u8 a, u8 b);
int FontLineWidthKerned(Font *f, char *s);
int FontTextSizeKerned(Font *f, char *s, u32 *size, short *first);
int FontDrawKerned(Font *f, char *s, int x, int y);
void FontDraw(Font *f, char *s, int x, int y, short *r);
int FontTextWidth(Font *f, char *s);
int FontToSymbol(s8 c);
int FontFromSymbol(s8 c);
void FontBlinkUpdate(void);
int FontDrawEditing(Font *f, char *s, int x, int y, int n, s8 *a, int *b);
int FontDrawText(Font *f, char *s, int x, int y);
void FontSetColour(void);
int KernTableGet(KernTable *t, short a, short b);

KeyTable *KeyTableInit(KeyTable *t);
void KeyTableDelete(KeyTable *t, int flags);
void KeyTableFree(KeyTable *t);
void KeyTableAlloc(KeyTable *t, int n);
int KeyTableAdd(KeyTable *t, int key, int value);
void KeyTableRemoveAt(KeyTable *t, int i);
int KeyTableFind(KeyTable *t, int key);
int KeyTableFirstFree(KeyTable *t);
int KeyTableKey(KeyTable *t, int i);
}

#endif
