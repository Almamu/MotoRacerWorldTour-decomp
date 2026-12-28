#include "common.h"
#include "match.h"
#include "psyq.h"
#include "sound.h"

/* Four colours that start the data of several files (a header's static table, unused;
 * docs/decomp.md, "Data"): this file's .data starts with them (0x800C48D0) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};

/* An emitter's frame: (re)starts its sound, places it, and returns 1
 * once it's done. The note's address for clearing its 0xC00 flags is an
 * integer sum, the index first: as a pointer sum the base comes first
 * and the result takes the base's register. */
int SndEmitterFrame(SndEmitter *e, int dt) {
    int done = 0;
    u32 flags = e->flags;
    int unkA = e->unk28;

    if ((flags & 0x1040) == 0x40) {
        e->unk0 = SndStart(e->unkE);
    }
    if ((flags & 0x400004) == 0x400004) {
        u32 h = e->unk0;

        if (!(flags & 2)) {
            if (!SndSlotOf(h)) {
                h = (u32)-1;
            }
            if (h == (u32)-1) {
                h = SndStart(e->unkE);
                if (h == (u32)-1) {
                    goto store;
                }
            }
            flags |= 0x100;
            unkA = gSndNotes[e->unkE].loop;
        store:
            e->unk0 = h;
        }
    }
    if (!(flags & 0x40) && (flags & 0x104) != 0x104) {
        goto tail;
    }
    if (flags & 0x10000) {
        gSndNotes[e->unkE].flags |= 0x400;
    }
    if (flags & 0x20000) {
        gSndNotes[e->unkE].flags |= 0x800;
        SndSetFixedVoice(e->link->unk0);
    }
    gSndReverbAll = (flags >> 19) & 1;
    gSndReverb = (flags >> 20) & 1;
    if (flags & 8) {
        if (!(flags & 0x1000)) {
            SndVector pos;
            SndVector dir;
            int pitch = e->unk24;
            int flag;
            int pan;

            SndEmitterPlace(e, &pos, &dir, dt);
            flag = 0;
            pitch = SndEmitterFacingVolume(e, &pos, &dir) * pitch >> 12;
            pan = e->unk16;
            gSndPanFixed = pan != 0x40;
            gSndPan = pan;
            if (flags & 0x8000) {
                int near = e->unk34;
                int far = e->unk38;

                gSndNearDist = near;
                gSndFarDist = far;
            }
            if (flags & 0x200000) {
                flag = 0x200;
            }
            SndPlay3D(e->unk0, e->unk1A, pitch, &e->listener->unk8, &pos, e->listener->angle, unkA,
                      flag);
            flags &= ~0x40;
            gSndNearDist = gSndBaseNearDist;
            gSndFarDist = gSndBaseFarDist;
            e->unk28 = -1;
            if (!(flags & 0x800)) {
                flags &= ~0x100;
            }
        }
        if (flags & 0x800) {
            CopyVector(&e->unk44, e->unk3C);
        }
    } else {
        SndPlay(e->unk0, e->unk1A, e->unk16, e->unk24, unkA);
        flags &= ~0x140;
        e->unk28 = -1;
    }
    flags |= 4;
    if (flags & 0x30000) {
        // The note's flags by its offset added to the base (index first, as the original adds them)
        u16 *nf = (u16 *)(e->unkE * sizeof(SndNote) + (int)gSndNotes + 4);
        u16 f = *nf;

        gSndFixedVoice = -1;
        *nf = f & ~0xC00;
    }
    e->unk1A += (e->unk14 - e->unk1A) / 2;
tail:
    if (SndIsPlaying(e->unk0) || (flags & 0x1000)) {
        flags |= 2;
    } else {
        flags &= ~2;
    }
    if (flags & 0x80) {
        flags |= 0x2000;
        SndStop(e->unk0);
        flags &= ~0x400080;
    }
    if (!(flags & 0x400002)) {
        flags &= ~0x2184;
        e->unk0 = -1;
        done = 1;
    }
    flags &= ~0x1000;
    e->flags = flags;
    return done;
}

void SndEmitterSetVolume(SndEmitter *e, int v) {
    if (e->flags & 0x4000) {
        v = v * e->unk1C >> 12;
    }
    e->unk14 = v;
    e->unk1A = v;
}

void SndEmitterSetParams(SndEmitter *e, SndParams *p) {
    int mask = p->mask;
    int flags = e->flags;

    if (mask & 1) {
        SndEmitterSetVolume(e, p->unk2);
    }
    if (mask & 2) {
        e->unk16 = p->unk4;
    }
    if (mask & 8) {
        e->unk24 = p->unkC;
    }
    if (mask & 4) {
        e->unk28 = p->unk8;
    }
    if (mask & 0x20) {
        flags |= 8;
        CopyVector(&e->unk50, &p->unk1C);
    }
    if (mask & 0x40) {
        flags |= 8;
        CopyVector(&e->unk5C, &p->unk28);
    }
    if (mask & 0x80) {
        e->unk34 = p->unk14;
        e->unk38 = p->unk18;
        flags |= 0x8008;
    }
    e->flags = flags | 0x100;
}

void SndWorldInit(SndWorld *w) {
    int i;

    SndWorldPreInit(w);
    w->on = 0;
    w->unk1C84 = 0;
    w->unk208 = 0;
    w->unk2 = 0;
    w->unk1CC8 = 0;
    w->unk1CF4 = 64;
    w->unk1CF8 = 0;
    for (i = 0; i < 2; i++) {
        SndListenerInit(&w->listeners[i]);
    }
    for (i = 0; i < 64; i++) {
        w->emitters[i].flags = 0;
    }
    w->nFree = 64;
    for (i = 0; i < 64; i++) {
        w->free[i] = 63 - i;
    }
}

/* Clears the note map. */
void SndWorldClearNotes(SndWorld *w) {
    u32 i;

    for (i = 0; i < 256; i++) {
        w->notes[i] = -1;
    }
}

/* Puts n notes in the map by name; returns how many were found. */
int SndWorldAddNotes(SndWorld *w, int n, NoteDef *defs) {
    int i;
    int found = 0;

    for (i = 0; i < n; i++) {
        if (SndWorldAddNote(w, &defs[i])) {
            found++;
        }
    }
    return found;
}

/* A note's index in the map by name, adding it in the last free place if
 * it isn't there; -1 if it's in no bank either. */
int SndWorldFindNote(SndWorld *w, const char *name) {
    int r = -1;
    int i;

    for (i = 0; (u32)i < 256; i++) {
        if (!stricmp(name, SndWorldNoteName(w, i))) {
            r = i;
            break;
        }
    }
    if (r == -1) {
        int n = SndWorldNoteNumber(w, name);

        if (n != r) {
            for (i = 255; i >= 0; i--) {
                if (w->notes[i] == -1) {
                    w->notes[i] = n;
                    r = i;
                    break;
                }
            }
        }
    }
    return r;
}

/* Once a frame: updates the listeners and the emitters in use (those
 * with 0x10000 first), and frees those that are done. One call for both
 * passes and the emitter's address taken once: the loop is then short
 * enough for done's address to be hoisted into a register, as the
 * original has it. */
void SndWorldFrame(SndWorld *w, int dt) {
    s8 done[64];
    int n;
    int i;
    int pass;
    int listeners = w->unk208;

    for (i = 0; i < listeners; i++) {
        SndListenerFrame(&w->listeners[i]);
    }
    for (i = 0; i < 64; i++) {
        (&w->emitters[i])->flags &= ~0x40000;
    }
    n = 0;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < 64; i++) {
            SndEmitter *e = &w->emitters[i];
            int flags = e->flags;

            if (flags & 1) {
                int r = 0;

                if (!pass ? flags & 0x10000 : !(flags & 0x10000)) {
                    r = SndEmitterFrame(e, dt);
                }
                if (r) {
                    done[n++] = i;
                }
            }
        }
    }
    for (i = 0; i < n; i++) {
        SndWorldGiveEmitter(w, done[i]);
    }
    SndVoicesUpdate();
    gSndReverb = 0;
}

/* Takes a free emitter; -1 when none is. */
int SndWorldTakeEmitter(SndWorld *w) {
    int i = -1;

    if (w->nFree) {
        i = w->free[--w->nFree];
        (&w->emitters[i])->flags = 1;
        w->unk1C84++;
    }
    return i;
}

/* Takes the emitter's address, then its field's through it (0x20C, then
 * 0x10). */
static inline void ClearEmitterFlags(SndEmitter *e, int bits) {
    e->flags &= ~bits;
}

/* Gives an emitter back. */
void SndWorldGiveEmitter(SndWorld *w, int i) {
    ClearEmitterFlags(&w->emitters[i], 1);
    w->free[w->nFree] = i;
    w->nFree++;
    w->unk1C84--;
}

/* Takes an emitter for the note at i of the map; returns its handle, or
 * -1. The serial number is stepped and masked in place (one register for
 * both; `serial = (serial + 1) & 0x3FFFF` is 20 off). */
u32 SndWorldNewEmitter(SndWorld *w, int i) {
    u32 h = (u32)-1;

    if (i != -1) {
        int k = SndWorldTakeEmitter(w);

        if (k != -1) {
            SndEmitter *e = &w->emitters[k];
            int serial = w->unk1CC8;
            int note = w->notes[i];
            int old;
            int flags;

            e->unk28 = 0;
            e->unkC = i;
            e->unk4 = serial;
            e->unkE = note;
            old = e->flags;
            if (gSndNotes[note].flags & 0x10) {
                flags = old | 0x400000;
            } else {
                flags = old;
            }
            h = k | (i << 6) | (serial << 14);
            serial++;
            serial &= 0x3FFFF;
            e->flags = flags;
            w->unk1CC8 = serial;
        }
    }
    return h;
}

/* The emitter a handle names (its index in the low 6 bits, then unkC and
 * the serial number); 0 if it's gone. */
SndEmitter *SndWorldEmitter(SndWorld *w, u32 handle) {
    SndEmitter *r = 0;

    if (handle != (u32)-1) {
        int i = handle & 0x3F;
        u8 id = handle >> 6;
        SndEmitter *e = &w->emitters[i];
        u32 serial = handle >> 14;

        if (id == e->unkC && serial == (u32)e->unk4) {
            r = e;
        }
    }
    return r;
}

/* Marks an emitter as changed (bits; 0x100 and more), and 0x100000 as
 * the world's unk3 says. */
static inline void Changed(SndWorld *w, SndEmitter *e, int bits) {
    int flags = e->flags;

    if (w->unk3) {
        flags |= 0x100000;
    } else {
        flags &= ~0x100000;
    }
    e->flags = flags | bits;
}

/* Sets an emitter's volume and unk24. */
void SndWorldSetVolumePitch(SndWorld *w, u32 handle, int vol, int x) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        SndEmitterSetVolume(e, vol);
        e->unk24 = x;
        Changed(w, e, 0x100);
    }
}

/* Sets an emitter's volume. */
void SndWorldSetVolume(SndWorld *w, u32 handle, int vol) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        SndEmitterSetVolume(e, vol);
        Changed(w, e, 0x100);
    }
}

void SndWorldSetPitch(SndWorld *w, u32 handle, int x) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        e->unk24 = x;
        Changed(w, e, 0x100);
    }
}

/* Sets where an emitter's loop starts (as SndWorldNoteLoop gives). */
void SndWorldSetLoop(SndWorld *w, u32 handle, int x) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        e->unk28 = x;
        Changed(w, e, 0x100);
    }
}

/* Sets an emitter's parameters (SndEmitterSetParams). */
void SndWorldSetParams(SndWorld *w, u32 handle, SndParams *p) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        SndEmitterSetParams(e, p);
        Changed(w, e, 0x100);
    }
}

/* Sets the place (a position and a direction, 0x1CDC and 0x1CE8) that
 * SndWorldSetupEmitter's flag 8 gives an emitter. */
void SndWorldSetPlace(SndWorld *w, SndVector *a, SndVector *b) {
    CopyVector(&w->unk1CDC, a);
    CopyVector(&w->unk1CE8, b);
}

/* Whether an emitter is playing: its flag 4, set once its sound has
 * started and cleared when the sound ends. */
int SndWorldIsPlaying(SndWorld *w, u32 handle) {
    int r = 0;
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        r = e->flags & 4;
    }
    return r;
}

/* Frees the emitters in use, except those marked to stay (2), which are
 * marked 0x80; returns how many were in use. */
int SndWorldFreeAll(SndWorld *w) {
    int n = 0;
    int i;

    for (i = 0; i < 64; i++) {
        int flags = w->emitters[i].flags;

        if (flags & 1) {
            if (flags & 2) {
                w->emitters[i].flags = flags | 0x80;
            } else {
                SndWorldGiveEmitter(w, i);
            }
            n++;
        }
    }
    return n;
}

/* Waits for the sounds to finish, updating them every frame. */
void SndWorldWait(SndWorld *w) {
    while (SndWorldFreeAll(w)) {
        VSync(0);
        SndWorldFrame(w, 20);
    }
}

/* Starts an emitter (SndWorldPlay) and pairs it with another. */
u32 SndWorldPlayPaired(SndWorld *w, int a, int b, u32 other) {
    u32 handle = SndWorldPlay(w, a, b);
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        SndEmitter *o = SndWorldEmitter(w, other);

        e->link = o;
        o->link = e;
    }
    return handle;
}

/* Sets up the SPU. */
void SndWorldInitSpu(SndWorld *w) {
    w->on = SndInit(0x1000, 0x12C000, 24);
}

/* Loads a sound bank, with a clear note map. */
int SndWorldLoadBank(SndWorld *w, const char *name) {
    int r = 0;

    SndWorldClearNotes(w);
    if (w->on) {
        r = SndLoadBank(name);
    }
    return r;
}

void SndWorldFreeBank(SndWorld *w) {
    if (w->on) {
        SndWorldWait(w);
        SndFreeBank();
    }
}

/* A note's number by name. */
short SndWorldNoteNumber(SndWorld *w, const char *name) {
    return SndDirFind(name);
}

/* Puts a note in the map by name. It has no return statement: callers use
 * what SndWorldNoteNumber left in $v0 (the note, or 0); returning the
 * note changes the code. An int, not the note's short (RETURN_V0). */
int SndWorldAddNote(SndWorld *w, NoteDef *def) {
    w->notes[def->index] = SndWorldNoteNumber(w, def->name);
    RETURN_V0();
}

void SndWorldQuit(SndWorld *w) {
    if (w->on) {
        SndFreeBank();
        SndQuit();
    }
}

/* SndWorldSetupEmitter on every emitter in use playing note id. */
void SndWorldSetupNote(SndWorld *w, int id, int flags) {
    SndEmitter *e = w->emitters;
    int i;

    for (i = 64; i != 0; i--) {
        if ((e->flags & 1) && e->unk1E == id) {
            SndWorldSetupEmitter(w, e, flags);
        }
        e++;
    }
}

/* Sets an emitter up from the world's defaults, a part for each flag. */
void SndWorldSetupEmitter(SndWorld *w, SndEmitter *e, int flags) {
    if (e) {
        int f;

        flags |= w->unk1CF8;
        f = e->flags;
        if (flags & 0x1000) {
            e->unk0 = -1;
        }
        if (flags & 0x100) {
            f |= 0x10000;
            e->link = 0;
        }
        if (flags & 0x200) {
            f |= 0x20000;
            e->link = 0;
        }
        if (flags & 4) {
            e->listener = w->unk1CD0;
            f |= 8;
        }
        if (flags & 8) {
            f |= 8;
            CopyVector(&e->unk50, &w->unk1CDC);
            CopyVector(&e->unk5C, &w->unk1CE8);
        }
        if (flags & 0x20) {
            e->unk3C = w->unk1CD4;
            e->unk40 = w->unk1CD8;
            f |= 0x408;
        }
        if (flags & 0x10) {
            f |= 0x1208;
            e->unk3C = w->unk1CD4;
        }
        if (flags & 0x40) {
            f |= 0x800;
        }
        if (flags & 0x80) {
            f |= 0x4000;
            e->unk1C = w->unk1CF6;
        }
        if (flags & 0x400) {
            f |= 0x80000;
        }
        if (flags & 0x800) {
            f |= 0x200000;
        }
        e->flags = f;
        if (flags & 1) {
            SndEmitterSetVolume(e, 0x7F);
            e->unk24 = 0x1000;
            e->unk16 = 0x40;
        }
        if (flags & 2) {
            e->unk16 = w->unk1CF4;
        }
        if (flags & 0x2000) {
            e->unk1E = w->unk1CFC;
        } else {
            e->unk1E = -1;
        }
    }
}

/* Plays the note at i of the map; returns the emitter's handle. */
u32 SndWorldPlay(SndWorld *w, int i, int flags) {
    u32 h = (u32)-1;

    if (i != -1 && w->notes[i] != -1) {
        flags |= 0x1001;
        h = SndWorldNewEmitter(w, i);
        SndWorldSetupEmitter(w, SndWorldEmitter(w, h), flags);
    }
    return h;
}

void SndWorldRestart(SndWorld *w, u32 handle) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        Changed(w, e, 0x140);
    }
}

/* Sets an emitter's flag 0x80. */
void SndWorldStop(SndWorld *w, u32 handle) {
    SndEmitter *e = SndWorldEmitter(w, handle);

    if (e) {
        e->flags |= 0x80;
    }
}

/* The name of the note in the map at i. */
const char *SndWorldNoteName(SndWorld *w, int i) {
    const char *r = 0;

    if (i != -1) {
        int n = w->notes[i];

        if (n != -1) {
            r = gSndNotes[n].name;
        }
        r = r ? r : "Unknow Id";
    }
    return r ? r : "Null Id";
}

/* A note's loop start, through a table of note numbers; 0 for none. */
u16 SndWorldNoteLoop(SndWorld *w, int i) {
    u16 r = 0;

    if (i != -1) {
        int n = w->notes[i];

        if (n != -1) {
            r = gSndNotes[n].loop;
        }
    }
    return r;
}

/* The length of the note at i of the map (SndNoteChainLength), 0 for none. */
u32 SndWorldNoteLength(SndWorld *w, int i) {
    u32 r = 0;

    if (i != -1) {
        int n = w->notes[i];

        if (n != -1) {
            r = SndNoteChainLength(n);
        }
    }
    return r;
}

/* A string nothing reads, the last of the file's data (0x800C48F4) */
char gSndNullHandleMessage[] = "Null handle";
