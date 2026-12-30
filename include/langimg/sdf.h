#ifndef LANGIMG_SDF_H
#define LANGIMG_SDF_H

// The SDF and DXR loaders (chunk_74; docs/formats/sdf.md, dxr.md). An SDF0
// file is a memory image of C++ objects: SdfLoad relocates its pointers,
// sets each object's vtable from the caller's classes (by name), and gives
// out its exports and roots. A DXR is a code module DxrRun relocates and
// runs. Both are read with LoadFile (archive.h).

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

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

// Each offset's word in base gets base added
int SdfRelocate(u8 *base, int *offs, int n);
// name loaded and linked, its n roots to *out[i]; 0 when any of it fails
// (the last argument is unused)
int SdfLoad(char *name, void **out, int n, SdfClass *classes, int nclasses,
            SdfExport *exps, int unused);
// A DXR's relocations: each entry an offset (a word's, its low bits the
// kind), DXR_RELOC_END at the end
enum {
  DXR_RELOC_WORD, // a word: base added
  DXR_RELOC_HI16, // a hi16: the next entry the address's low half (its lo16)
  DXR_RELOC_LO16, // a lo16: base added
  DXR_RELOC_JUMP, // a jump's target: base's word index added
  DXR_RELOC_KINDS = 3, // the kind's bits
  DXR_RELOC_END = -1
};
// A DXR's code relocated
void DxrRelocate(u8 *base, u32 *r);
// A DXR loaded, relocated and run, then the system set up again
void DxrRun(char *name);

#ifdef __cplusplus
}
#endif

#endif
