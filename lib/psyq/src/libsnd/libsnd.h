#ifndef LIBSND_H
#define LIBSND_H

/* libsnd's interface as its modules (lib/psyq/src/libsnd/) use it: the VAB
 * bank's headers, the volume and the tick modes. Written here from the VAB
 * format and Sony's documented interface, in place of the SDK's LIBSND.H,
 * which psy-q-decomp's libsnd40.h includes (the SDK's headers aren't part of
 * this repository). */

#define SSPLAY_INFINITY 0
#define SS_NOTICK 0x1000
#define SS_NOTICK0 0
#define SS_TICK60 1
#define SS_TICK240 2
#define SS_TICK120 3
#define SS_TICK50 4
#define SS_TICKVSYNC 5
#define SS_TICKMODE_MAX 6
#define SSPLAY_PAUSE 0
#define SSPLAY_PLAY 1
#define SS_SOFF 0
#define SS_SON 1
#define SS_MIX 0
#define SS_REV 1
#define SS_SERIAL_A 0
#define SS_SERIAL_B 1
#define SS_MUTE_OFF 0
#define SS_MUTE_ON 1
#define SS_IMMEDIATE 0
#define SS_WAIT_COMPLETED 1

#define SS_SEQ_TABSIZ 172

/* A VAB bank's header: 'VABp', its version, id and size, its programs, tones
 * and VAGs, its volume and pan (32 bytes). */
typedef struct VabHdr {
    long form;
    long ver;
    long id;
    unsigned long fsize;
    unsigned short reserved0;
    unsigned short ps;
    unsigned short ts;
    unsigned short vs;
    unsigned char mvol;
    unsigned char pan;
    unsigned char attr1;
    unsigned char attr2;
    unsigned long reserved1;
} VabHdr;

/* A program: its tone count, volume, priority, mode and pan (16 bytes). */
typedef struct ProgAtr {
    unsigned char tones;
    unsigned char mvol;
    unsigned char prior;
    unsigned char mode;
    unsigned char mpan;
    char reserved0;
    short attr;
    unsigned long reserved1;
    unsigned short reserved2;
    unsigned short reserved3;
} ProgAtr;

/* A tone: priority, mode, volume and pan, its centre note and range, the
 * vibrato, portamento and pitch bend, its ADSR, program and VAG (32 bytes). */
typedef struct VagAtr {
    unsigned char prior;
    unsigned char mode;
    unsigned char vol;
    unsigned char pan;
    unsigned char center;
    unsigned char shift;
    unsigned char min;
    unsigned char max;
    unsigned char vibW;
    unsigned char vibT;
    unsigned char porW;
    unsigned char porT;
    unsigned char pbmin;
    unsigned char pbmax;
    unsigned char reserved1;
    unsigned char reserved2;
    unsigned short adsr1;
    unsigned short adsr2;
    short prog;
    short vag;
    short reserved[4];
} VagAtr;

typedef struct {
    unsigned short left;
    unsigned short right;
} SndVolume;

typedef void (*SsMarkCallbackProc)(short, short, short);

/* The sequencer's tick, SsSetTickMode's default callback. */
extern void SsSeqCalledTbyT(void);

#endif
