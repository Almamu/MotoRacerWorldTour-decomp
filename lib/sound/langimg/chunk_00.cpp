#include "common.h"
#include "sound.h"

/* Sets the CD audio volume, each side from -128 to 127. */
void func_80011820(int unused, s8 left, s8 right) {
    SpuSetCommonCDVolume(left << 8, right << 8);
}

/* Waits, at most 300 frames, until func_80011BA4 says the voices are
 * quiet, then 30 more. */
void func_8001184C(void) {
    int unused[6]; /* the original's frame has 24 bytes of unused locals */
    int n = 300;

    /* Jumps into the loop: the first VSync comes before any test */
    goto body;
test:
    if (n == 0) {
        goto done;
    }
body:
    VSync(0);
    n--;
    if (func_80011BA4()) {
        goto test;
    }
done:
    VSync(30);
}

/* A field of a note's tone in the VAB: tone note[2] of program note[0]
 * (the tones follow the header and the 128 programs, 16 to a program). */
u16 func_80011898(u8 *note) {
    VagAtr *t = (VagAtr *)(D_800C4734 + (note[0] * 0x200 + 0x820));

    t += note[2];
    return t->unkC;
}

/* Clears the voices' bookkeeping, reserved voices left out of use. The
 * voice is a pointer stepped before the index (func_80013108): unk4 is then
 * reached through unkA's pointer. */
void func_800118C4(int reserved) {
    int i;
    Voice *v;

    D_800C9F54 = 0;
    D_800C9F48 = 0;
    D_800C4748 = 24 - reserved;
    v = D_800C9F70;
    for (i = 0; i < 24; v++, i++) {
        v->unk0 = 0;
        v->unk4 = 0;
        v->unkA = 0;
        v->owner = 0;
    }
}

/* Marks a voice to be keyed off; -1 is no voice. */
int func_80011924(int voice) {
    int r = 0;

    if (voice != -1) {
        D_800C9F54 |= 1 << voice;
        D_800C4738 &= ~(1 << voice);
        r = 1;
    }
    return r;
}

/* Stops every voice not reserved and forgets which sounds had them. */
int func_80011960(void) {
    int mask = 0;
    int i;

    for (i = D_800C4748; i < 24; i++) {
        int bit = 1 << i;
        s8 none = -1; /* set in the loop, so GCC hoists it before the addresses */

        VOICE(i)->unk0 = 0;
        mask |= bit;
        if (VOICE(i)->owner) {
            VOICE(i)->owner->voice = none;
            VOICE(i)->owner = 0;
        }
        if (VOICE(i)->unkA & 1) {
            VOICE(i)->unkA &= ~1;
            SpuSetPitchLFOVoice(0, bit);
        }
    }
    SpuSetKey(0, mask);
    SpuSetReverbVoice(0, mask);
    D_800C9F54 = 0;
    D_800C9F48 = 0;
    D_800C473C = 0;
    D_800C4738 = 0;
    return 1;
}

/* Once a frame: frees the voices that stopped by themselves, then keys
 * off the ones marked. */
void func_80011A68(void) {
    int i;

    for (i = D_800C4748; i < 24; i++) {
        s8 none = -1; /* set in the loop, so GCC hoists it before the addresses */
        int bit = 1;  /* likewise */

        if (!((D_800C9F48 >> i) & 1) && !((D_800C4738 >> i) & 1) && VOICE(i)->unk0) {
            VOICE(i)->unk0 = 0;
            if (VOICE(i)->owner) {
                VOICE(i)->owner->voice = none;
                VOICE(i)->owner = 0;
            }
            if (VOICE(i)->unkA & 1) {
                VOICE(i)->unkA &= ~1;
                SpuSetPitchLFOVoice(0, bit << i);
            }
        }
    }
    func_800131D0(D_800C9F48);
    func_80011BA4();
    if (D_800C9F54) {
        SpuSetKey(0, D_800C9F54);
        SpuSetReverbVoice(0, D_800C9F54);
        D_800C9F54 = 0;
    }
}

/* Reads every voice's key status: returns the voices playing (a bit
 * each), and marks the ones that have just been released to be keyed
 * off. */
int func_80011BA4(void) {
    s8 status[24];
    int mask;
    int count;
    int i;

    SpuGetAllKeysStatus((char *)status);
    mask = 0;
    count = 0;
    for (i = 0; i < 24; i++) {
        int s = status[i];
        int fresh = 0;

        if (s == 3) {
            fresh = D_800C9F58[i] == 0;
        }
        if ((u32)(s - 1) < 2 || fresh) {
            mask |= 1 << i;
            count++;
            if (fresh) {
                continue;
            }
        }
        if (s == 3) {
            D_800C9F54 |= 1 << i;
        }
        D_800C9F58[i] = s;
    }
    D_800C9F48 = mask;
    D_800CA0F0 = count;
    return mask;
}

/* Sets the SPU up: reverb off, full master and CD volume, the volume curve
 * (full up to nearDist, none from farDist) and the voices to leave alone. */
int func_80011C5C(int nearDist, int farDist, int reserved) {
    SpuInit();
    SpuSetReverb(0);
    SpuClearReverbWorkArea(7);
    SpuSetCommonMasterVolume(0x3FFF, 0x3FFF);
    SpuSetCommonCDMix(1);
    SpuSetCommonCDVolume(0x7FFF, 0x7FFF);
    D_800C473D = 0;
    D_800C473E = 0;
    D_800C4740 = 0;
    D_800C9F50 = reserved;
    D_800C46FC = 1;
    func_800121C0(1);
    D_800C470C = nearDist;
    D_800C4710 = farDist;
    D_800C4714 = nearDist;
    D_800C4718 = farDist;
    D_800C471C = 0;
    D_800C4720 = 0x40;
    func_80011D10();
    return 1;
}

/* Frees every sound slot and voice. */
void func_80011D10(void) {
    int i;

    for (i = 0; i < 30; i++) {
        D_800CA0F8[i].unk6 = 0;
        FreeSlot(&D_800CA0F8[i]);
    }
    func_800118C4(D_800C9F50);
    D_800C9F48 = 0;
    memset(D_800C9F58, 0, 24);
}

/* Turns the reverb on: type, and depth from -128 to 127. */
void func_80011DA8(int type, int depth) {
    SpuClearReverbWorkArea(type);
    SpuSetReverbModeType(type);
    SpuSetReverbModeDepth(depth << 8, depth << 8);
    SpuSetReverb(1);
    D_800C473D = 0;
    D_800C473E = 0;
    D_800C4740 = 0;
}

/* Shuts the SPU down. */
int func_80011E08(void) {
    func_80011F84();
    func_8001184C();
    SpuSetReverb(0);
    SpuQuit();
    D_800C46FC = 0;
    return 1;
}

/* Loads the sound bank: relocates its directory, numbers the VAB's
 * samples in SPU memory, sends them there and frees them. */
/* Loads the sound bank: relocates its directory, numbers the VAB's
 * samples in SPU memory, sends them there and frees them. */
int func_80011E44(const char *name) {
    Dir *dir = LoadFile(name, 0, 0);
    u8 *vab;
    u16 *p;
    int n;
    int addr;
    int size;
    int off;

    D_800C46FC |= (dir->flags & 0x80) ? 4 : 2;
    dir->notes += (u32)dir;
    dir->entries = (DirEntry *)((u8 *)dir->entries + (u32)dir);
    dir->names = (DirName *)((u8 *)dir->names + (u32)dir);
    dir->records += (u32)dir;
    dir->samples += (u32)dir;
    D_800C4734 = vab = dir->records;
    n = *(u16 *)(vab + 0x16);
    off = *(u16 *)(vab + 0x12) * 0x200 + 0x820;
    size = *(int *)(vab + 0xC) - off - 0x200;
    p = *(u16 **)(vab + 0x1C) = (u16 *)(vab + off);
    addr = 0x202;
    do {
        int len = *p;

        *p++ = addr;
        addr += len;
    } while (n-- != 0);
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(0x1010);
    SpuRead(dir->samples, size);
    SpuIsTransferCompleted(1);
    dir = func_800B5730(dir, dir->samples - (u8 *)dir);
    D_800C46F0 = dir;
    D_800C4744 = dir->notes;
    D_800C4728 = dir->notes;
    D_800C472C = dir;
    return 1;
}

int func_80011F84(void) {
    func_80012F7C();
    D_800C46FC &= ~6;
    if (D_800C46F0) {
        free(D_800C46F0);
        D_800C46F0 = 0;
    }
    return 1;
}

#ifdef NON_MATCHING
/* Equivalent. A loop of gotos, which stmt.c doesn't roll: both bytes'
 * tests at its bottom and before it, as in the original. Each byte is
 * loaded into a variable of its own and copied to ca or cb, as the
 * original's (t is tested after the loop): ca is a u8, so its copy is a
 * zero extension GCSE's copy propagation leaves alone (combine makes it a
 * plain move afterwards); as an int the copies are propagated away. The
 * top's load and copy chained, the bottom's as two statements (chained
 * there too: 14). 4
 * aligned (group D27, 14 before): the original compares LOWER(ca) first;
 * written so, cb's sign extension is computed once before its range test
 * (a global pseudo, in ca's dead $a3), so the comparison is written the
 * other way round, which computes cb's first (the registers of the two
 * sll/addiu pairs swapped). docs/matching/issue-1-langimg-sound.md. */
/* Compares a name with a directory entry's, ignoring case: 0 if equal.
 * The byte is range-checked unsigned, then compared sign-extended. */
#define LOWER(c) ((u32)((c) - 'A') < 26 ? (s8)(c) + 0x20 : (s8)(c))
int func_80011FCC(const char *name, DirEntry *entry) {
    const u8 *a = (const u8 *)name;
    const s8 *b = (const s8 *)entry->name;
    int r = 1;
    int t;
    u8 ca;
    int cb;
    int c;

    t = ca = *a;
    if (t == 0) {
        goto done;
    }
    cb = *(const u8 *)b;
    if (*b == 0) {
        goto done;
    }
loop:
    if (LOWER(cb) == LOWER(ca)) {
        a++;
        b++;
        t = *a;
        ca = t;
        if (t != 0) {
            c = *(const u8 *)b;
            cb = c;
            if (c != 0) {
                goto loop;
            }
        }
    }
done:
    if (t == 0 && *b == 0) {
        r = 0;
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_00", func_80011FCC);
#endif

/* The value of the directory entry called name, or -1. */
int func_80012080(const char *name) {
    u32 i;

    for (i = 0; i < D_800C472C->count; i++) {
        if (func_80011FCC(name, &D_800C472C->entries[i]) == 0) {
            return D_800C472C->entries[i].value;
        }
    }
    return -1;
}

/* Sets byte 1 of the record of every bank entry whose 4-letter name is
 * name's (upper-cased). */
void func_80012120(const char *name, int value) {
    char key[5];
    DirName *names = D_800C472C->names;
    int n = D_800C472C->nNames;
    DirRecord *rec = (DirRecord *)(D_800C472C->records + 0x20);
    int i;
    int k;

    key[4] = 0;
    strncpy(key, name, 4);
    strlwr(key);
    k = *(int *)key;
    for (i = 0; i < n; i++) {
        if (k == names->name) {
            rec->unk1 = value;
        }
        names++;
        rec++;
    }
}

void func_800121C0(int mode) {
    D_800C46F8 = mode;
    if (mode == 0) {
        D_800C46F4 = D_800C4750;
    } else {
        D_800C46F4 = D_800C47D0;
    }
}
