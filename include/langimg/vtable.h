#ifndef LANGIMG_VTABLE_H
#define LANGIMG_VTABLE_H

// A vtable as data, for a class that isn't real C++ yet: GCC 2's entries (the
// adjustment of this, an index, the function) after an empty one, written at
// the end of the file that defines it (docs/decomp.md, "Vtables"). The function is
// typed for the commonest call, on the object alone; a call with arguments casts it.
struct VtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

#define VT_NONE {0, 0, 0}
#define VT_FUNC(fn) {0, 0, (int (*)(void *))(fn)}

#endif
