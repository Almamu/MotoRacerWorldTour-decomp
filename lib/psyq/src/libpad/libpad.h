/* libpad's port record (one per controller, 0xF0 bytes) and the functions its
 * modules share, as 4.3's and 4.4's objects use them (PADMAIN, PADCMD, PADIF,
 * PADPORTD, PADSEQD). The fields' names are this repository's. */

#ifndef LIBPAD_H
#define LIBPAD_H

#include <sys/types.h>

#ifndef NULL
#define NULL 0
#endif

/* The answer's buffer's pointer is volatile in PADCMD (4.3's loads it again
 * after each store), which defines LIBPAD_RX so, and not in the others. */
#ifndef LIBPAD_RX
#define LIBPAD_RX
#endif

typedef struct PadBlock {
    u_char len; /* the block's bytes */
    u_char unk1[3];
    u_char *data;
} PadBlock;

typedef struct PadPort {
    u_short *modes;                  /* 0x00: the modes' IDs */
    u_char *acts;                    /* 0x04: the actuators' info, 5 bytes each */
    PadBlock *blocks;                /* 0x08: the actuators' data blocks */
    struct PadPort *first;           /* 0x0C: the port's first record */
    struct PadPort *unk10;           /* 0x10 */
    void (*send)(struct PadPort *p); /* 0x14: the sequence's next command */
    int (*recv)(struct PadPort *p);  /* 0x18: its answer */
    u_char unk1C[4];                 /* 0x1C */
    u_char *align;                   /* 0x20: PadSetActAlign's data */
    u_char param;                    /* 0x24: a command's one byte */
    u_char unk25[3];                 /* 0x25 */
    u_char *act;                     /* 0x28: PadSetAct's data */
    u_char *data;                    /* 0x2C: the command's data */
    u_char *unk30;                   /* 0x30 */
    u_char actLen;                   /* 0x34 */
#if VERSION >= 44
    u_char unk35;   /* 0x35 */
    u_char len;     /* 0x36: the command's data's length */
    u_char cmd;     /* 0x37: the command */
    u_char prevCmd; /* 0x38: the last one sent */
#else
    u_char len;     /* 0x35: the command's data's length */
    u_char cmd;     /* 0x36: the command */
    u_char prevCmd; /* 0x37: the last one sent */
    u_char unk38;   /* 0x38 */
#endif
    u_char unk39;         /* 0x39 */
    u_char unk3A[2];      /* 0x3A */
    u_char *LIBPAD_RX rx; /* 0x3C: the answer's buffer */
    u_char *unk40;        /* 0x40 */
    u_char unk44;         /* 0x44 */
    u_char unk45;         /* 0x45 */
    u_char seq;           /* 0x46: the sequence's step */
    u_char count;         /* 0x47 */
    u_char count2;        /* 0x48 */
    u_char state;         /* 0x49 */
    u_char unk4A[2];      /* 0x4A */
    long unk4C;           /* 0x4C */
    u_char unk50;         /* 0x50 */
    u_char mode;          /* 0x51: PadSetMainMode's mode */
    u_char lock;          /* 0x52: and lock */
    u_char same;          /* 0x53: the mode's the current one */
    u_char unk54[3];      /* 0x54 */
    u_char actOn[6];      /* 0x57: the actuators the current allows */
    u_char alignBuf[6];   /* 0x5D */
    u_char buf[0x80];     /* 0x63: the modes', actuators' and blocks' info */
    u_char nModes;        /* 0xE3 */
    u_char curMode;       /* 0xE4 */
    u_char unkE5;         /* 0xE5 */
    u_short unkE6;        /* 0xE6 */
    u_char unkE8;         /* 0xE8 */
    u_char nActs;         /* 0xE9 */
    u_char nBlocks;       /* 0xEA */
    u_char unkEB;         /* 0xEB */
#if VERSION >= 44
    u_short size;  /* 0xEC: the blocks' bytes */
    u_short check; /* 0xEE: the last answer, to read each twice */
#else
    long size; /* 0xEC: the blocks' bytes */
#endif
} PadPort;

#endif
