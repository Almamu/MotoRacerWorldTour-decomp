#include "common.h"

#include "libsnd/cres.c"

#include "libsnd/pause.c"

#include "libsnd/play.c"

#include "libsnd/midiread.c"

#include "libsnd/miditime.c"

#include "libsnd/next.c"

#include "libsnd/replay.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_07", _SsSndStop);

#include "libsnd/sssv.c"

#include "libsnd/sstable.c"

#include "libsnd/sstick.c"

#include "libsnd/tempo.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_07", SsUtKeyOn);

#include "libsnd/ut_rdep.c"

#include "libspu/s_srmp.c"
