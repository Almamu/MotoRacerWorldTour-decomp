/* The kernel's types and constants, as libapi's calls take them: the events'
 * descriptors, specs and modes, and a directory's entry (firstfile and
 * nextfile). Written from their use and the SDK's documentation:
 * lib/psyq/include/ holds no Sony header. */
#ifndef _KERNEL_H
#define _KERNEL_H

/* An event's descriptor: its class (hardware or software) and its cause */
#define DescHW 0xF0000000
#define DescSW 0xF4000000
#define HwCARD (DescHW | 0x11) /* the memory card's hardware */
#define SwCARD (DescSW | 0x01) /* the memory card's BIOS calls */

/* An event's spec: what happened */
#define EvSpIOE 0x0004    /* the I/O ended */
#define EvSpTIMOUT 0x0100 /* it timed out */
#define EvSpNEW 0x2000    /* a new card */
#define EvSpERROR 0x8000  /* an error */

/* An event's mode: its handler called from the interrupt, or only marked */
#define EvMdINTR 0x1000
#define EvMdNOINTR 0x2000

/* A file of a device's directory, as firstfile and nextfile fill it */
struct DIRENTRY {
  char name[20]; /* the file's name */
  long attr;
  long size; /* in bytes */
  struct DIRENTRY *next;
  long head;
  char system[4];
};

#endif
