/* libpress: the MDEC, decoding a movie's or a picture's frames. */
#ifndef _LIBPRESS_H_
#define _LIBPRESS_H_

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

int DecDCToutCallback(void (*func)(void));
void DecDCTout(u_long *buf, int size);
void DecDCTReset(int mode);
int DecDCTBufSize(u_long *bs);
void DecDCTin(u_long *buf, int mode);
int DecDCToutSync(int mode);

#ifdef __cplusplus
}
#endif

#endif
