#ifndef LANGIMG_SDF_H
#define LANGIMG_SDF_H

// The SDF and DXR loaders (chunk_74; docs/formats/sdf.md, dxr.md). An SDF0
// file is a memory image of C++ objects: Sdf::Load relocates its pointers,
// sets each object's vtable from the caller's classes (by name), and gives
// out its exports and roots. A DXR is a code module Dxr::Run relocates and
// runs. Both are read with Archive::LoadFile (archive.h).

#include "common.h"

// A class an SDF's objects can be: its name and its vtable (0x24 bytes)
struct SdfClass {
  // A name's size: the classes' and the SDF's strings
  enum { NAME_LENGTH = 0x20 };
  char m_name[NAME_LENGTH];
  int m_vtable;
};

// Where an SDF's export goes: its address and its value
struct SdfExport {
  u8 **m_ptr;
  int *m_size;
};

// The SDF loader
class Sdf {
public:
  enum {
    MAGIC_LENGTH = 4, // "SDF0"
    HEADER_WORDS = 2  // the magic, then the code's size
  };

  // Each offset's word in base gets base added
  static int Relocate(u8 *base, int *offsets, int count);
  // name loaded and linked, its rootCount roots to *out[i]; 0 when any of it
  // fails (the last argument is unused)
  static int Load(const char *name, void **out, int rootCount,
                  SdfClass *classes, int classCount, SdfExport *exports,
                  int unused);
};

// The DXR loader
class Dxr {
public:
  // A DXR's relocations: each entry an offset (a word's, its low bits the
  // kind), RELOC_END at the end
  enum {
    RELOC_WORD,      // a word: base added
    RELOC_HI16,      // a hi16: the next entry the address's low half (its lo16)
    RELOC_LO16,      // a lo16: base added
    RELOC_JUMP,      // a jump's target: base's word index added
    RELOC_KINDS = 3, // the kind's bits
    RELOC_END = -1
  };

  // A DXR's code relocated
  static void Relocate(u8 *base, u32 *r);
  // A DXR loaded, relocated and run, then the system set up again
  static void Run(const char *name);
};

#endif
