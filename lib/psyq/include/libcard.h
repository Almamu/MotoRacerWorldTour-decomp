/* libcard: the memory cards' low-level calls (a card's slot by its channel:
 * 0x00, 0x10). */
#ifndef _LIBCARD_H_
#define _LIBCARD_H_

#ifdef __cplusplus
extern "C" {
#endif

int _card_info(int chan);
int _card_clear(int chan);
int _card_load(int chan);
int _card_read(int chan, int block, unsigned char *buf);
int _card_chan(void);

#ifdef __cplusplus
}
#endif

#endif
