#ifndef LANGIMG_VTABLE_H
#define LANGIMG_VTABLE_H

// A vtable as data, for a class that isn't real C++ yet: GCC 2's entries (the
// adjustment of this, an index, the function) after an empty one, written at
// the end of the file that defines it (docs/data_map.md, "Vtables").
struct VtEntry {
    short m_delta;
    short m_index;
    void *m_func;
};

#define VT_NONE {0, 0, 0}
#define VT_FUNC(fn) {0, 0, (void *)(fn)}

#endif
