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
struct CobjetText {
  union {
    // & 7: its kind (0 a sprite, 1 letters, 2 a list), bits 3-7 its screen
    // (0xF8 any), 8-10 its font, 11-14 its alignment, 0x40000 its text from
    // gTexts, 0x400000 typed into, 0x800000 being typed
    int m_flags;
    CobjetTextBits m_bits;
  };
  int m_colour; // 0x04: halved when drawn (its object's colour, if any, first)
  union {
    short m_model;         // a draw item's index; letters: their text's id in
                           // gTexts (or -1)
    int m_sprite;          // a sprite's texture: its chunk's hash, then (once
                           // found) the texture
    VrmTexture *m_texture; // the sprite's texture
    UiList *m_list;        // kind 2's items
  };
  char *m_letters; // 0x0C
  u8 m_which;      // 0x10: the letter typed
  u8 m_11;         // the letter drawn being typed (Font::DrawEditing's *b)
  u8 m_letter;     // 0x12: the letter chosen for it
  u8 m_13;         // the font mode while it's typed
};

// A flat object (Cobjet2dVFonts' base, a name for it by Cobjet2dVFonts'): a
// name and flags as CNamed, its own root class (its vtable pointer at 0x08,
// after them). Its destructor clears its flags' low bits (the kind)
class Cobjet2d : public CName {
public:
  int m_flags; // as CNamed's (bit 0: flat)

  virtual ~Cobjet2d() { m_flags &= ~0x7FF; }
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
  u8 m_54[0x10];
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
