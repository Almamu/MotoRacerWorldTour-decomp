#include "common.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/archive.h"
#include "langimg/vrm.h"
#include "langimg/loading.h"
#include "langimg/gamestate.h"

/* func_800A22F8, a file of its own (-G8 between two -G0 files), and MemFill
 * (docs/source_files.md; docs/matching/issue-73-langimg-chunk72.md) */

void func_800A22F8(int a) {
    D_800C9F34 = a;
}

/* n bytes of d set to c, by words where it can. */
void MemFill(void *dst, u32 c, int n) {
    u8 *d = (u8 *)dst;
    int k;

    if (n >= 7) {
        c |= c << 8;
        c |= c << 16;
        k = 4 - ((u32)d & 3);
        n -= k;
        while (k) {
            *d++ = c;
            k--;
        }
        k = n >> 2;
        n &= 3;
        while (k) {
            *(u32 *)d = c;
            d += 4;
            k--;
        }
    }
    while (n) {
        *d++ = c;
        n--;
    }
}
