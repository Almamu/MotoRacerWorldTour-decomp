/* libspu S_SCCM.OBJ (SpuSetCommonCDMix). psy-q-decomp has no file for it:
 * written here from the SDK object, as its s_sca.c sets the CD mix
 * (lib/psyq/LICENSES/psy-q-decomp.txt), with its libspu_i.h. */

#include "libspu_i.h"
int SpuCommonError;
void SpuSetCommonCDMix(long cd_mix) {
    u16 cnt;

    if (cd_mix == 0) {
        cnt = _spu_RXX->rxx.spucnt;
        cnt &= ~1;
        _spu_RXX->rxx.spucnt = cnt;
    } else {
        cnt = _spu_RXX->rxx.spucnt;
        cnt |= 1;
        _spu_RXX->rxx.spucnt = cnt;
    }
}
