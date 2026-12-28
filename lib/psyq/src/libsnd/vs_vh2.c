/* libsnd VS_VH2.OBJ (4.3 on). The module that includes this sets VERSION (44).
 *
 * psy-q-decomp (https://github.com/sozud/psy-q-decomp) has no matching
 * file for it: written here from 4.4's object, as psy-q-decomp's
 * src/snd/vs_vh.c (whose SsVabOpenHeadSticky this follows, with the
 * SpuMalloc its 4.2 SsVabOpenHeadWithMode has; MIT licence,
 * lib/psyq/LICENSES/psy-q-decomp.txt). The allocator's name isn't in the
 * object. */

#include "libsnd_i.h"

short _SsVabOpenHeadWithMode(u_char *addr, short vabid, long (*alloc)(long, long, short),
                             long mode);
static long VsSpuMalloc(long size, long mode, short vabid);

short SsVabOpenHead(u_char *addr, short vabid) {
    return _SsVabOpenHeadWithMode(addr, vabid, VsSpuMalloc, 0);
}

static long VsSpuMalloc(long size, long mode, short vabid) {
    long spuAllocMem;

    spuAllocMem = SpuMalloc(size);
    if (spuAllocMem == -1) {
        _svm_vab_used[vabid] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }
    return spuAllocMem;
}
