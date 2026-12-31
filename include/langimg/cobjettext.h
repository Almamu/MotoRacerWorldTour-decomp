#ifndef COBJETTEXT_H
#define COBJETTEXT_H

// The class table's texts and HUD objects (cobjet.h includes this). None has a
// virtual function of its own, so GCC writes their vtables and destructors in
// each file that makes them (modulemenu.cpp's and raceslots.cpp's copies).
// Defined in the reverse of the order their vtables have in raceslots.cpp's
// data (GCC writes a file's vtables last class first)

// What a text object draws (CobjetVFonts::m_text, Cobjet2dVFonts::m_text): a
// model, a sprite or letters, and the letter typed in
struct CobjetTextBits {
  unsigned m_lo : 25;
  unsigned m_page : 4; // the colour page
  unsigned m_hi : 3;
};
struct VrmTexture;
struct UiList;
// m_flags' parts (CobjetText's m_flags): the kind, the screen (any), the
// semi-transparency and the style
#define COBJET_TEXT_KIND_MASK 7
#define COBJET_TEXT_SCREEN_ANY 0xF8
#define COBJET_TEXT_SEMI_TRANS_MASK 0x380000
#define COBJET_TEXT_STYLE_SHIFT 25
#define COBJET_TEXT_STYLE_MASK 0x1E000000
// CobjetText::m_flags' fields' places: its font (3 bits), its alignment (4)
// and its lines' (3)
#define COBJET_TEXT_FONT_SHIFT 8
#define COBJET_TEXT_ALIGN_SHIFT 11
#define COBJET_TEXT_LINES_SHIFT 15

struct CobjetText {
  // m_flags: its kind (KIND_*), bits 3-7 its screen (COBJET_TEXT_SCREEN_ANY:
  // any), 8-10 its font, 11-14 its alignment (Align), 15-17 its lines'
  // (Font::ALIGN_*), 19-21 a sprite's semi-transparency (its rate plus one; 0
  // opaque), FLAG_*, and from COBJET_TEXT_STYLE_SHIFT how it's drawn (STYLE_*)
  enum {
    KIND_SPRITE,
    KIND_LETTERS,
    KIND_LIST,
    FLAG_FROM_TEXTS = 0x40000, // its letters gTexts' text m_model
    FLAG_TYPED = 0x400000,     // letters typed into (Font::DrawEditing)
    FLAG_TYPING = 0x800000,    // being typed (the letter blinks)
    FLAG_RESOLVED = 0x20000000 // a sprite's texture resolved
                               // (CobjetList::ResolveTextures)
  };
  // How it's drawn (m_flags from COBJET_TEXT_STYLE_SHIFT)
  enum {
    STYLE_PLAIN,
    STYLE_SHADOWED, // letters: drawn again in black, down and right
    STYLE_PLAIN_2,  // letters: as STYLE_PLAIN
    STYLE_BOXED,    // a white frame round it
    STYLE_HIDDEN,   // letters: not drawn
    STYLE_BLINKING  // letters: shown one second in two
  };
  union {
    int m_flags; // KIND_*, FLAG_* and the fields above
    CobjetTextBits m_bits;
  };
  int m_colour; // 0x04: halved when drawn (its object's colour, if any, first)
  union {
    short m_model;         // a draw item's index; letters: their text's id in
                           // gTexts (or -1)
    int m_sprite;          // a sprite's texture: its chunk's hash, then (once
                           // found) the texture
    VrmTexture *m_texture; // the sprite's texture
    UiList *m_list;        // KIND_LIST's items
  };
  char *m_letters; // 0x0C
  u8 m_which;      // 0x10: the letter typed
  u8 m_lastWhich;  // the letter typed when last drawn (Font::DrawEditing's *b)
  u8 m_letter;     // 0x12: the letter chosen for it
  u8 m_typingFontMode; // the font mode while it's typed

  // Drawn at (x, y) when on screen, in the colour page (halved), as letters
  // (kind 1: plain, shadowed, boxed, blinking, or typed out) or as its item (a
  // sprite, framed for its kind 6, or a list of 2D items, ui.h's); its
  // alignment (UiList::Draw's) from its bits 11-14 (cobjettext.cpp)
  void DrawLetters(int colour, int x, int y);
  void DrawItem(int colour, int x, int y);
  int Align();
};

// A flat object (Cobjet2dVFonts' base, a name for it by Cobjet2dVFonts'): a
// name and flags as CNamed, its own root class (its vtable pointer at 0x08,
// after them). Its destructor clears its flags' low bits (the kind)
// Cobjet2d::m_flags: the low bits its destructor clears, then its position
// (bits 11-21 x, 22-31 y)
#define COBJET_2D_KIND_MASK 0x7FF
#define COBJET_2D_X_SHIFT 11
#define COBJET_2D_X_MASK 0x7FF
#define COBJET_2D_Y_SHIFT 22

class Cobjet2d : public CName {
public:
  // m_flags: the low bits as CNamed's (bit 0: flat), then its position
  int m_flags;

  virtual ~Cobjet2d() { m_flags &= ~COBJET_2D_KIND_MASK; }
};

// A flat object's vtable, as Cobjet's (cobjet.h): the word after its data
inline void *VtableOf(Cobjet2d *o) { return *(void **)(&o->m_flags + 1); }

// A flat text (0x14 bytes, its flags' bit 0: a level's 2D menus)
class Cobjet2dVFonts : public Cobjet2d {
public:
  int m_colour;       // 0x0C
  CobjetText *m_text; // 0x10

  Cobjet2dVFonts() {
    m_colour = 0;
    m_text = 0;
  }
  void Draw();
};

// A HUD object of a level (0x64 bytes): its fields past Cobjet unknown
class CobjetHud : public Cobjet {
public:
  u8 m_unread[0x10]; // 0x54: nothing reads or writes them
};

// A text in a menu scene (0x5C bytes, its flags' 0x40): its colour and what it
// draws
class CobjetVFonts : public Cobjet {
public:
  int m_colour;       // 0x54
  CobjetText *m_text; // 0x58

  CobjetVFonts() {
    m_colour = 0;
    m_text = 0;
  }
  ~CobjetVFonts() {}
};

#endif
