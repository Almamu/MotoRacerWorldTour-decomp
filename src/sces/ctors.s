/* The constructor and destructor lists, at the start of .rodata (written
 * by hand, as the game's, src/langimg/ctors.s): psylink built them from the
 * files' static initializers and finalizers. __CTOR_LIST__ is chunk_01's
 * PictureBufStaticInit, which SNMAIN's __main calls (its count, 1, is a
 * number in its code), __DTOR_LIST__ its PictureBufStaticFini, which
 * nothing calls. No count word and no terminator. */

.include "macro.inc"

.section .rodata, "a"

dlabel __CTOR_LIST__
    .word PictureBufStaticInit
enddlabel __CTOR_LIST__

dlabel __DTOR_LIST__
    .word PictureBufStaticFini
enddlabel __DTOR_LIST__
