#ifndef COBJETTEXT_H
#define COBJETTEXT_H

// The class table's texts and HUD objects (cobjet.h includes this): their
// vtables and destructors are still data and plain functions in each file
// that makes them (modulemenu.cpp's and raceslots.cpp's copies, by their
// symbols), so this keeps GCC from writing its own there.
#pragma interface

// What a text object draws (CobjetVFonts::m_text, Cobjet2dVFonts::m_text): a
// model, a sprite or letters, and the letter typed in
struct CobjetTextBits {
  unsigned m_lo : 25;
  unsigned m_page : 4; // the colour page
  unsigned m_hi : 3;
};
struct CobjetText {
  union {
    int m_flags; // & 7: its kind (1 letters), 0x400000 typed into, 0x800000
                 // being typed
    CobjetTextBits m_bits;
  };
  u8 m_04[4];
  union {
    short m_model; // a draw item's index
    int m_sprite;  // a sprite's texture
  };
  char *m_letters; // 0x0C
  u8 m_which;      // 0x10: the letter typed
  u8 m_11;         // only written, never read
  u8 m_letter;     // 0x12
  u8 m_13;         // only written, never read
};

// A text in a menu scene (0x5C bytes, its flags' 0x40): its colour and what it
// draws
class CobjetVFonts : public Cobjet {
public:
  int m_colour;       // 0x54
  CobjetText *m_text; // 0x58
};

// A HUD object of a level (0x64 bytes): its fields past Cobjet unknown
class CobjetHud : public Cobjet {
public:
  u8 m_54[0x10];
};

// A flat text (0x14 bytes, its flags' bit 0: a level's 2D menus): not a Cobjet
// past its name and flags. Its vtable pointer is at 0x08, before its own fields
// (so it comes from a base class of its own, not modelled here)
class Cobjet2dVFonts : public CNamed {
public:
  void *m_vtable;     // 0x08
  int m_colour;       // 0x0C
  CobjetText *m_text; // 0x10

  void Draw();
};

#endif
