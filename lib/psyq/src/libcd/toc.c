/* libcd TOC.OBJ (4.3): CdGetToc, CdGetToc2. The build sets VERSION
 * (43).
 *
 * psy-q-decomp (https://github.com/sozud/psy-q-decomp) has no matching
 * file for it: written here from 4.3's object, in the style of
 * psy-q-decomp's src/cd files (MIT licence, lib/psyq/LICENSES/psy-q-decomp.txt). */

#include <libcd.h>
#include <stdio.h>

#define CdlGetTN 0x13
#define CdlGetTD 0x14

#define btoi(b) ((b) / 16 * 10 + (b) % 16)
#define itob(i) ((i) / 10 * 16 + (i) % 10)

int printf(const char *, ...);
void *CdSyncCallback(void (*)());

extern int CD_debug;

int CdGetToc2(int sess, CdlLOC *loc);

int CdGetToc(CdlLOC *loc) {
    return CdGetToc2(1, loc);
}

int CdGetToc2(int sess, CdlLOC *loc) {
    u_char param[8];
    u_char result[8];
    void *old;
    int first;
    int last;
    int i;
    int n;

    param[0] = 1;
    old = CdSyncCallback(0);
    if (CdControlB(CdlGetTN, 0, result) == 0) {
        goto error;
    }
    first = btoi(result[1]);
    last = btoi(result[2]);
    if (CD_debug > 1) {
        printf("track=%d,%d\n", first, last);
    }
    param[0] = 0;
    if (CdControlB(CdlGetTD, param, result) == 0) {
        goto error;
    }
    loc[0].minute = result[1];
    loc[0].second = result[2];
    loc[0].sector = 0;
    for (i = 1; first <= last; i++, first++) {
        param[0] = itob(first);
        if (CdControlB(CdlGetTD, param, result) == 0) {
            goto error;
        }
        loc[i].minute = result[1];
        loc[i].second = result[2];
        loc[i].sector = 0;
    }
    n = i - 1;
    if (CD_debug > 1) {
        for (i = 0; i <= n; i++) {
            /* first, free again, holds the minute: so its register is
             * the one Sony's object has. */
            first = loc[i].minute;
            printf("CdGetToc2: %02x:%02x:00\n", first, loc[i].second);
        }
    }
    CdSyncCallback(old);
    return n;

error:
    if (CD_debug) {
        printf("CdGetToc2: error\n");
    }
    CdSyncCallback(old);
    return 0;
}
