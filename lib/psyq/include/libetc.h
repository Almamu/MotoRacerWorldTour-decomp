/* libetc: the vertical blank, the interrupts' callbacks and the video mode. */
#ifndef _LIBETC_H_
#define _LIBETC_H_

#ifdef __cplusplus
extern "C" {
#endif

int VSync(int mode);
int VSyncCallback(void (*f)(void));
void *InterruptCallback(int irq, void (*f)());
void ResetCallback(void);
void StopCallback(void);
int SetVideoMode(long mode);

#ifdef __cplusplus
}
#endif

#endif
