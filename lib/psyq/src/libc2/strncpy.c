/* libc2 STRNCPY: strncpy. Written here from the SDK object's disassembly. */

#ifndef NULL
#define NULL 0
#endif

typedef unsigned char u_char;

char *strncpy(char *dst, char *src, int n) {
    char *ret;
    int i;

    if (dst == NULL) {
        return NULL;
    }
    if (src == NULL) {
        return NULL;
    }
    ret = dst;
    for (i = 0; i < n; i++) {
        if ((*dst++ = *src++) == 0) {
            while (++i < n) {
                *dst++ = 0;
            }
            return ret;
        }
    }
    return ret;
}
