#include "common.h"
#include "sound.h"

#ifdef NON_MATCHING
/* Equivalent; the original walks the voices with three pointers
 * (&D[i].unk0, &D[i - 1].unkA, &D[i - 1].unk8) that serve both voices of
 * a pair, keeps D_800C9F70's address in a saved register for after the
 * loop, and allocates its registers otherwise */
/* Finds a voice (two neighbouring ones for a stereo note) for a note:
 * a free one, else the one with the lowest priority below level, taken
 * from its sound. Returns it (the higher of the two), or -1. */
int func_800121F4(u8 *note, int level) {
    int voice = -1;
    u16 flags = *(u16 *)(note + 4);
    int n;
    int lfo;
    int stereo;
    int i;
    u32 mask;
    int found;
    int best;
    int bestPri;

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
    i = D_800C4748;
    lfo = 0;
    stereo = (u16)(flags & 0x400);
    mask = 1 << i;
    if (stereo) {
        n = 2;
        lfo = 1;
        mask = 3 << i;
        i++;
    }
    found = -1;
    best = -1;
    bestPri = 0x40000000;
    for (; i < 24; i++) {
        int free = D_800C9F70[i].unk0 == 0;
        int pri = 0;

        if (!free) {
            pri = (D_800C9F70[i].unkA & 3) ? 0x40000000 : D_800C9F70[i].unk8;
        }
        if (stereo) {
            int free2 = D_800C9F70[i - 1].unk0 == 0;
            int pri2 = 0;

            free = free ? free2 != 0 : 0;
            if (!free2) {
                pri2 = (D_800C9F70[i - 1].unkA & 3) ? 0x40000000 : D_800C9F70[i - 1].unk8;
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
            if (VOICE(best)->unk0) {
                VOICE(best)->unk0 = 0;
                if (VOICE(best)->owner) {
                    VOICE(best)->owner->voice = found;
                    VOICE(best)->owner = 0;
                }
                if (VOICE(best)->unkA & 1) {
                    VOICE(best)->unkA &= ~1;
                    SpuSetPitchLFOVoice(0, 1 << best);
                }
            }
            found = best;
            if (stereo && VOICE(best - 1)->unk0) {
                VOICE(best - 1)->unk0 = 0;
                if (VOICE(best - 1)->owner) {
                    VOICE(best - 1)->owner->voice = -1;
                    VOICE(best - 1)->owner = 0;
                }
                if (VOICE(best - 1)->unkA & 1) {
                    VOICE(best - 1)->unkA &= ~1;
                    SpuSetPitchLFOVoice(0, 1 << (best - 1));
                }
                found = best;
            }
        }
        if (found == -1) {
            goto end;
        }
    }
    voice = found;
    D_800C9F48 |= mask;
    {
        Voice *v = VOICE(found);

        v->unkA |= lfo;
        do {
            v->unk0 = (int)note;
            v->unk4 = D_800C474C++;
            v--;
        } while (--n);
    }
end:
    return voice;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_00b", func_800121F4);
#endif

#ifdef NON_MATCHING
/* Equivalent. With split addresses (--cflags=-msplit-addresses) it gets
 * the original's frame, registers and la + addu for the voice's fields
 * (D_800C9F7C, the owner field, in $fp for both uses), as func_800128E8
 * needs them; the two volumes are still multiplied in the other order. */
/* Starts a voice for a note of the bank (sv->voice gets it, -1 when none
 * was free): its volume, pitch, reverb, sample and envelope. Returns 1
 * when it started one. */
s8 func_80012504(SlotVoice *sv, u8 *note, int pitch, int left, int right) {
    u8 *vab = D_800C4734;
    u8 *prog = vab + note[0] * 16;
    VagAtr *t = (VagAtr *)(vab + (note[0] * 0x200 + 0x820)) + note[2];
    int level = t->vol * prog[0x21] >> 7;
    SpuVoiceAttr attr;
    int r;
    int voice;
    int again;
    u16 flags;
    u32 addr;

    left = left * level >> 14;
    r = 0;
    voice = sv->voice;
    right = right * level >> 14;
    addr = ((u16 *)*(u8 **)(vab + 0x1C))[t->vag] << 3;
    attr.volume.left = left;
    attr.volume.right = right;
    level = (ABS(left) + ABS(right)) >> 1;
    again = sv->unk1;
    flags = *(u16 *)(note + 4);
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

        {
            SlotVoice **owner = &D_800C9F70[voice].owner;

            *owner = sv;
        }
        D_800C9F70[voice].unk8 = level;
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
        rev = D_800C9F70[voice].unkA;
        on = 0;
        bit = 1 << voice;
        if ((t->mode & 4) || (D_800C473D && ((flags & 4) || D_800C473E))) {
            on = 1;
            rev |= 4;
        } else {
            rev &= ~4;
        }
        D_800C9F70[voice].unkA = rev;
        SpuSetReverbVoice(on, bit);
        mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH;
        if (!again) {
            u16 start = *(u16 *)(note + 0xA);

            if (start != 0xFFFF) {
                if (flags & 0x10) {
                    mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_LSAX;
                    attr.loop_addr = (addr + *(u16 *)(note + 6)) << 4;
                }
                addr += start << 4;
            }
            attr.addr = addr;
            mask |= SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
            attr.adsr1 = t->adsr1;
            attr.adsr2 = t->adsr2;
            if (flags & 0x400) {
                SpuSetPitchLFOVoice(1, bit);
                sv[1].voice = voice - 1;
                {
                    SlotVoice **owner = &D_800C9F70[voice - 1].owner;

                    *owner = &sv[1];
                }
            }
        }
        attr.mask = mask;
        attr.voice = bit;
        SpuNSetVoiceAttr(voice, &attr);
        r = 1;
        if (!again) {
            SpuSetKey(1, bit);
        }
        D_800C9F54 &= ~bit;
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_00b", func_80012504);
#endif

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
int func_8001295C(u8 *note, int vol, int pitch, SlotVoice *sv) {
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
int func_80012A88(u8 *note, int vol, int pan, int c, SlotVoice *d) {
    int v = vol * D_800C4708;

    return func_80012504(d, note, c, v * D_800C46F4[127 - pan], v * D_800C46F4[pan]);
}

#ifdef NON_MATCHING
/* Equivalent; the original multiplies right's volume out before left's
 * (the scheduler interleaves them here; -fno-schedule-insns doesn't, but
 * changes six matched functions around this one) and shifts the scaled
 * volume out of another register (15 off aligned) */
/* Plays a note placed in 3D (place: func_8001280C's angle and distance):
 * the volume falls with the distance, the pan follows the angle. */
int func_80012AF0(u8 *note, int vol, int pitch, int *place, SlotVoice *sv) {
    u8 *pans = D_800C46F4;
    u32 v;
    int pan;

    vol *= func_800128E8(place[1]);
    v = (u32)vol >> 7;
    if (*(u16 *)(note + 4) & 0x200) {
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
        int right = pans[127 - pan] * v * D_800C4708;
        int left = pans[pan] * v * D_800C4708;

        return func_80012504(sv, note, pitch, left, right);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_00b", func_80012AF0);
#endif

/* Plays a sound's notes, placed at `at` as heard from `from`; returns
 * whether any voice started. */
int func_80012C18(u32 handle, int vol, int pitch, SndVector *from, SndVector *at, int angle,
                  int unkA, int flag) {
    int n = 0;
    SoundSlot *slot = func_80013348(handle);

    if (slot) {
        int place[2];
        u8 *note = D_800C4744;
        int i = slot->unk0;
        int again = slot->unk4 != 0;

        func_8001280C(from, at, angle, place);
        do {
            SlotVoice *sv;

            note += i * 44;
            sv = &slot->voices[n];
            sv[0].unk1 = again;
            sv[1].unk1 = again;
            *(short *)(note + 0xA) = unkA;
            *(u16 *)(note + 4) |= flag;
            n += func_80012AF0(note, vol, pitch, place, sv);
            *(u16 *)(note + 4) &= ~flag;
            i = note[3];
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
        u8 *note = D_800C4744;
        int again = slot->unk4 != 0;
        int i = slot->unk0;

        do {
            u8 end = 0xFF; /* in the loop: kept in a register */
            SlotVoice *sv;

            note += i * 44;
            sv = &slot->voices[n];
            sv[0].unk1 = again;
            sv[1].unk1 = again;
            *(short *)(note + 0xA) = unkA;
            if (*(u16 *)(note + 4) & 0x100) {
                if (!again) {
                    n += func_8001295C(note, vol, pitch, sv);
                }
            } else {
                n += func_80012A88(note, vol, pan, pitch, sv);
            }
            i = note[3];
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
    u8 *note = D_800C4744 + slot->unk0 * 44;
    int i;

    while (1) {
        u8 end = 0xFF; /* in the loop: kept in a register */

        for (i = 0; i < slot->unk4; i++) {
            func_80011924(slot->voices[i].voice);
        }
        if (!(*(u16 *)(note + 4) & 1)) {
            break;
        }
        if (note[3] == end) {
            break;
        }
        note += note[3] * 44;
    }
}
