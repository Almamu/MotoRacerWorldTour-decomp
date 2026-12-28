/* libspu S_SCMV.OBJ (SpuSetCommonMasterVolume). psy-q-decomp has no file for
 * it: written here from the SDK object, in the style of its s_sccv.c and
 * s_scmva.c (lib/psyq/LICENSES/psy-q-decomp.txt), with their libspu_i.h. */

#include "libspu_i.h"
int SpuCommonError;
void SpuSetCommonMasterVolume(s16 mvol_left, s16 mvol_right) {
    _spu_RXX->rxx.main_vol.left = mvol_left & 0x7FFF;
    _spu_RXX->rxx.main_vol.right = mvol_right & 0x7FFF;
}
