#include "common.h"
#include "sound.h"
#include "match.h"

/* The sound engine (docs/source_files.md, docs/libraries.md): GCC 2.91.66, -G1024, split
 * addresses, -fmove-all-movables; the old chunk_00, 00b (the notes) and 00c (the sound
 * slots), whose .sbss words interleave. */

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

/* A field of a note's tone in the VAB: tone note->tone of program note->prog
 * (the tones follow the header and the 128 programs, 16 to a program). */
u16 func_80011898(SndNote *note) {
    VagAtr *t = (VagAtr *)(D_800C4734 + (note->prog * 0x200 + 0x820));

    t += note->tone;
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
    dir->notes = (SndNote *)((u8 *)dir->notes + (u32)dir);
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
    gSndNotes = dir->notes;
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

/* A loop of gotos, which stmt.c doesn't roll: both bytes' tests at its
 * bottom and before it, as in the original. Each byte is loaded into a
 * variable of its own and copied to ca or cb, as the original's (t is
 * tested after the loop): ca is a u8, so its copy is a zero extension
 * GCSE's copy propagation leaves alone (combine makes it a plain move
 * afterwards); as an int the copies are propagated away. The top's load
 * and copy chained, the bottom's as two statements (chained there too, 14
 * aligned off). */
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
    // GCSE's PRE would compute cb's sign extension once, before ca's range test (in ca's
    // dead $a3; the original computes it in each arm of cb's, into $v0): the asm makes
    // cb a new value here, so it isn't anticipated there
    OPAQUE(cb);
    if (LOWER(ca) == LOWER(cb)) {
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

// The two tables declared small: each address is one la (with the tables as arrays, split
// addresses put the second one's lui in the branch's delay slot)
extern int D_800C4750s asm("D_800C4750");
extern int D_800C47D0s asm("D_800C47D0");
void func_800121C0(int mode) {
    D_800C46F8 = mode;
    if (mode == 0) {
        D_800C46F4 = (u8 *)&D_800C4750s;
    } else {
        D_800C46F4 = (u8 *)&D_800C47D0s;
    }
}

/* The old chunk_00b: the notes */

/* Finds a voice (two neighbouring ones for a stereo note) for a note:
 * a free one, else the one with the lowest priority below level, taken
 * from its sound. Returns it (the higher of the two), or -1. */
int func_800121F4(SndNote *note, int level) {
    int voice = -1;
    u16 flags = note->flags;
    int n;
    int lfo;
    int stereo;
    int i;
    int first;
    u32 mask;
    int found;
    int best;
    int bestPri;
    Voice *v;

    if (flags & 0x800) {
        voice = D_800C4724;
        if (voice != -1) {
            VOICE(voice)->unk0 = (int)note;
            VOICE(voice)->unk4 = D_800C474C++;
            VOICE(voice)->unkA |= 2;
        }
        goto end;
    }
    n = 1;
    first = D_800C4748;
    lfo = 0;
    stereo = (u16)(flags & 0x400);
    mask = 1 << first;
    if (stereo) {
        n = 2;
        lfo = 1;
        mask = 3 << first;
        first++;
    }
    found = -1;
    best = -1;
    bestPri = 0x40000000;
    v = &D_800C9F70[first];
    for (i = first; i < 24; v++, i++) {
        int free = v->unk0 == 0;
        u16 f = v->unkA;
        int pri = 0;

        if (!free) {
            pri = (f & 3) ? 0x40000000 : v->unk8;
        }
        if (stereo) {
            int free2 = v[-1].unk0 == 0;
            u16 f2 = v[-1].unkA;
            int pri2;

            free = free && free2;
            pri2 = 0;
            if (!free2) {
                pri2 = (f2 & 3) ? 0x40000000 : v[-1].unk8;
            }
            if (pri < pri2) {
                pri = pri2;
            }
        }
        if (free && !(D_800C9F48 & mask) && !(D_800C4738 & mask)) {
            found = i;
            break;
        }
        if (pri < bestPri) {
            bestPri = pri;
            best = i;
        }
        mask <<= 1;
    }
    if (found == -1) {
        if (bestPri < level) {
            v = &D_800C9F70[best];
            if (v->unk0) {
                v->unk0 = 0;
                if (v->owner) {
                    v->owner->voice = found;
                    v->owner = 0;
                }
                if (v->unkA & 1) {
                    v->unkA &= ~1;
                    SpuSetPitchLFOVoice(0, 1 << best);
                }
            }
            if (stereo && v[-1].unk0) {
                int prev = best - 1;

                VOICE(prev)->unk0 = 0;
                if (VOICE(prev)->owner) {
                    VOICE(prev)->owner->voice = -1;
                    VOICE(prev)->owner = 0;
                }
                if (VOICE(prev)->unkA & 1) {
                    VOICE(prev)->unkA &= ~1;
                    SpuSetPitchLFOVoice(0, 1 << prev);
                }
            }
            found = best;
        }
        if (found == -1) {
            goto end;
        }
    }
    voice = found;
    D_800C9F48 |= mask;
    v = &D_800C9F70[found];
    v->unkA |= lfo;
    do {
        v->unk0 = (int)note;
        v->unk4 = D_800C474C++;
        v--;
    } while (--n);
end:
    return voice;
}

/* Starts a voice for a note of the bank (sv->voice gets it, -1 when none
 * was free): its volume, pitch, reverb, sample and envelope. Returns 1
 * when it started one. The voice's entry through a pointer (vp) and sv[1]
 * through one (n), and r = 1 set after the key-on: r then outranks note for
 * $fp (note is spilled, as the original's), and the owner array's address
 * (D_800C9F70 + 12) and the voice's stay in registers. */
s8 func_80012504(SlotVoice *sv, SndNote *note, int pitch, int left, int right) {
    u8 *vab = D_800C4734;
    u8 *prog = (u8 *)(note->prog * 16 + (int)vab);
    VagAtr *t = (VagAtr *)(vab + (note->prog * 0x200 + 0x820)) + note->tone;
    int level = t->vol * prog[0x21] >> 7;
    SpuVoiceAttr attr;
    int r;
    int voice;
    int again;
    u16 flags;
    u32 addr;

    int l = left * level >> 14;
    r = 0;
    voice = sv->voice;
    int rt = right * level >> 14;
    addr = ((u16 *)*(u8 **)(vab + 0x1C))[t->vag] << 3;
    attr.volume.left = l;
    attr.volume.right = rt;
    level = (ABS(l) + ABS(rt)) >> 1;
    again = sv->unk1;
    flags = note->flags;
    if (!again) {
        voice = func_800121F4(note, level);
    }
    sv->voice = voice;
    if (voice == -1) {
        if (flags & 0x400) {
            sv[1].voice = voice;
        }
    } else {
        int bit;
        int p;
        int rev;
        int on;
        int shift;
        u32 mask;
        Voice *vp;

        D_800C9F70[voice].owner = sv;
        vp = &D_800C9F70[voice];
        vp->unk8 = level;
        shift = t->shift;
        if (pitch < 0) {
            p = -pitch;
        } else {
            p = pitch * t->unkC / 44100;
        }
        if (shift) {
            p = (shift + 30) * p >> 6;
        }
        attr.pitch = p;
        rev = vp->unkA;
        on = 0;
        bit = 1 << voice;
        if ((t->mode & 4) || (D_800C473D && ((flags & 4) || D_800C473E))) {
            on = 1;
            rev |= 4;
        } else {
            rev &= ~4;
        }
        vp->unkA = rev;
        SpuSetReverbVoice(on, bit);
        mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH;
        if (!again) {
            u16 start = (u16)note->start;

            if (start != 0xFFFF) {
                if (flags & 0x10) {
                    mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_LSAX;
                    attr.loop_addr = (addr + note->loop) << 4;
                }
                addr += start << 4;
            }
            attr.addr = addr;
            mask |= SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
            attr.adsr1 = t->adsr1;
            attr.adsr2 = t->adsr2;
            if (flags & 0x400) {
                SpuSetPitchLFOVoice(1, bit);
                SlotVoice *n = &sv[1];

                n->voice = voice - 1;
                D_800C9F70[voice - 1].owner = n;
            }
        }
        attr.mask = mask;
        attr.voice = bit;
        SpuNSetVoiceAttr(voice, &attr);
        if (!again) {
            SpuSetKey(1, bit);
        }
        r = 1;
        D_800C9F54 &= ~bit;
    }
    return r;
}

/* Where a sound at b is heard from a listener at a facing angle: out[1]
 * the distance, out[0] the angle to it on the ground (0 when it's nearly
 * overhead). */
void func_8001280C(SndVector *a, SndVector *b, int angle, int *out) {
    SndVector d;
    SndVector *p = &d; /* the original keeps &d in a register */
    int dx, dz;
    int len;

    p->vx = dx = b->vx - a->vx;
    p->vy = b->vy - a->vy;
    p->vz = dz = b->vz - a->vz;
    out[1] = VecLength(p);
    d.vy = 0;
    len = VecLength(p);
    if (len >= 0x334) {
        int x;

        len >>= 4;
        /* x first, then z; the angle's offset subtracted after the call */
        x = (dx << 8) / len;
        out[0] = -(angle + 0x400) + ratan2((dz << 8) / len, x);
    } else {
        out[0] = 0;
    }
}

/* The table's address formed whole (la) and v added: split addresses. */
/* The volume at a distance: full up to D_800C470C, none from D_800C4710. */
u8 func_800128E8(int dist) {
    int range = D_800C4710 - D_800C470C;
    int v = 0;

    if (range) {
        if (dist > D_800C470C) {
            v = (dist - D_800C470C) * 127 / range;
        }
        if (v < 0) {
            v = 0;
        }
        if (v >= 128) {
            v = 127;
        }
    }
    v = 127 - v;
    return D_800C4850[v];
}

/* Plays a note on two voices, panned left and right, the second a little
 * higher; returns the voices started. Only in stereo. */
int func_8001295C(SndNote *note, int vol, int pitch, SlotVoice *sv) {
    int r = 0;

    if (D_800C4700 == 1) {
        u8 *pan = D_800C46F4;
        int v = vol * D_800C4708 * D_800C4704 >> 7;

        r = func_80012504(sv, note, pitch, v * pan[127 - 87], v * pan[87]);
        r += (sv[1].voice =
                  func_80012504(&sv[1], note, pitch * 1050 / 1000, v * pan[127 - 17], v * pan[17]));
    }
    return r;
}

/* Plays with a volume and a pan (0 left, 127 right). */
int func_80012A88(SndNote *note, int vol, int pan, int c, SlotVoice *d) {
    int v = vol * D_800C4708;

    return func_80012504(d, note, c, v * D_800C46F4[127 - pan], v * D_800C46F4[pan]);
}

/* Plays a note placed in 3D (place: func_8001280C's angle and distance):
 * the volume falls with the distance, the pan follows the angle. The
 * scaled volume goes back into vol, and the master volume is read after
 * right's first product (else the scheduler interleaves the two). */
int func_80012AF0(SndNote *note, int vol, int pitch, int *place, SlotVoice *sv) {
    u8 *pans = D_800C46F4;
    int pan;

    vol = (u32)(vol * func_800128E8(place[1])) >> 7;
    if (note->flags & 0x200) {
        pan = 64;
    } else {
        pan = place[0] << 20 >> 20;
        if (pan > 0x400) {
            pan = 0x7FF - pan;
        } else if (pan < -0x400) {
            pan = -0x800 - pan;
        }
        pan = 64 - (pan >> 5);
    }
    if (D_800C471C) {
        pan = D_800C4720;
    }
    {
        int right = pans[127 - pan] * vol;
        int g = D_800C4708;
        int left;

        right *= g;
        left = pans[pan] * vol * g;
        return func_80012504(sv, note, pitch, left, right);
    }
}

/* Plays a sound's notes, placed at `at` as heard from `from`; returns
 * whether any voice started. */
int func_80012C18(u32 handle, int vol, int pitch, SndVector *from, SndVector *at, int angle,
                  int unkA, int flag) {
    int n = 0;
    SoundSlot *slot = func_80013348(handle);

    if (slot) {
        int place[2];
        SndNote *note = gSndNotes;
        int i = slot->unk0;
        int again = slot->unk4 != 0;

        func_8001280C(from, at, angle, place);
        do {
            SlotVoice *sv;

            note += i;
            sv = &slot->voices[n];
            sv[0].unk1 = again;
            sv[1].unk1 = again;
            note->start = unkA;
            note->flags |= flag;
            n += func_80012AF0(note, vol, pitch, place, sv);
            note->flags &= ~flag;
            i = note->next;
        } while (i != 0xFF);
        slot->unk4 = n;
    }
    return n != 0;
}

/* Plays a sound's notes: in stereo on two voices each where the note
 * asks for it, else panned; returns whether any voice started. */
/* Plays a sound's notes: in stereo on two voices each where the note
 * asks for it, else panned; returns whether any voice started. */
int func_80012D38(u32 handle, int vol, int pan, int pitch, int unkA) {
    int n = 0;
    SoundSlot *slot = func_80013348(handle);

    if (slot) {
        SndNote *note = gSndNotes;
        int again = slot->unk4 != 0;
        int i = slot->unk0;

        do {
            u8 end = 0xFF; /* in the loop: kept in a register */
            SlotVoice *sv;

            note += i;
            sv = &slot->voices[n];
            sv[0].unk1 = again;
            sv[1].unk1 = again;
            note->start = unkA;
            if (note->flags & 0x100) {
                if (!again) {
                    n += func_8001295C(note, vol, pitch, sv);
                }
            } else {
                n += func_80012A88(note, vol, pan, pitch, sv);
            }
            i = note->next;
            if (i == end) {
                break;
            }
        } while (1);
        slot->unk4 = n;
    }
    return n != 0;
}

/* Keys off the voices of a sound, and those of the notes chained after it
 * while they're marked to follow. */
void func_80012E58(SoundSlot *slot) {
    SndNote *note = gSndNotes + slot->unk0;
    int i;

    while (1) {
        u8 end = 0xFF; /* in the loop: kept in a register */

        for (i = 0; i < slot->unk4; i++) {
            func_80011924(slot->voices[i].voice);
        }
        if (!(note->flags & 1)) {
            break;
        }
        if (note->next == end) {
            break;
        }
        note += note->next;
    }
}

/* The old chunk_00c: the sound slots */

int func_80012F40(u32 handle) {
    int r = 0;
    SoundSlot *p = func_80013348(handle);

    if (p) {
        func_80012E58(p);
        r = 1;
    }
    return r;
}

/* Frees every sound slot. Each field's address is loaded on its own: the
 * library's arrays are small data to cc1 (-G1024, docs/libraries.md). */
int func_80012F7C(void) {
    int i;

    func_80011960();
    for (i = 0; i < 30; i++) {
        FreeSlot(&D_800CA0F8[i]);
    }
    return 1;
}

/* The longest of a chain of notes: each record gives the next one's
 * distance in records, 0xFF ends it. */
u32 func_80012FEC(int first) {
    SndNote *p = gSndNotes;
    u32 longest = 0;
    u32 len;
    int next = first;

    do {
        p += next;
        len = (u32)(p->length * 28000) / func_80011898(p);
        if (longest < len) {
            longest = len;
        }
        next = p->next;
    } while (next != 0xFF);
    return longest;
}

void func_80013098(u32 handle) {
    SoundSlot *p = func_80013348(handle);

    if (p) {
        D_800C4724 = p->voices[1].voice;
    }
}

int func_800130CC(u32 handle) {
    int r = 0;
    SoundSlot *p = func_80013348(handle);

    if (p) {
        r = p->unk4 != 0;
    }
    return r;
}

/* Frees the slots whose voices have all stopped (unless kept) and returns
 * the first free one, or -1. The slot is a pointer of its own, stepped
 * before the index: its fields' pointers are then stepped in the
 * original's order. */
int func_80013108(int unused) {
    int r = -1;
    int i;
    int j;
    int all;
    SoundSlot *slot;

    slot = D_800CA0F8;
    for (i = 0; i < 30; slot++, i++) {
        if (!(slot->unk6 & 1)) {
            SlotVoice *v = slot->voices;

            all = -1;
            for (j = 0; j < slot->unk4; j++, v++) {
                all &= v->voice;
            }
            if (all == -1) {
                FreeSlot(slot);
            }
            if (slot->unk0 == -1) {
                r = i;
                break;
            }
        }
    }
    return r;
}

/* Frees the voices that stopped (not in playing), and the sounds left
 * with none. As func_80013108, the slot is stepped before the index. */
void func_800131D0(int playing) {
    int i;
    SoundSlot *slot = D_800CA0F8;

    for (i = 0; i < 30; slot++, i++) {
        SlotVoice *sv = slot->voices;
        int all = -1;

        if (slot->unk4 != 0) {
            int j;

            for (j = 0; j < slot->unk4; sv++, j++) {
                int v = sv->voice;

                if (v != -1 && !((playing >> v) & 1)) {
                    VOICE(v)->unk0 = 0;
                    if (VOICE(v)->owner) {
                        VOICE(v)->owner->voice = -1;
                        VOICE(v)->owner = 0;
                    }
                    if (VOICE(v)->unkA & 1) {
                        VOICE(v)->unkA &= ~1;
                        SpuSetPitchLFOVoice(0, 1 << v);
                    }
                }
                all &= sv->voice;
            }
        }
        if (all == -1) {
            FreeSlot(slot);
        }
    }
}

/* The slot of a sound handle, or 0 if the sound is gone. */
SoundSlot *func_80013348(u32 handle) {
    SoundSlot *r = 0;
    SoundSlot *slot;

    if (handle != (u32)-1) {
        slot = &D_800CA0F8[handle & 0x1F];
        if (slot->unk2 == handle >> 16 && slot->unk0 != -1) {
            r = slot;
        }
    }
    return r;
}

/* Starts sound id in a free slot; returns its handle, or -1. id is passed
 * on: the original leaves $a0 as it is. */
int func_800133A0(int id) {
    int h = -1;
    SoundSlot *slot;

    if (id != -1) {
        h = func_80013108(id);
        if (h != -1) {
            slot = &D_800CA0F8[h];
            // A workaround: the slot's address through an asm, so alias.c doesn't
            // trace it to D_800CA0F8 in sched1 (its stores then conflict with no
            // load and go first, group D40)
            OPAQUE(slot);
            h &= 0x1F;
            h |= (id & 0x3FF) << 5;
            // Workarounds: the serial number's and the flags' loads pinned to the
            // original's $a2 and $v0; pinned sets aren't raised in sched1 and float
            // up to the first loop note's barrier, after h's low bits and before the
            // slot's stores; the second keeps those two stores before the rest
            // (group D40)
            do {
            } while (0);
            {
                register int s asm("$6") = D_800C9F4C;
                register int f asm("$2") = slot->unk6;

                slot->unk0 = id;
                slot->unk4 = 0;
                do {
                } while (0);
                h |= s << 16;
                slot->unk2 = s;
                s = (s + 1) & 0xFFFF;
                slot->unk6 = f | 1;
                D_800C9F4C = s;
            }
        }
    }
    return h;
}

/* The sound engine's .sbss (0x800C9F48): the old chunk_00's, 00b's and 00c's
 * words interleave, so they are one file's, defined here after its code (the
 * listener after it reads none of them), in sound.h's order (docs/data_map.md,
 * ".bss"). The voices and the slots are on 8: the word after D_800CA0F0 is the
 * slots' alignment. */
extern "C" {
int D_800C9F48, D_800C9F4C, D_800C9F50, D_800C9F54;
s8 D_800C9F58[24];
Voice D_800C9F70[24];
int D_800CA0F0;
SoundSlot D_800CA0F8[30];
}

/* The engine's globals, this file's .data (0x800C46F0, where $gp points): at
 * the end, after the functions that read them through sound.h's declarations.
 * D_800C4730 isn't read. */
Dir *D_800C46F0 = 0;
u8 *D_800C46F4 = 0;
int D_800C46F8 = 1;
int D_800C46FC = 0;
int D_800C4700 = 1;
int D_800C4704 = 0x7F;
int D_800C4708 = 0x7F;
int D_800C470C = 1;
int D_800C4710 = 1;
int D_800C4714 = 1;
int D_800C4718 = 1;
int D_800C471C = 0;
int D_800C4720 = 0x40;
int D_800C4724 = -1;
SndNote *D_800C4728 = 0;
Dir *D_800C472C = 0;
int D_800C4730 = 0;
u8 *D_800C4734 = 0;
int D_800C4738 = 0;
s8 D_800C473C = 0;
s8 D_800C473D = 0;
s8 D_800C473E = 0;
int D_800C4740 = 0;
SndNote *gSndNotes = 0;
int D_800C4748 = 24;
int D_800C474C = 0;
u8 D_800C4750[0x80] = {
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
};
u8 D_800C47D0[0x80] = {
    0x80, 0x7F, 0x7E, 0x7D, 0x7D, 0x7C, 0x7B, 0x7B, 0x7A, 0x79, 0x79, 0x78, 0x77, 0x77, 0x76, 0x76,
    0x75, 0x74, 0x74, 0x73, 0x72, 0x72, 0x71, 0x71, 0x70, 0x6F, 0x6F, 0x6E, 0x6E, 0x6D, 0x6C, 0x6C,
    0x6B, 0x6B, 0x6A, 0x69, 0x69, 0x68, 0x68, 0x67, 0x67, 0x66, 0x66, 0x65, 0x64, 0x64, 0x63, 0x63,
    0x62, 0x62, 0x61, 0x61, 0x60, 0x60, 0x5F, 0x5F, 0x5E, 0x5E, 0x5D, 0x5D, 0x5C, 0x5C, 0x5B, 0x5B,
    0x5A, 0x57, 0x54, 0x50, 0x4D, 0x4B, 0x48, 0x45, 0x42, 0x40, 0x3E, 0x3B, 0x39, 0x37, 0x35, 0x33,
    0x31, 0x2F, 0x2D, 0x2C, 0x2A, 0x28, 0x27, 0x26, 0x24, 0x23, 0x21, 0x20, 0x1F, 0x1E, 0x1D, 0x1C,
    0x1B, 0x1A, 0x19, 0x18, 0x17, 0x16, 0x15, 0x14, 0x13, 0x13, 0x12, 0x11, 0x11, 0x10, 0x0F, 0x0F,
    0x0E, 0x0E, 0x0D, 0x0D, 0x0C, 0x0C, 0x0B, 0x0B, 0x0A, 0x0A, 0x0A, 0x09, 0x09, 0x09, 0x08, 0x00,
};
u8 D_800C4850[0x80] = {
    0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x04,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x06, 0x07,
    0x07, 0x07, 0x08, 0x08, 0x08, 0x08, 0x09, 0x09, 0x09, 0x0A, 0x0A, 0x0B, 0x0B, 0x0B, 0x0C, 0x0C,
    0x0D, 0x0D, 0x0E, 0x0E, 0x0F, 0x0F, 0x10, 0x11, 0x11, 0x12, 0x13, 0x13, 0x14, 0x15, 0x15, 0x16,
    0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x28,
    0x29, 0x2B, 0x2D, 0x2E, 0x30, 0x32, 0x34, 0x35, 0x37, 0x3A, 0x3C, 0x3E, 0x40, 0x42, 0x45, 0x47,
    0x4A, 0x4D, 0x50, 0x53, 0x56, 0x59, 0x5C, 0x5F, 0x63, 0x67, 0x6A, 0x6E, 0x72, 0x77, 0x7B, 0x7F,
};
