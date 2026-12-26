#include "common.h"
#include "sound.h"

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
    u8 *p = D_800C4744;
    u32 longest = 0;
    u32 len;
    int next = first;

    do {
        p += next * 44;
        len = (u32)(*(u16 *)(p + 8) * 28000) / func_80011898(p);
        if (longest < len) {
            longest = len;
        }
        next = p[3];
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

#ifdef NON_MATCHING
/* Equivalent; the original loads the serial number (and the flags) before
 * the slot's first stores, where this build reads it after them (9 off
 * aligned). id is passed on: the original leaves $a0 as it is. */
/* Starts sound id in a free slot; returns its handle, or -1. */
int func_800133A0(int id) {
    int h = -1;
    SoundSlot *slot;

    if (id != -1) {
        h = func_80013108(id);
        if (h != -1) {
            slot = &D_800CA0F8[h];
            slot->unk0 = id;
            slot->unk4 = 0;
            h = (h & 0x1F) | ((id & 0x3FF) << 5) | (D_800C9F4C << 16);
            slot->unk2 = D_800C9F4C;
            D_800C9F4C = (D_800C9F4C + 1) & 0xFFFF;
            slot->unk6 |= 1;
        }
    }
    return h;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_00c", func_800133A0);
#endif
