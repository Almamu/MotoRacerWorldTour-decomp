/* libcard: the memory cards' low-level calls (a card's slot by its channel:
 * 0x00, 0x10). */
#ifndef _LIBCARD_H_
#define _LIBCARD_H_

#ifdef __cplusplus
extern "C" {
#endif

/* The memory cards' driver started (val: also the pads' interrupts' sharing),
 * run and stopped, and the BIOS's "bu" device started */
void InitCARD(long val);
long StartCARD(void);
long StopCARD(void);
void _bu_init(void);

int _card_info(int chan);
int _card_clear(int chan);
int _card_load(int chan);
int _card_read(int chan, int block, unsigned char *buf);
int _card_chan(void);

#ifdef __cplusplus
}
#endif

#endif
