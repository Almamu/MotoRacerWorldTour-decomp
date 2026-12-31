# Matching decompilation build (see docs/decomp.md).
#
#   make setup    fetch the compilers (GCC 2.95.2 and 2.91.66 for the PlayStation, and the
#                 GNU toolchain of Sony's libraries) and maspsx
#   make          build and compare against the originals
#   make objects  just compile src/ and lib/ (no linking)
#   make shift    link again with padding early in .text, .data and .bss and
#                 report every address that didn't move (tools/shift_test.py)
#   make debug    the same build with line numbers in the ELFs (-g; the
#                 executables are the same bytes)
#   make check    the formatting (tools/format.py --check), then a build from
#                 clean (its warnings are errors) and the comparison
#   make disc     build the disc image with the executables built here, the rest
#                 from your copy of the game (DISC=, default iso/), and compare
#                 it (docs/disc.md, "Building the disc")

.DEFAULT_GOAL := compare

# A failing stage of a compile pipeline fails the rule (bash from PATH:
# there's no /bin/bash on NixOS), and a rule that fails deletes its target:
# as writes the object from whatever cc1 got out before the error, which
# would otherwise be newer than the source and pass as up to date.
SHELL := bash
.SHELLFLAGS := -o pipefail -c
.DELETE_ON_ERROR:

#### Tools ####

# The binutils prefix: Nix's, or Debian/Ubuntu's (binutils-mipsel-linux-gnu).
CROSS    ?= $(shell command -v mipsel-unknown-linux-gnu-as >/dev/null && echo mipsel-unknown-linux-gnu- || echo mipsel-linux-gnu-)
AS       := $(CROSS)as
LD       := $(CROSS)ld
OBJCOPY  := $(CROSS)objcopy
NM       := $(CROSS)nm
PYTHON   := python3
MASPSX   := $(PYTHON) tools/maspsx_plus.py

# Both executables were built with GCC 2.91.66 (egcs 1.1.2), PlayStation
# builds (docs/decomp.md).
langimg_GCC := 2.91.66-psx
sces_GCC    := 2.91.66-psx
gcc_dir      = tools/gcc-$(1)

# Small data in $gp-relative sections: up to 8 bytes in the game, none in
# the boot executable (it never uses $gp).
langimg_G   := 8
sces_G      := 0

# maspsx's flags for every object of a target compiled with it, after the
# object's own (tools/maspsx_plus.py; docs/decomp.md, "Linking"). The game:
# each file's data in the small data (.sdata), but the CD audio's and the
# -G0 files', which come before it (.data), and their uninitialized globals
# .bss.
langimg_MASPSXFLAGS := --data-as-sdata
build/langimg/src/langimg/cdaudio.o: langimg_MASPSXFLAGS := --space-to-bss
# The game's -G0 files (no $gp in their code: the rumble's, the frame's, the
# game state's, the CD reader's, the memory card's, the timer's): their data
# .data, in link order before the libraries', their uninitialized globals
# .bss (docs/data_map.md, ".bss").
langimg_G0_FILES := rumble display lzss gamestate archive memcard_sjis memcard memcard_requests timer strutil
$(foreach c,$(langimg_G0_FILES),build/langimg/src/langimg/$(c).o): langimg_MASPSXFLAGS := --space-to-bss
$(foreach c,$(langimg_G0_FILES),$(eval langimg.$(c)_G := 0))

# Per-target compiler flags (after -O2 and -G). The game's code was built with
# one command line (docs/source_files.md, "One command line"): GCC's default
# split addresses, every loop invariant hoisted, string literals in the file's
# data; its -G0 files with another, without -fwritable-strings. The few files
# built otherwise are listed below. The boot executable's compiler had signed
# plain char (the MIPS default); decompals' builds default to unsigned.
langimg_CFLAGS    := -fmove-all-movables -fwritable-strings
langimg_G0_CFLAGS := -fmove-all-movables
$(foreach c,$(langimg_G0_FILES),$(eval langimg.$(c)_CFLAGS := $(langimg_G0_CFLAGS)))
sces_CFLAGS       := -fsigned-char
# The original wasn't built with -Wall -Werror: its empty functions declared
# int (the game's printf, the boot executable's CdAudio::ReadToc and Cd::ReadVolume)
# have no return statement, and their callers read whatever $v0 holds. Their
# files without -Wreturn-type (as the sound engine's sndlistener, below).
langimg.strutil_CFLAGS := $(langimg_G0_CFLAGS) -Wno-return-type
sces.system_CFLAGS := $(sces_CFLAGS) -Wno-return-type
# maspsx for the game's code: divisions without ASPSX's checks, and the
# externs each file reaches through $gp (langimg.<chunk>_SMALL, below). A
# file's commons are in psylink's order of their names (maspsx_plus.py,
# "Commons").
build/langimg/src/%.o: OBJ_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=$(langimg.$(notdir $*)_SMALL)

# The game's sound engine (sndengine, sndlistener, sndworld): the game's
# flags, divisions without checks, and its arrays small data to cc1 (-G1024
# there; maspsx keeps -G8, -G0 for the handles' file, sndworld): an la then
# costs what an addiu does, so CSE leaves each field's address its own la
# (docs/source_files.md, "The sound engine").
SOUND_CFLAGS := $(langimg_CFLAGS) -G1024
SOUND_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks
langimg.sndengine_CFLAGS := $(SOUND_CFLAGS)
langimg.sndengine_MASPSXFLAGS = $(SOUND_MASPSXFLAGS)
# SndEmitterFacingVolume has no return statement (its callers read the volume
# it leaves in $v0), and returning anything gives the computation other
# registers: its file is built without -Wreturn-type.
langimg.sndlistener_CFLAGS := $(SOUND_CFLAGS) -Wno-return-type
langimg.sndlistener_MASPSXFLAGS = $(SOUND_MASPSXFLAGS)
# SndWorldAddNote has none either (its callers read the note SndWorldNoteNumber
# left in $v0).
langimg.sndworld_CFLAGS := $(SOUND_CFLAGS) -Wno-return-type
langimg.sndworld_MASPSXFLAGS = $(SOUND_MASPSXFLAGS)
langimg.sndworld_G := 0
# The game's CD audio (cdaudio): GCC 2.91.66, split addresses, no $gp, its
# divisions with ASPSX's checks (docs/source_files.md, "The CD audio").
langimg.cdaudio_CFLAGS :=
langimg.cdaudio_G := 0
langimg.cdaudio_MASPSXFLAGS = $(MASPSXFLAGS)

# The warnings every C and C++ file is built with, by every compiler here
# (GCC 2.91.66, 2.95.2 and 2.8.1, Sony's cygnus-2.7.2 cc1s): -Wall, which
# changes no code, but -Wuninitialized. These compilers' check doesn't follow
# conditions: a variable set and read under the same test (`if (f) x = ...;
# ... if (f) use(x);`) is flagged, and with no #pragma to silence one site
# (GCC 4.2 has the first), the only fix is an initialiser, which the
# original's code doesn't have. Warnings are errors: the build has none, and
# a site that can only warn is silenced on its own, with a comment saying why
# (CONTRIBUTING.md, "Warnings").
WARNFLAGS   := -Wall -Wno-uninitialized -Werror

# Sony's PsyQ libraries: the modules, decompiled (lib/psyq/src/<library>/,
# one source for both executables, VERSION their release), are built with the GNU toolchain Sony built them with, cygnus-2.7.2-970404's
# cpp and cc1 and binutils 2.8's as, without maspsx (that as filled the delay
# slots itself). PSYQ_CFLAGS are cc1's; a module's own go in its object's
# MODULE_CFLAGS (build/<target>/%/<library>/<module>.o: MODULE_CFLAGS := ..., a
# pattern: the object of the executable's own source or of lib/psyq/src's),
# and one built with the tarball's other cc1 (PSYQ_CC1_PRE) names it in MODULE_CC1.
PSYQ_GNU    := tools/gcc-psyq-gnu
PSYQ_CPP    := $(PSYQ_GNU)/gcc-cygnus-2.7.2-970404/cpp
PSYQ_CC1    := $(PSYQ_GNU)/gcc-cygnus-2.7.2-970404/cc1
PSYQ_CC1_PRE := $(PSYQ_GNU)/gcc-cygnus-2.7.2-pre970318/cc1
PSYQ_AS     := $(PSYQ_GNU)/binutils-2.8-970404-elf/as
PSYQ_CFLAGS := -O2 -G0 -fsigned-char $(WARNFLAGS)
# The release a target's modules are, for those that differ between them
# (VERSION in psy-q-decomp's sources): 4.3 in the game, 4.4 in the boot
# executable (docs/libraries.md), given to Sony's cpp as -DVERSION, one source
# for both. A module of another release sets its own.
build/langimg/%.o: PSYQ_VERSION = 43
build/sces/%.o: PSYQ_VERSION = 44
# libsnd VM_SEQ in the boot executable is 4.7's.
build/sces/lib/psyq/src/libsnd/vm_seq.o: PSYQ_VERSION = 47
# libcd's CDREAD, ISO9660, SYS and BIOS with cygnus-2.7.2-pre970318's cc1, as psy-q-decomp
# builds 4.3's libcd BIOS, SYS, EVENT and CDREAD2 with: 970404's copies the
# first of CdControl(CdlPause, NULL, NULL)'s zeros into the second
# (cd_read_retry), and a zero from another register in CdSearchFile.
$(foreach t,langimg sces,$(foreach m,cdread iso9660 sys bios,build/$(t)/%/libcd/$(m).o)): MODULE_CC1 := $(PSYQ_CC1_PRE)
# libc2's STRLEN too: 970404's cc1 sets the result for NULL from the count's
# register (both are 0), the original with a 0 of its own.
# And ATOI_0's, which 970404's also schedules otherwise, and PRNT's (a zero
# from another register's too).
build/langimg/%/libc2/strlen.o build/sces/%/libc2/strlen.o \
  build/langimg/%/libc2/atoi.o build/sces/%/libc2/prnt.o \
  build/langimg/%/libgte/ratan.o: MODULE_CC1 := $(PSYQ_CC1_PRE)
# The developers' pad and memory card layer (src/<target>/input/, and
# src/common/input/ for the modules both executables build from one source;
# the game's code, linked among Sony's modules; docs/source_files.md, "The pad
# layer"), built by the modules' rule below with one of the executables'
# compilers (tools/gcc-<MODULE_GCC>, its cc1 given MODULE_CFLAGS, then
# maspsx): the boot executable's GCC 2.91.66, -G0 and signed char.
INPUT_MODULES := $(foreach t,langimg sces,$(patsubst %.cpp,build/$(t)/%.o,$(wildcard src/$(t)/input/*.cpp src/common/input/*.cpp)))
$(INPUT_MODULES): MODULE_GCC := 2.91.66-psx
$(INPUT_MODULES): MODULE_CFLAGS := -G0 -fsigned-char
# The heap (InitHeap, malloc, free, ...; no SDK release has it) with GCC 2.8.1's
# cc1: split addresses, which 2.7.2 hasn't, and 2.7.2's loop optimizer, which
# 2.9x's isn't (docs/libraries.md).
PSYQ_CC1_281 := tools/gcc-2.8.1-psx/cc1
HEAP_MODULES := build/langimg/%/heap/heap.o build/langimg/%/heap/calloc.o \
                build/sces/%/heap/heap.o
$(HEAP_MODULES): MODULE_CC1 := $(PSYQ_CC1_281)
$(HEAP_MODULES): $(PSYQ_CC1_281)
# The boot executable's copy of the pad layer is an older
# build than the game's: GCC 2.8.1 and maspsx (docs/source_files.md, "The pad layer").
# 2.91.66 allocates its registers otherwise, folds a field's offset into the
# symbol and makes a pointer per field in its loops; Sony's as puts a load's
# nop before a loop's label where the original has it after.
INPUT_281 := $(filter build/sces/%,$(INPUT_MODULES))
$(INPUT_281): MODULE_GCC := 2.8.1-psx
$(INPUT_281): $(PSYQ_CC1_281)
# But the largest free block, an object of its own, with GCC 2.95.2's cc1 and
# -fno-schedule-insns2: 2.8.1 folds _ramsize + 0x80000000 into a subu.
HEAP_LARGEST := build/langimg/%/heap/largest.o build/sces/%/heap/largest.o
$(HEAP_LARGEST): MODULE_CC1 := $(call gcc_dir,2.95.2-psx)/cc1
$(HEAP_LARGEST): MODULE_CFLAGS := -fno-schedule-insns2
$(HEAP_LARGEST): $(call gcc_dir,2.95.2-psx)/cc1
# libspu and libsnd (lib/psyq/src/libspu/, libsnd/) as psy-q-decomp builds
# 4.3's (its config/gnu.txt): -O3, and the modules it lists with
# cygnus-2.7.2-pre970318's cc1 (PSYQ_PRE) with that one.
PSYQ_O3_MODULES := $(foreach t,langimg sces,$(patsubst lib/psyq/%.c,build/$(t)/lib/psyq/%.o,$(wildcard lib/psyq/$(t)/libspu/*.c lib/psyq/src/libspu/*.c lib/psyq/$(t)/libsnd/*.c lib/psyq/src/libsnd/*.c)))
$(PSYQ_O3_MODULES): MODULE_CFLAGS := -O3
PSYQ_PRE := $(addprefix libspu/,s_crwa s_ini s_m_f s_m_int s_m_m s_m_util s_n2p s_sav s_sca s_sk s_sr s_sra s_rmp0 s_srmp s_stsa s_sva sn_sva spu zerobuf) \
            $(addprefix libsnd/,cres midiread sscall ssend ssinit ssinit_c ssstart ssstop sstable tempo ut_key ut_rev \
                vm_aloc1 vm_aloc2 vm_f vm_init vm_n2p vm_no1 vm_nowof vm_nowon vm_seq vs_vh)
$(foreach t,langimg sces,$(foreach m,$(PSYQ_PRE),build/$(t)/%/$(m).o)): MODULE_CC1 := $(PSYQ_CC1_PRE)
# libetc's (lib/psyq/<target>/libetc/), with the default flags (VSYNC and
# INTR with the pre970318 cc1, as psy-q-decomp builds 4.3's).
PSYQ_ETC_MODULES := $(foreach t,langimg sces,$(patsubst lib/psyq/%.c,build/$(t)/lib/psyq/%.o,$(wildcard lib/psyq/$(t)/libetc/*.c lib/psyq/src/libetc/*.c)))
$(filter %/intr.o %/vsync.o,$(PSYQ_ETC_MODULES)): MODULE_CC1 := $(PSYQ_CC1_PRE)
# libgpu's modules (lib/psyq/<target>/libgpu/), with the default flags, but
# FONT, built with cygnus-2.7.2-pre970318's cc1 (970404's reuses the -1
# FntPrint's last loop compares with, where the original loads it again),
# and SYS, with the pre970318 cc1 too (970404's allocates the registers of
# SetGraphQueue, DrawOTag and the transfers' statics otherwise).
$(foreach t,langimg sces,build/$(t)/%/libgpu/font.o build/$(t)/%/libgpu/sys.o): MODULE_CC1 := $(PSYQ_CC1_PRE)
# libcd's with libcd's -O2; CDREAD2 with the pre970318 cc1 (psy-q-decomp's
# config/gnu.txt).
# libsn's _OP_NEW, which Sony assembled with ASPSX (one before 2.50: its li an
# ori; the loads before its jr not moved into the delay slot): Sony's cc1,
# then maspsx with MODULE_MASPSX's flags and GNU as, not binutils 2.8's as.
build/langimg/%/libsn/op_new.o: MODULE_MASPSX := --aspsx-version=2.34 --expand-div
# libsn's _NEW_HAN with -G8, its __new_handler small data as Sony's.
build/langimg/%/libsn/new_han.o build/sces/%/libsn/new_han.o: MODULE_CFLAGS := -G8
build/sces/%/libcd/cdread2.o build/sces/%/libcd/c_011.o build/langimg/%/libcd/toc.o \
  $(foreach t,langimg sces,build/$(t)/%/libcd/event.o): MODULE_CC1 := $(PSYQ_CC1_PRE)
# libpad's PADCMD, PADMAIN, PADIF and PADPORTD with the pre970318 cc1 too:
# 970404's sets a store's 1 from the return value's register (PADCMD) and
# gives PADMAIN's and PADIF's functions their saved registers in another
# order; PADSEQD with it as well (either builds it).
PSYQ_PAD_PRE := $(foreach t,langimg sces,$(patsubst lib/psyq/%.c,build/$(t)/lib/psyq/%.o,$(wildcard lib/psyq/$(t)/libpad/padcmd.c lib/psyq/src/libpad/padcmd.c lib/psyq/$(t)/libpad/padmain.c lib/psyq/src/libpad/padmain.c lib/psyq/$(t)/libpad/padif.c lib/psyq/src/libpad/padif.c lib/psyq/$(t)/libpad/padportd.c lib/psyq/src/libpad/padportd.c lib/psyq/$(t)/libpad/padseqd.c lib/psyq/src/libpad/padseqd.c)))
$(PSYQ_PAD_PRE): MODULE_CC1 := $(PSYQ_CC1_PRE)
# libapi's FIRST as psy-q-decomp builds it: -O3 (its statics inlined) and the
# pre970318 cc1.
build/langimg/%/libapi/first.o: MODULE_CC1 := $(PSYQ_CC1_PRE)
# libc QSORT with it too: 970404's allocates its index and last element the
# other way around.
build/langimg/%/libc/qsort.o: MODULE_CC1 := $(PSYQ_CC1_PRE)
# libc2 SPRINTF too: 970404's keeps other constants in registers.
build/langimg/%/libc2/sprintf.o build/sces/%/libc2/sprintf.o: MODULE_CC1 := $(PSYQ_CC1_PRE)
build/langimg/%/libapi/first.o: MODULE_CFLAGS := -O3
# The modules the executables have without some of the release's functions
# (docs/libraries.md, "Functions the linker left out") keep the padding the
# release's object had at the end of its .text, which rounding their own
# size doesn't give (lib/psyq/pad16.s): PSYQ_TEXT_PAD, the bytes (0: none,
# it went with a function left out). libspu SPU without _spu_Fr_, _spu_Fr
# and _spu_FgetRXXa (0x148 bytes of its middle), SR_GAKS without
# SpuRGetAllKeysStatus (0xD4 bytes before it), libgpu FONT with FntPrint
# alone, libpress without DecDCTGetEnv, DecDCTPutEnv, DecDCTinSync and
# DecDCTinCallback, libpad PADENTRY without its first functions (and the boot
# executable's without PadGetState), PADCMD without _padSetCmd, PADMAIN
# without PadEnableCom and _padChkVsync, libgpu SYS without the functions the
# executables lack, libapi COUNTER without GetRCnt,
# StartRCnt and StopRCnt (0x9C bytes between its two functions), libsnd
# VM_N2P without note2pitch (0x4C bytes before it):
$(foreach t,langimg sces,build/$(t)/%/libspu/spu.o): PSYQ_TEXT_PAD := 12
build/langimg/%/libspu/sr_gaks.o: PSYQ_TEXT_PAD := 4
$(foreach t,langimg sces,build/$(t)/%/libgpu/font.o): PSYQ_TEXT_PAD := 12
$(foreach t,langimg sces,build/$(t)/%/libpress/libpress.o): PSYQ_TEXT_PAD := 8
build/langimg/%/libpad/padentry.o: PSYQ_TEXT_PAD := 8
build/sces/%/libpad/padentry.o: PSYQ_TEXT_PAD := 12
build/langimg/%/libpad/padcmd.o: PSYQ_TEXT_PAD := 12
build/sces/%/libpad/padcmd.o: PSYQ_TEXT_PAD := 4
build/langimg/%/libpad/padmain.o: PSYQ_TEXT_PAD := 0
build/sces/%/libpad/padmain.o: PSYQ_TEXT_PAD := 12
build/langimg/%/libgpu/sys.o: PSYQ_TEXT_PAD := 8
build/sces/%/libgpu/sys.o: PSYQ_TEXT_PAD := 4
build/sces/%/libapi/counter.o: PSYQ_TEXT_PAD := 4
build/sces/%/libsnd/vm_n2p.o: PSYQ_TEXT_PAD := 12
# None: libcd BIOS without CD_initintr (and the boot executable's CD_vol),
# SYS without CdLastCom, CdReset, CdComstr, CdIntstr and CdSync (and CdMix),
# libetc INTR without VSyncCallbacks, RestartCallback and GetIntrMask, libcd
# C_004 without StGetBackloc, libsnd UT_KEY and UT_REV without their last
# functions (SsUtKeyOff, SsUtGetReverbType), libc2 PUTCHAR without putchar;
# and the modules of later releases, whose .text isn't padded: libc2's ATOI_0
# and CTYPE_2 (4.6's), libpad's PDENT2 (4.7's), and libsn's _OP_DELE.
$(foreach t,langimg sces,$(foreach m,libcd/bios libcd/sys libetc/intr,build/$(t)/%/$(m).o) \
  $(foreach m,libc2/putchar libsn/op_dele,build/$(t)/%/$(m).o)) \
  $(foreach m,libcd/c_004 libsnd/ut_key libsnd/ut_rev libpad/pdent2,build/sces/%/$(m).o) \
  $(foreach m,libc2/atoi libc2/tolower,build/langimg/%/$(m).o): PSYQ_TEXT_PAD := 0
# The modules that define (or declare) a C library function as Sony's code has
# it, which isn't how GCC's built-in is typed (memcpy's u_char pointers,
# memset's u_char, strlen's int, ...): -fno-builtin, the code the same.
PSYQ_NO_BUILTIN := build/langimg/%/libapi/first.o \
  $(foreach t,langimg sces,build/$(t)/%/libgpu/sys.o \
    $(foreach m,memcpy memset prnt strcat strcmp strcpy strlen,build/$(t)/%/libc2/$(m).o))
$(PSYQ_NO_BUILTIN): MODULE_CFLAGS += -fno-builtin
# The modules with a function declared to return a value that sets none (its
# callers don't read it, or read what $v0 holds): no return statement, as
# Sony's, and so no -Wreturn-type.
PSYQ_NO_RETURN := $(foreach t,langimg sces,build/$(t)/%/libcd/c_008.o build/$(t)/%/libcd/bios.o \
  build/$(t)/%/libcard/init.o)
$(PSYQ_NO_RETURN): MODULE_CFLAGS += -Wno-return-type

# A source file built unlike the rest of its target: <target>.<chunk>_GCC,
# _CFLAGS, _G and _MASPSXFLAGS replace its target's (a setting that's set, even
# to nothing, replaces it).
# The game's files all take langimg_CFLAGS (the -G0 ones langimg_G0_CFLAGS) but
# these (docs/source_files.md, "One command line", has the survey):
# - without GCSE: SceneBindPages (scene_bind, part of the scene's file with scene),
#   Mr3EndUpdate (raceend), the eased value (ease, a file of its own)
#   and the drawing code's tail (draw_env, in draw's file);
langimg.scene_bind_CFLAGS := $(langimg_CFLAGS) -fno-gcse
langimg.raceend_CFLAGS := $(langimg_CFLAGS) -fno-gcse
langimg.ease_CFLAGS := $(langimg_CFLAGS) -fno-gcse
langimg.draw_env_CFLAGS := $(langimg_CFLAGS) -fno-gcse -G1024
# (and the drawing code's last function, Model::ApplyColour, in a file of its
# own, draw_colour, without the first scheduling pass: the original computes
# its colour in source order, which that pass interleaves (docs/
# source_files.md); with -fconserve-space: gEnvMap a common symbol built by
# GCC's static initializer under its sentry, __sngEnvMap)
langimg.draw_colour_CFLAGS := $(langimg_CFLAGS) -fno-gcse -G1024 -fconserve-space -fno-schedule-insns
# - the timer (timer, -G0) with -fconserve-space: gTimer a common symbol,
#   built by the file's static initializer under GCC's sentry (`if
#   (++__sngTimer == 1)`), as the original's was (docs/data_map.md, "The users
#   counts"). The original had it for every file, which its commons show; the
#   files are moved to it one by one, as their counter-built objects become
#   plain definitions (with it, the rest still give other code or data);
langimg.timer_CFLAGS := $(langimg_G0_CFLAGS) -fconserve-space
# - the game state (gamestate), -fconserve-space too: gGameState built by GCC's
#   static initializer (its members' constructors) under its sentry
#   (__sngGameState); and lzss, its original object's head, with the same flags;
langimg.lzss_CFLAGS := $(langimg_G0_CFLAGS) -fconserve-space
langimg.gamestate_CFLAGS := $(langimg_G0_CFLAGS) -fconserve-space
# - with a larger -G for cc1 (maspsx keeps -G8), so GCC takes their tables
#   and objects for small data and each address or field is one unsplit
#   access, as the original's (where -G8 split it, a "declared small" alias or
#   a second name stood in). At -G5956 (sizeof(GameState)): gGameState, gTimer,
#   gFrustum and the HUD's objects are small data and their fields are written
#   as fields; gSndWorld (0x1D00 bytes) isn't, nor Vrm::s_table (declared with no
#   size). At -G1024 the files that read gTimer, gFrustum and their own
#   tables so but would split gGameState's or a larger table. render stays
#   at -G8 (docs/decomp.md, "Small data"); racesetup, racepanel, raceplaces,
#   racebikes, gamemenu, modulemenu and menupages are -G5956 (below);
# (bikesound with -fconserve-space too: gSndWorld and gSfxMotoSounds commons
# built by GCC's static initializer)
langimg.bikesound_CFLAGS := $(langimg_CFLAGS) -G5956 -fconserve-space
# - the scene (scene) and the drawing code's tail (draw_env, above) at -G1024
#   too: the environment map's light (gEnvMapLight, 12 bytes) one la;
langimg.widget_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.scenepage_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.scene_CFLAGS := $(langimg_CFLAGS) -G1024
# - the modules' base (scene_module) at -G1024: CModule reads the runner's
#   (gMr3ModuleRunner, 0x2B8 bytes) m_time and m_nextId, each one unsplit
#   access as the original's;
langimg.scene_module_CFLAGS := $(langimg_CFLAGS) -G1024
# - the animations (anim) at -G1024: the lit drawing reads gEnvMap's fields
#   (56 bytes), each one unsplit access (its own lui) as the original's;
langimg.animchannel_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.anim_CFLAGS := $(langimg_CFLAGS) -G1024
# - the scene's sounds (scenesound) at -G1024: its tables (the banks, the
#   sounds' names, the reverbs, the volumes) small data, each address one la;
#   without -fwritable-strings, the sounds' names literals (docs/decomp.md,
#   "Small data");
langimg.replayinput_CFLAGS := -fmove-all-movables -G5956
langimg.sfx_CFLAGS := -fmove-all-movables -G5956
langimg.scenesound_CFLAGS := -fmove-all-movables -G5956
langimg.cardpages_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.optionpages_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.worldpage_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.database_CFLAGS := $(langimg_CFLAGS) -G5956
# - the UI lists (uilist) at -G1024: the faces' textures (gFaceTextures, 56
#   bytes) small data, its address one la;
langimg.uilist_CFLAGS := $(langimg_CFLAGS) -G1024
# The frustum's file with -fconserve-space too: gFrustum a common symbol, built
# and destroyed by GCC's static initializer and finalizer under its sentry
# (__sngFrustum)
langimg.cobjettext_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.seq_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.dashboard_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.collision_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.track_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.frustum_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.raceframe_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.mr3script_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.racedraw_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.raceclock_CFLAGS := $(langimg_CFLAGS) -G5956
# (racecamera with -fconserve-space too: its .sbss words commons)
langimg.racecamera_CFLAGS := $(langimg_CFLAGS) -G5956 -fconserve-space
langimg.racestep_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.vector3_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.motor_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.bike_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.race_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.raceentry_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.motoai_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.main_CFLAGS := $(langimg_CFLAGS) -G5956
# (loading at -G5956 too: Game::Init builds gGameState's address as one la)
langimg.loading_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.cockpit_CFLAGS := $(langimg_CFLAGS) -G5956
# - the HUD (hud: gHudTextObjects, gHudSprites) and the race HUD (racehud and the files after it:
#   gDashboard, gDashboardDef, the map's tables) at -G1024, the HUD with
#   -fconserve-space too: its texts and sprites commons built by GCC's static
#   initializer under their sentries (__sngHudTextObjects, __sngHudSprites);
langimg.hud_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G1024
langimg.racehud_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.mapmarker_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.startlights_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.mr3pic_CFLAGS := $(langimg_CFLAGS) -G5956
# - the traffic (traffic, -G1024): its scripts' tables, one la each;
langimg.tracksections_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.traffic_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.rider_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.particle_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.draw_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.scenelayer_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.meshface_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.pose_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.script_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.matrix_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.quaternion_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.random_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.vecmath_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.crashbody_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.motobase_CFLAGS := $(langimg_CFLAGS) -G1024
# - the display table's file (displaytable) with -fconserve-space too:
#   gDisplayTable a common built under its sentry (__sngDisplayTable) by GCC's
#   _GLOBAL_.I.__13DisplayHolderiiiii (the name from the file's first
#   function); sprite, camera and displaybase, its original object's head, with
#   the same flags;
langimg.sprite_CFLAGS := $(langimg_CFLAGS) -fconserve-space
langimg.camera_CFLAGS := $(langimg_CFLAGS) -fconserve-space
langimg.displaybase_CFLAGS := $(langimg_CFLAGS) -fconserve-space
langimg.displaytable_CFLAGS := $(langimg_CFLAGS) -fconserve-space
# - the views' TrackCamUpdate (worldview_cam, in worldview's file) without
#   -fexpensive-optimizations, at -G1024: the camera's vectors (12 bytes,
#   worldview_end's commons) small data, their fields reached through $gp;
langimg.worldview_cam_CFLAGS := $(langimg_CFLAGS) -fno-expensive-optimizations -G1024
# - the views' file's end (worldview_end) with -fconserve-space: the camera's
#   vectors commons built by GCC's static initializer (their constructor
#   empty: their sentries' counts);
langimg.worldview_end_CFLAGS := $(langimg_CFLAGS) -fconserve-space
# - CModuleKeep's file (modulekeep): the sound engine's -G1024 to cc1 (maspsx
#   keeps -G8), with which its vtable's address is one la as in its
#   constructor (with -G8 GCC splits it and schedules the halves otherwise);
langimg.modulekeep_CFLAGS := $(langimg_CFLAGS) -G1024
# - the display and its frame (display, -G0): -fexceptions for DisplayInit's
#   cleanup (its other functions come out the same), and no
#   -fmove-all-movables (DisplayDrawAreas changes with it); the frame info
#   the exceptions add to .data dropped;
langimg.display_CFLAGS := -fexceptions
langimg.display_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --no-frame-info
# Its exception table (.gcc_except_table: the two regions' start, end and
# handler, then -1, -1) is the 8 words at the start of the game's .text, where
# psylink put it. Renamed .text.startup (OBJ_OBJCOPY: objcopy options), ld's
# own script puts it first in .text, before every object's .text (as
# .gcc_except_table it would go between .rodata and .data).
build/langimg/src/langimg/display.o: OBJ_OBJCOPY := --rename-section=.gcc_except_table=.text.startup,alloc,load,readonly,code,contents
# - the memory card's file (memcard_sjis, memcard, memcard_requests; -G0): its divisions with
#   ASPSX's checks; its first part (memcard_sjis, a character's glyph) without
#   -fcse-follow-jumps and -fcse-skip-blocks, which the rest changes with;
#   memcard_requests's .rodata starts 4 bytes off 8 within the file's, so its jump
#   tables are aligned by hand (tools/maspsx_plus.py);
langimg.memcard_sjis_CFLAGS := $(langimg_G0_CFLAGS) -fno-cse-follow-jumps -fno-cse-skip-blocks
langimg.memcard_sjis_MASPSXFLAGS = $(MASPSXFLAGS)
langimg.memcard_MASPSXFLAGS = $(MASPSXFLAGS)
langimg.memcard_requests_MASPSXFLAGS = $(MASPSXFLAGS) --jtbl-bias=4
# - and raceframe, whose .rodata starts 4 bytes off 8 too, not one object with
#   racedraw's (docs/source_files.md).
langimg.raceframe_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=$(langimg.raceframe_SMALL) --jtbl-align=2

# The externs each file of the game reaches through $gp (maspsx's --small-externs:
# ASPSX knew their sizes, maspsx is told; docs/decomp.md, "Linking"). Not compiler flags.
# A file not listed reaches none.
langimg.cname_SMALL := gCobjetAngleLast,gCobjetMatrixDepth,__sngCobjetAngles
langimg.cobjet_SMALL := gCobjetAngleLast,gCobjetMatrixDepth,__sngCobjetAngles
langimg.cobjettext_SMALL := gBlinkTime,__sngFrustum
langimg.seq_SMALL := gBlinkTime,__sngFrustum
langimg.dashboard_SMALL := gBlinkTime,__sngFrustum
langimg.collision_SMALL := gBlinkTime,__sngFrustum
langimg.track_SMALL := gBlinkTime,__sngFrustum
langimg.frustum_SMALL := gBlinkTime,__sngFrustum
langimg.particle_SMALL := _15RandomFractions.s_next,__sngRandomFractions
# The particles' file with -fconserve-space: the random table a common symbol,
# built by GCC's static initializer under its sentry (__sngRandomFractions),
# and -G1024 to cc1 (maspsx keeps -G8): its address one la (Particles::Emit's)
langimg.particle_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G1024
langimg.scene_SMALL := gSceneOverlayOn,gSceneKeyTaken
langimg.widget_SMALL := gSceneOverlayOn,gSceneKeyTaken
langimg.scenepage_SMALL := gSceneOverlayOn,gSceneKeyTaken
langimg.gamemenu_SMALL := gGameMenuTextBufLast,gGestionMoto
# The game menu at -G5956 to cc1: gGameState's fields one access each; without
# -fwritable-strings, its strings literals (docs/decomp.md, "Small data")
langimg.gamemenu_CFLAGS := -fmove-all-movables -G5956
langimg.modulerunner_SMALL := gMr3ModuleRunner,gModuleAdding,gModuleUnread,__sngMr3ModuleRunner
langimg.modulemenu_SMALL := gMenuStopBuffer
# The main menus at -G5956 to cc1 and without -fwritable-strings: their
# literals are .sdata at -G5956, in order of first use, and identical ones are
# one ("erreur" and "sc.quick" read twice, stored once: docs/decomp.md, "Small
# data"); -Wno-unused for ShowRaceResult's table copied but never read
langimg.modulemenu_CFLAGS := -fmove-all-movables -G5956 -Wno-unused
langimg.modulemr3_SMALL := gMenuStopBuffer,gBikeSuffix,__sngWorldViews,__sn_10CModuleMr3.s_recordingPath,__sn_10CModuleMr3.s_ghostReplay
langimg.raceslots_SMALL := __sngWorldViews,__sn_10CModuleMr3.s_recordingPath,__sn_10CModuleMr3.s_ghostReplay,gMr3RaceArgs,gRaceArgsMode,gRaceArgsLaps,gRaceArgsCourseKind,__sngMr3ModuleSlots,gMr3ModuleSlots,gCamViewHeights,gCameraViewDistances,gCameraReserved
langimg.racecamera_SMALL := gMr3RaceArgs,gRaceArgsMode,gRaceArgsLaps,gRaceArgsCourseKind,__sngMr3ModuleSlots,gMr3ModuleSlots,gCamViewHeights,gCameraViewDistances
langimg.mr3script_SMALL := gCheatBitsCounter,gStartLights
langimg.racedraw_SMALL := gCheatBitsCounter,gStartLights
langimg.raceframe_SMALL := _10CModuleMr3.s_slipstreamImage0,_10CModuleMr3.s_slipstreamImage1,_10CModuleMr3.s_slipstreamImage2,_10CModuleMr3.s_slipstreamImage3
langimg.racestep_SMALL := gSkidSounds,gReplayCaptionEntry
langimg.racing_SMALL := gRaceMusicPicked,_10CModuleMr3.s_introDone,gReplayCaptionEntry
langimg.raceend_SMALL := gRaceMusicPicked,_10CModuleMr3.s_introDone,gReplayCaptionEntry
langimg.raceplaces_SMALL := gRaceMusicPicked,gMr3UnusedBuf,_10CModuleMr3.s_introDone,gReplayCaptionEntry,__sngParticles
# The race places' file with -fconserve-space: gParticles a common symbol, built
# by GCC's static initializer under its sentry (__sngParticles; its elements'
# constructor is empty, two loops of 100); -G5956 to cc1: gGameState's fields
# one access each (its music tables are constants, never small); without
# -fwritable-strings, its strings literals
langimg.raceplaces_CFLAGS := -fmove-all-movables -fconserve-space -G5956
langimg.racesetup_SMALL := __sngMr3Static
langimg.racebikes_SMALL := gCrashFallTrack,gReplayIntroSkipFlag,__sngAnimListsSorted,gAnimIkStage
# The bikes' file with -fconserve-space: the sorted lists' object (empty) a
# common symbol, built by GCC's static initializer under its sentry
# (__sngAnimListsSorted); -G5956 to cc1: gGameState's fields one access each
langimg.racebikes_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.motobase_SMALL := _6MotoAi.s_track15C,_6MotoAi.s_pressureMax,_6MotoAi.s_followCapGap,_6MotoAi.s_nearMin,_6MotoAi.s_followSlowGap,_6MotoAi.s_nearMax,_6MotoAi.s_pressMin,_6MotoAi.s_pressMax,_6MotoAi.s_slowAccel,_6MotoAi.s_drifts,_6MotoAi.s_slowMaxSpeed,_6MotoAi.s_followMargin,_6MotoAi.s_breakGap,_6MotoAi.s_closeStopGap,_6MotoAi.s_closeFollowGap,_6MotoAi.s_track170,_6MotoAi.s_groupCount,_6MotoAi.s_800CB46C,_6MotoAi.s_800CB470,_6MotoAi.s_slowLineScale
langimg.motoai_SMALL := _6MotoAi.s_track15C,_6MotoAi.s_pressureMax,_6MotoAi.s_followCapGap,_6MotoAi.s_nearMin,_6MotoAi.s_followSlowGap,_6MotoAi.s_nearMax,_6MotoAi.s_pressMin,_6MotoAi.s_pressMax,_6MotoAi.s_slowAccel,_6MotoAi.s_drifts,_6MotoAi.s_slowMaxSpeed,_6MotoAi.s_followMargin,_6MotoAi.s_breakGap,_6MotoAi.s_closeStopGap,_6MotoAi.s_closeFollowGap,_6MotoAi.s_track170,_6MotoAi.s_groupCount,_6MotoAi.s_800CB46C,_6MotoAi.s_800CB470,_6MotoAi.s_slowLineScale
langimg.motorsetup_SMALL := gHudTextObjects
langimg.ease_SMALL := gReplayDesyncs,_11SceneSounds.s_sounds,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,gHudTextObjects,__sngHudSprites,__sngHudTextObjects,_3Sfx.s_kind,_3Sfx.s_track,_3Sfx.s_raceBike
langimg.scenesound_SMALL := gReplayDesyncs,_11SceneSounds.s_sounds,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,gHudTextObjects,__sngHudSprites,__sngHudTextObjects,_3Sfx.s_kind,_3Sfx.s_track,_3Sfx.s_raceBike,_11SceneSounds.s_player,_3Sfx.s_bikesMuted,__sngSndWorld,__sngSfxMotoSounds
langimg.replayinput_SMALL := gReplayDesyncs,_11SceneSounds.s_sounds,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,gHudTextObjects,__sngHudSprites,__sngHudTextObjects,_3Sfx.s_kind,_3Sfx.s_track,_3Sfx.s_raceBike,_11SceneSounds.s_player,_3Sfx.s_bikesMuted,__sngSndWorld,__sngSfxMotoSounds
langimg.sfx_SMALL := gReplayDesyncs,_11SceneSounds.s_sounds,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,gHudTextObjects,__sngHudSprites,__sngHudTextObjects,_3Sfx.s_kind,_3Sfx.s_track,_3Sfx.s_raceBike,_11SceneSounds.s_player,_3Sfx.s_bikesMuted,__sngSndWorld,__sngSfxMotoSounds
langimg.bikesound_SMALL := gSfxMotoSounds,_11SceneSounds.s_sounds,_11SceneSounds.s_player,_3Sfx.s_kind,_3Sfx.s_raceBike,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,_3Sfx.s_bikesMuted,__sngSndWorld,__sngSfxMotoSounds
langimg.replaypath_SMALL := _11SceneSounds.s_sounds,_11SceneSounds.s_player,_3Sfx.s_kind,_3Sfx.s_raceBike,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,_3Sfx.s_bikesMuted,__sngSndWorld,__sngSfxMotoSounds
langimg.traffic_SMALL := gTrackAroundGuard1,gTrackAroundGuard2,_9CanimBase.s_clockSteps,_9CanimBase.s_clockTimes
langimg.tracksections_SMALL := gTrackAroundGuard1,gTrackAroundGuard2,_9CanimBase.s_clockSteps,_9CanimBase.s_clockTimes
langimg.sprite_SMALL := gSpriteMode,gSpriteLevel,gSpriteColour,gViewMatrix,gUnreadDisplayWord,__sngDisplayTable,gDisplayTable
langimg.camera_SMALL := gSpriteMode,gSpriteLevel,gSpriteColour,gViewMatrix,gUnreadDisplayWord,__sngDisplayTable,gDisplayTable
langimg.displaybase_SMALL := gSpriteMode,gSpriteLevel,gSpriteColour,gViewMatrix,gUnreadDisplayWord,__sngDisplayTable,gDisplayTable
langimg.displaytable_SMALL := gSpriteMode,gSpriteLevel,gSpriteColour,gViewMatrix,gUnreadDisplayWord,__sngDisplayTable,gDisplayTable
langimg.draw_SMALL := gModelPalette,gModelColour,gModelInScratch
langimg.draw_env_SMALL := gModelPalette,gEnvMap
langimg.draw_colour_SMALL := gEnvMap,__sngEnvMap
langimg.font_SMALL := _4Font.s_flags,_4Font.s_mode,_4Font.s_grey,_4Font.s_colour,_4Font.s_primColour,_4Font.s_spacing,_4Font.s_palette,_4Font.s_blinkGrey,_4Font.s_blinkFalling,_4Font.s_box
langimg.racepanel_SMALL := _9RacePanel.s_instance,_8HudUnits.s_instance,gProgressGauge,gRaceFont0
langimg.kerntable_SMALL := _9RacePanel.s_instance,_8HudUnits.s_instance,gProgressGauge,gRaceFont0
langimg.mesh_SMALL := _9RacePanel.s_instance,_8HudUnits.s_instance,gProgressGauge,gRaceFont0
langimg.shadow_SMALL := _9RacePanel.s_instance,_8HudUnits.s_instance,gProgressGauge,gRaceFont0
# The race panel at -G5956 to cc1: gGameState's fields one access each
langimg.kerntable_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.mesh_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.shadow_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.racepanel_CFLAGS := $(langimg_CFLAGS) -G5956
langimg.racehud_SMALL := gDashboard,gHudContext,gProgressGauge,gProgressGaugeX1,gProgressGaugeY0,gProgressGaugeY1,gRaceFont0,gStartLightSteps
langimg.mapmarker_SMALL := gDashboard,gHudContext,gProgressGauge,gProgressGaugeX1,gProgressGaugeY0,gProgressGaugeY1,gRaceFont0,gStartLightSteps
langimg.startlights_SMALL := gDashboard,gHudContext,gProgressGauge,gProgressGaugeX1,gProgressGaugeY0,gProgressGaugeY1,gRaceFont0,gStartLightSteps
langimg.mr3pic_SMALL := gDashboard,gHudContext,gProgressGauge,gProgressGaugeX1,gProgressGaugeY0,gProgressGaugeY1,gRaceFont0,gStartLightSteps
langimg.workbuf_SMALL := gStartLightSteps,gHudContext,gPacketStart,gPacketNext,gUnreadPacketWord,gPacketSize
langimg.models_SMALL := gStartLightSteps,gHudContext,gPacketStart,gPacketNext,gUnreadPacketWord,gPacketSize
langimg.screenlist_SMALL := gStartLightSteps,gHudContext,gPacketStart,gPacketNext,gUnreadPacketWord,gPacketSize
langimg.otbufferbase_SMALL := gStartLightSteps,gHudContext,gPacketStart,gPacketNext,gUnreadPacketWord,gPacketSize
# The screens' list at -G5956 to cc1, without -fwritable-strings: the
# languages' names literals (docs/decomp.md, "Small data")
langimg.workbuf_CFLAGS := -fmove-all-movables -G5956
langimg.models_CFLAGS := -fmove-all-movables -G5956
langimg.screenlist_CFLAGS := -fmove-all-movables -G5956
langimg.otbufferbase_CFLAGS := -fmove-all-movables -G5956
langimg.trackmap_CFLAGS := -fmove-all-movables -G5956
langimg.worldview_SMALL := gPacketStart,gPacketNext,gUnreadPacketWord,gPacketSize,gWorldViewFrameLines,gWorldViewFrames,gWorldViewFramesRace2P
langimg.worldview_cam_SMALL := _8TrackCam.s_prevLens,_8TrackCam.s_lensAngle,_8TrackCam.s_sinceChange,_8TrackCam.s_previousEye,_8TrackCam.s_eyeMove,_8TrackCam.s_eyeEaseA,_8TrackCam.s_eyeEaseB,_8TrackCam.s_eyeEaseC,_8TrackCam.s_eyeEaseD,_8TrackCam.s_viewPosition
langimg.worldview_end_SMALL := _8TrackCam.s_prevLens,_8TrackCam.s_lensAngle,_8TrackCam.s_sinceChange,_8TrackCam.s_previousEye,_8TrackCam.s_eyeMove,_8TrackCam.s_eyeEaseA,_8TrackCam.s_eyeEaseB,_8TrackCam.s_eyeEaseC,_8TrackCam.s_eyeEaseD,_8TrackCam.s_viewPosition,__sn_8TrackCam.s_previousEye,__sn_8TrackCam.s_eyeMove,__sn_8TrackCam.s_eyeEaseA,__sn_8TrackCam.s_eyeEaseB,__sn_8TrackCam.s_eyeEaseC,__sn_8TrackCam.s_eyeEaseD,__sn_8TrackCam.s_viewPosition
langimg.scenelayer_SMALL := _8TrackCam.s_prevLens,_8TrackCam.s_lensAngle,D_800CBDCC,_8TrackCam.s_sinceChange,D_800CBDD4,gTrackCamLastX,gTrackCamLastY,gTrackCamLastZ,D_800CBDE4,D_800CBDE8,D_800CBDEC,D_800CBDF0,D_800CBDF4,gTrackCamMoveX,gTrackCamMoveY,gTrackCamMoveZ,gTrackCamCubicX,gTrackCamCubicY,gTrackCamCubicZ,gTrackCamQuadX,gTrackCamQuadY,gTrackCamQuadZ,gTrackCamLinearX,gTrackCamLinearY,gTrackCamLinearZ,gTrackCamStartX,gTrackCamStartY,gTrackCamStartZ,gTrackCamEyeX,gTrackCamEyeY,gTrackCamEyeZ
langimg.meshface_SMALL := _8TrackCam.s_prevLens,_8TrackCam.s_lensAngle,D_800CBDCC,_8TrackCam.s_sinceChange,D_800CBDD4,gTrackCamLastX,gTrackCamLastY,gTrackCamLastZ,D_800CBDE4,D_800CBDE8,D_800CBDEC,D_800CBDF0,D_800CBDF4,gTrackCamMoveX,gTrackCamMoveY,gTrackCamMoveZ,gTrackCamCubicX,gTrackCamCubicY,gTrackCamCubicZ,gTrackCamQuadX,gTrackCamQuadY,gTrackCamQuadZ,gTrackCamLinearX,gTrackCamLinearY,gTrackCamLinearZ,gTrackCamStartX,gTrackCamStartY,gTrackCamStartZ,gTrackCamEyeX,gTrackCamEyeY,gTrackCamEyeZ
langimg.pose_SMALL := _8TrackCam.s_prevLens,_8TrackCam.s_lensAngle,D_800CBDCC,_8TrackCam.s_sinceChange,D_800CBDD4,gTrackCamLastX,gTrackCamLastY,gTrackCamLastZ,D_800CBDE4,D_800CBDE8,D_800CBDEC,D_800CBDF0,D_800CBDF4,gTrackCamMoveX,gTrackCamMoveY,gTrackCamMoveZ,gTrackCamCubicX,gTrackCamCubicY,gTrackCamCubicZ,gTrackCamQuadX,gTrackCamQuadY,gTrackCamQuadZ,gTrackCamLinearX,gTrackCamLinearY,gTrackCamLinearZ,gTrackCamStartX,gTrackCamStartY,gTrackCamStartZ,gTrackCamEyeX,gTrackCamEyeY,gTrackCamEyeZ
langimg.animchannel_SMALL := _4Pose.s_defaultPositionRefs,_4Pose.s_defaultAnglesRefs,_4Pose.s_defaultAngles
langimg.anim_SMALL := _4Pose.s_defaultPositionRefs,_4Pose.s_defaultAnglesRefs,_4Pose.s_defaultAngles
# RenderVertex::ProjectVertex, a file of its own without delayed branches: the
# original leaves its return's slot empty after a plain store, which GCC fills
# with them on (docs/source_files.md)
langimg.render_vertex_CFLAGS := $(langimg_CFLAGS) -fno-delayed-branch
langimg.render_world_SMALL := gRndSplitLength,gVrm,gVrmChunks,gVrmData,gVrmChunkCount
langimg.screen_SMALL := gRndSplitLength,gVrm,gVrmChunks,gVrmData,gVrmChunkCount
langimg.vrm_SMALL := gRndSplitLength,gVrm,gVrmChunks,gVrmData,gVrmChunkCount
langimg.render_world_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.screen_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.vrm_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.menupages_SMALL := gCheatSeqCount,gMenuBindings,gOptionBindings,gCardStartupDone,__sngMenuData
# The menus pages' file with -fconserve-space: the settings' table (its pages
# variables) built by GCC's static initializer under its sentry
# (__sngMenuData); -G5956 to cc1: gGameState's fields one access each
langimg.menupages_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.cardpages_SMALL := gMenuBindings,gOptionBindings,gCardStartupDone,gMenuDataRefs,_10SndPreview.s_handle,_10SndPreview.s_stopTime,_10SndPreview.s_on,_10SndPreview.s_master,_8Database.s_fileName,_10SndPreview.s_volume,gCardPagesDisplay
langimg.optionpages_SMALL := gMenuBindings,gOptionBindings,gCardStartupDone,gMenuDataRefs,_10SndPreview.s_handle,_10SndPreview.s_stopTime,_10SndPreview.s_on,_10SndPreview.s_master,_8Database.s_fileName,_10SndPreview.s_volume,gCardPagesDisplay
langimg.worldpage_SMALL := gMenuBindings,gOptionBindings,gCardStartupDone,gMenuDataRefs,_10SndPreview.s_handle,_10SndPreview.s_stopTime,_10SndPreview.s_on,_10SndPreview.s_master,_8Database.s_fileName,_10SndPreview.s_volume,gCardPagesDisplay
langimg.database_SMALL := gMenuBindings,gOptionBindings,gCardStartupDone,gMenuDataRefs,_10SndPreview.s_handle,_10SndPreview.s_stopTime,_10SndPreview.s_on,_10SndPreview.s_master,_8Database.s_fileName,_10SndPreview.s_volume,gCardPagesDisplay
langimg.loading_SMALL := _7Loading.s_spinnerSize,_7Loading.s_spinnerStep,_3Vrm.s_tableHashes,_7Loading.s_startPhase
langimg.memcard_sjis_SMALL := _7Loading.s_spinnerSize,_7Loading.s_spinnerStep,_3Vrm.s_tableHashes,_7Loading.s_startPhase
langimg.memcard_SMALL := _7Loading.s_spinnerSize,_7Loading.s_spinnerStep,_3Vrm.s_tableHashes,_7Loading.s_startPhase
langimg.memfill_SMALL := _7Loading.s_startPhase
# The module runner's file with -fconserve-space: gMr3ModuleRunner a common
# symbol, built by GCC's static initializer under its sentry (__sngMr3ModuleRunner),
# and -G1024 to cc1 (maspsx keeps -G8; main has -G5956, above): its address one la, which
# maspsx expands after the scheduler (in the initializer and finalizer, and
# main's frame call)
langimg.modulerunner_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G1024
# The Cobjet file with -fconserve-space: its angle cache's angles a common
# symbol, built by GCC's static initializer under their sentry (__sngCobjetAngles);
# and -G1024 to cc1 (maspsx keeps -G8): the cache's tables and the matrix stack
# (up to 1024 bytes) small data, an entry's address one la as the original's
langimg.cname_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G1024
langimg.cobjet_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G1024
# The race's slots file with -fconserve-space: gMr3ModuleSlots a common symbol,
# built by GCC's static initializer under its sentry (__sngMr3ModuleSlots), and
# -G1024 to cc1 (maspsx keeps -G8): its vtables' addresses one la each, the
# object's words stored through $gp, as the original's
langimg.raceslots_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
# The race module's file (modulemr3) with -fconserve-space: the two replay
# paths and the two WorldViews commons, built by GCC's static initializer under
# their sentries (__sn_10CModuleMr3.s_ghostReplay, __sn_10CModuleMr3.s_recordingPath,
# __sngWorldViews), as the original's were (docs/data_map.md, "The users counts");
# -G5956 to cc1 (maspsx keeps -G8, above): each object's address one la, as the original's
langimg.modulemr3_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
# The race module's start-up (racesetup) with -fconserve-space: gMr3Static a
# common built by GCC's static initializer under its sentry (__sngMr3Static);
# -G5956 to cc1 (maspsx keeps -G8): its address one la, gGameState's fields
# one access each, as the original's
langimg.racesetup_CFLAGS := $(langimg_CFLAGS) -fconserve-space -G5956
langimg.canim_SMALL := _9CanimBase.s_clockSteps,_9CanimBase.s_clockTimes
# The animations (canim.cpp and the three after it): their vtables small data
# to cc1 (-G1024; maspsx keeps -G8), so a vtable's address is one la: the
# order CanimMoveCamera's constructor loads its two in, as the original.
langimg.canim_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.canimmove_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.canimside_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.canimvertex_CFLAGS := $(langimg_CFLAGS) -G1024
langimg.cockpit_SMALL := gCockpitBlink
langimg.hud_SMALL := gReplayDesyncs,_11SceneSounds.s_sounds,_3Sfx.s_horn,_3Sfx.s_twoPlayers,_3Sfx.s_flagEmitters,gHudTextObjects,__sngHudSprites,__sngHudTextObjects,_3Sfx.s_kind,_3Sfx.s_track,_3Sfx.s_raceBike
CHUNK_SETTINGS = $(foreach t,$(TARGETS),$(addprefix $(t).,$(basename $(notdir $(wildcard src/$(t)/*.c src/$(t)/*.cpp)))))

# -O2; the C++ has no exceptions (but display, whose CFLAGS come after) and no RTTI.
# DEBUGFLAGS: -g with make debug, which changes no byte of the executables.
# -Wno-pmf-conversions: the vtables (VtEntry tables) name their entries as
# `(int (*)(void *))&Class::Method`, GCC's conversion of a constant
# pointer-to-member to the method's address, which it warns about by default.
CC1FLAGS    := -O2 -quiet $(WARNFLAGS) $(DEBUGFLAGS)
CXXFLAGS    := -fno-exceptions -fno-rtti -Wno-pmf-conversions
CPPFLAGS    := -nostdinc -D__GNUC__=2 -Dmips -D__mips__ -I include -I src $(patsubst %,-I %,$(wildcard lib/*/include))
ifeq ($(NON_MATCHING),1)
CPPFLAGS    += -DNON_MATCHING
endif
# Each executable's macro, for the code both build where their builds differ
# (the pad layer's include/input.h)
langimg_DEFINES := -DTARGET_LANGIMG
sces_DEFINES    := -DTARGET_SCES
MASPSXFLAGS := --aspsx-version=2.79 --expand-div
ASFLAGS     := -EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -O1 -G0 -I include
# Every object's sections get 4-byte alignment, as the original's are laid
# out. MIPS gas marks them 2**4, and some versions of ld (2.42, say) then
# start an output section such as .bss on a 16-byte boundary, which moves
# everything in it.
ALIGN4      = $(OBJCOPY) $(foreach s,.text .data .sdata .sbss .bss .rodata,--set-section-alignment $(s)=4)
# The compiled C and C++: the same, but .sbss keeps the alignment its .align
# gave it: 8 where it has an uninitialized global of 8 bytes or more, which
# ASPSX aligned to 8 (maspsx_plus.py). Not .bss: one 8-aligned object would
# start ld's .bss on 8, and the original's starts at 0x800CC4CC
# (docs/data_map.md, ".bss").
ALIGN_CC    = $(OBJCOPY) $(foreach s,.text .data .sdata .bss .rodata,--set-section-alignment $(s)=4)

#### Files ####

BUILD    := build
TARGETS  := langimg sces

# libsn SNMAIN's table of the program's sections, which psylink computed
# (lib/psyq/src/libsn/snmain.s): where the code, the data and the .bss
# start and their sizes, the small data's start ($gp) and the constructors'
# count. Its own code reads ld's symbols where they're the same (__bss_start,
# _fdata, _end); for the rest ld's script has no symbol (a section's start or
# size), and an ELF relocation can't subtract one symbol from another, so
# the link defines them, the same way for both executables, from ld's own:
# .text from __psyq_text_start (each executable's) to the constructors
# (__CTOR_LIST__, the start of .rodata), the data to the small data, the
# .bss ld's (docs/libraries.md, "libsn SNMAIN").
PSYQ_LDSYMS := --defsym=__psyq_text_len=__CTOR_LIST__-__psyq_text_start \
	'--defsym=__psyq_sdata_start=ADDR(.sdata)' '--defsym=__psyq_data_len=ADDR(.sdata)-_fdata' \
	'--defsym=__psyq_bss_start=ADDR(.bss)' '--defsym=__psyq_bss_len=SIZEOF(.bss)' \
	'--defsym=__psyq_ctors_count=(__DTOR_LIST__-__CTOR_LIST__)/4'

# langimg: data\LANGIMG.DAT (the game), sces: SCES_030.37 (the boot
# executable). Everything the build needs is in the repository, as source
# (the game's hand-written assembly among it, src/<target>/*.s): no copy of
# the game. config/checksums.sha1 has the originals' hashes.

define target_vars
$(1)_ELF      := $(BUILD)/$(1).elf
$(1)_BIN      := $(BUILD)/$(1).bin
$(1)_SYM      := $(BUILD)/$(1).sym
endef
$(foreach t,$(TARGETS),$(eval $(call target_vars,$(t))))

# Both executables link as the originals did, without a linker script of
# ours (docs/decomp.md, "Linking"): their objects in link order on ld's
# command line, with ld's own script, .text at the load address (-Ttext) and
# the entry point (-e). ld lays out each output section (.text, .rodata,
# .data, .sdata, .bss) from the objects in command-line order, so an object
# with only data goes where its data belongs: here ctors.o first, for
# __CTOR_LIST__ at the start of .rodata (the constructor lists, written by
# tools/ctors.py from the objects: docs/decomp.md, "The constructor lists"),
# resources.o after the VLC decoder,
# then Sony's libraries, one object per module (docs/libraries.md), in the
# original's order, which interleaves libraries as psylink pulled them.
# libsn SNMAIN's table of the program's sections (PSYQ_LDSYMS, below), but
# where its code starts: .text's start, ld's.
sces_LDSYMS := $(PSYQ_LDSYMS) --defsym=__psyq_text_start=_ftext
sces_LOAD    := 0x80133334
sces_ENTRY   := __SN_ENTRY_POINT
sces_OBJECTS := \
	$(BUILD)/sces/ctors.o \
	$(BUILD)/sces/src/sces/movie.o \
	$(BUILD)/sces/src/sces/main.o \
	$(BUILD)/sces/src/sces/system.o \
	$(BUILD)/sces/src/sces/vlc.o \
	$(BUILD)/sces/src/sces/resources.o \
	$(BUILD)/sces/lib/psyq/src/libsn/snmain.o \
	$(BUILD)/sces/lib/psyq/src/libsn/op_dele.o \
	$(BUILD)/sces/lib/psyq/src/libsn/new_han.o \
	$(BUILD)/sces/lib/psyq/src/libcd/cdrom.o \
	$(BUILD)/sces/lib/psyq/src/libcd/cdrom_comm.o \
	$(BUILD)/sces/lib/psyq/src/libcd/event.o \
	$(BUILD)/sces/lib/psyq/src/libcd/sys.o \
	$(BUILD)/sces/lib/psyq/src/libcd/bios.o \
	$(BUILD)/sces/lib/psyq/src/libcd/bios_comm.o \
	$(BUILD)/sces/lib/psyq/src/libcd/iso9660.o \
	$(BUILD)/sces/lib/psyq/src/libcd/cdread.o \
	$(BUILD)/sces/lib/psyq/src/libcd/cdread2.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_002.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_004.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_005.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_005_comm.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_007.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_008.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_009.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_010.o \
	$(BUILD)/sces/lib/psyq/src/libcd/c_011.o \
	$(BUILD)/sces/lib/psyq/src/libpress/libpress.o \
	$(BUILD)/sces/lib/psyq/src/libetc/vsync.o \
	$(BUILD)/sces/lib/psyq/src/libetc/intr.o \
	$(BUILD)/sces/lib/psyq/src/libetc/intr_vb.o \
	$(BUILD)/sces/lib/psyq/src/libetc/intr_dma.o \
	$(BUILD)/sces/lib/psyq/src/libetc/vmode.o \
	$(BUILD)/sces/lib/psyq/src/libgpu/font.o \
	$(BUILD)/sces/lib/psyq/src/libgpu/sys.o \
	$(BUILD)/sces/lib/psyq/src/libgpu/sys_comm.o \
	$(BUILD)/sces/lib/psyq/src/libgpu/e03.o \
	$(BUILD)/sces/lib/psyq/src/libgpu/e04.o \
	$(BUILD)/sces/lib/psyq/src/libgte/msc00.o \
	$(BUILD)/sces/lib/psyq/src/libgte/reg13.o \
	$(BUILD)/sces/lib/psyq/src/libgte/patchgte.o \
	$(BUILD)/sces/src/sces/input/padinfo.o \
	$(BUILD)/sces/src/sces/input/padmode.o \
	$(BUILD)/sces/src/sces/input/padinit.o \
	$(BUILD)/sces/src/sces/input/padstop.o \
	$(BUILD)/sces/src/sces/input/padport.o \
	$(BUILD)/sces/src/sces/input/paddig.o \
	$(BUILD)/sces/src/common/input/padact.o \
	$(BUILD)/sces/src/sces/input/padana.o \
	$(BUILD)/sces/src/sces/input/padquit.o \
	$(BUILD)/sces/src/sces/input/paddev.o \
	$(BUILD)/sces/src/sces/input/padrel.o \
	$(BUILD)/sces/src/sces/input/padaev.o \
	$(BUILD)/sces/src/sces/input/padarel.o \
	$(BUILD)/sces/src/sces/input/padmask.o \
	$(BUILD)/sces/src/sces/input/padsel.o \
	$(BUILD)/sces/src/sces/input/padpoll.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padcom.o \
	$(BUILD)/sces/lib/psyq/src/libpad/pdent2.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padentry.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padmain.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padcmd.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padif.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padportd.o \
	$(BUILD)/sces/lib/psyq/src/libpad/padseqd.o \
	$(BUILD)/sces/lib/psyq/src/libpad/waitrc2.o \
	$(BUILD)/sces/lib/psyq/src/libpad/waitrc2_comm.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_crwa.o \
	$(BUILD)/sces/lib/psyq/src/libspu/spu.o \
	$(BUILD)/sces/lib/psyq/src/libspu/spu_comm.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_ini.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_m.o \
	$(BUILD)/sces/lib/psyq/src/libspu/zerobuf.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_rmp0.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_dcb.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_m_util.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssend.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssinit_c.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_i.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssinit.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssinit_comm.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssquit.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_q.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/sssattr.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_sca.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/sssmv.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssstart.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/sscall.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/cres.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/pause.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/play.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/midiread.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/miditime.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/next.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/replay.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ssstop.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/sssv.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/sstable.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/sstick.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/tempo.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ut_key.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ut_rdep.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_srmp.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_rmp2.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_sra.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ut_rev.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_sr.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ut_roff.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/ut_ron.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_aloc1.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_aloc2.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_doff.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_f.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_f_comm.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_g.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_g_comm.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_snv.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_sav.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_srv.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_sk.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_sva.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_n2p.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_gvex.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_init.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_m_init.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_it.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_n2p.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_no1.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_snc.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_nowof.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_nowon.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_seq.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vm_vsu.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vs_vab.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_m_f.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_m_int.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vs_vh2.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_m_m.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vs_vh.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vs_vtb.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_w.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_stsa.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_stm.o \
	$(BUILD)/sces/lib/psyq/src/libsnd/vs_vtc.o \
	$(BUILD)/sces/lib/psyq/src/libspu/s_itc.o \
	$(BUILD)/sces/lib/psyq/src/heap/heap.o \
	$(BUILD)/sces/lib/psyq/src/heap/heap_comm.o \
	$(BUILD)/sces/lib/psyq/src/heap/largest.o \
	$(BUILD)/sces/lib/psyq/src/libapi/c58.o \
	$(BUILD)/sces/lib/psyq/src/libapi/c68.o \
	$(BUILD)/sces/lib/psyq/src/libapi/c73.o \
	$(BUILD)/sces/lib/psyq/src/libapi/c114.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a07.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a08.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a09.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a10.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a11.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a12.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a13.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a23.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a24.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a25.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a36.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a37.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a91.o \
	$(BUILD)/sces/lib/psyq/src/libapi/l02.o \
	$(BUILD)/sces/lib/psyq/src/libapi/l03.o \
	$(BUILD)/sces/lib/psyq/src/libapi/l10.o \
	$(BUILD)/sces/lib/psyq/src/libapi/counter.o \
	$(BUILD)/sces/lib/psyq/src/libc2/ctype.o \
	$(BUILD)/sces/lib/psyq/src/libc2/bzero.o \
	$(BUILD)/sces/lib/psyq/src/libc/bcmp.o \
	$(BUILD)/sces/lib/psyq/src/libc2/memcpy.o \
	$(BUILD)/sces/lib/psyq/src/libc2/strcat.o \
	$(BUILD)/sces/lib/psyq/src/libc2/strcmp.o \
	$(BUILD)/sces/lib/psyq/src/libc2/strcpy.o \
	$(BUILD)/sces/lib/psyq/src/libc2/strlen.o \
	$(BUILD)/sces/lib/psyq/src/libc2/strncmp.o \
	$(BUILD)/sces/lib/psyq/src/libc2/printf.o \
	$(BUILD)/sces/lib/psyq/src/libc2/prnt.o \
	$(BUILD)/sces/lib/psyq/src/libc2/memchr.o \
	$(BUILD)/sces/lib/psyq/src/libc2/putchar.o \
	$(BUILD)/sces/lib/psyq/src/libapi/a53.o \
	$(BUILD)/sces/lib/psyq/src/libc2/sprintf.o \
	$(BUILD)/sces/lib/psyq/src/libc/memmove.o \
	$(BUILD)/sces/lib/psyq/src/libc2/puts.o \
	$(BUILD)/sces/lib/psyq/src/libc2/setjmp.o
# Its resources: the files in src/sces/data/ as array initialisers
# (tools/bin2c.py), which src/sces/resources.c includes.
sces_RESOURCES := $(patsubst %,$(BUILD)/sces/%.inc,$(wildcard src/sces/data/*))
$(BUILD)/sces/src/sces/data/%.inc: src/sces/data/% tools/bin2c.py
	@mkdir -p $(dir $@)
	$(PYTHON) tools/bin2c.py $< $@
$(BUILD)/sces/src/sces/resources.o: $(sces_RESOURCES)
$(BUILD)/sces/src/sces/resources.o: OBJ_CPPFLAGS := -I $(BUILD)/sces/src/sces
# The PS-X EXE header (tools/exe_header.py): the initial $sp and the region
# marker.
sces_STACK   := 0x801FFFF0
sces_MARKER  := Sony Computer Entertainment Inc. for Europe area

# LANGIMG.DAT: the objects in .text order, each object with only data after
# the one whose data comes before it in its section (tools/chunks.py check
# checks the chunks are all there, in config/langimg.yaml's order). The
# per-file data (from 0x800C46F0, $gp) is .sdata, the rest .data: cdaudio's,
# the -G0 files' and the PsyQ libraries' (from libsn SNMAIN's), before every
# .sdata. display's exception table is first in .text (.text.startup, above);
# libsn SNMAIN's table of the program's sections (PSYQ_LDSYMS, below) has the
# code from after it: the sound engine's first function.
langimg_LDSYMS := $(PSYQ_LDSYMS) --defsym=__psyq_text_start=SetCdVolume__9SndEngineiScSc
langimg_LOAD    := 0x80011800
langimg_ENTRY   := __SN_ENTRY_POINT
langimg_OBJECTS := \
	$(BUILD)/langimg/src/langimg/sndengine.o \
	$(BUILD)/langimg/src/langimg/sndlistener.o \
	$(BUILD)/langimg/src/langimg/sndworld.o \
	$(BUILD)/langimg/ctors.o \
	$(BUILD)/langimg/src/langimg/cdaudio.o \
	$(BUILD)/langimg/src/langimg/uilist.o \
	$(BUILD)/langimg/src/langimg/cname.o \
	$(BUILD)/langimg/src/langimg/cobjet.o \
	$(BUILD)/langimg/src/langimg/cobjettext.o \
	$(BUILD)/langimg/src/langimg/seq.o \
	$(BUILD)/langimg/src/langimg/dashboard.o \
	$(BUILD)/langimg/src/langimg/collision.o \
	$(BUILD)/langimg/src/langimg/track.o \
	$(BUILD)/langimg/src/langimg/frustum.o \
	$(BUILD)/langimg/src/langimg/particle.o \
	$(BUILD)/langimg/src/langimg/rider.o \
	$(BUILD)/langimg/src/langimg/vector3.o \
	$(BUILD)/langimg/src/langimg/motor.o \
	$(BUILD)/langimg/src/langimg/bike.o \
	$(BUILD)/langimg/src/langimg/cockpit.o \
	$(BUILD)/langimg/src/langimg/trackvis.o \
	$(BUILD)/langimg/src/langimg/crashbody.o \
	$(BUILD)/langimg/src/langimg/widget.o \
	$(BUILD)/langimg/src/langimg/scenepage.o \
	$(BUILD)/langimg/src/langimg/scene.o \
	$(BUILD)/langimg/src/langimg/scene_bind.o \
	$(BUILD)/langimg/src/langimg/scene_module.o \
	$(BUILD)/langimg/src/langimg/gamemenu.o \
	$(BUILD)/langimg/src/langimg/modulekeep.o \
	$(BUILD)/langimg/src/langimg/modulerunner.o \
	$(BUILD)/langimg/src/langimg/modulemenu.o \
	$(BUILD)/langimg/src/langimg/modulemr3.o \
	$(BUILD)/langimg/src/langimg/raceslots.o \
	$(BUILD)/langimg/src/langimg/racecamera.o \
	$(BUILD)/langimg/src/langimg/race.o \
	$(BUILD)/langimg/src/langimg/raceentry.o \
	$(BUILD)/langimg/src/langimg/mr3script.o \
	$(BUILD)/langimg/src/langimg/racedraw.o \
	$(BUILD)/langimg/src/langimg/raceframe.o \
	$(BUILD)/langimg/src/langimg/raceclock.o \
	$(BUILD)/langimg/src/langimg/racestep.o \
	$(BUILD)/langimg/src/langimg/racing.o \
	$(BUILD)/langimg/src/langimg/raceend.o \
	$(BUILD)/langimg/src/langimg/raceplaces.o \
	$(BUILD)/langimg/src/langimg/racesetup.o \
	$(BUILD)/langimg/src/langimg/racebikes.o \
	$(BUILD)/langimg/src/langimg/motobase.o \
	$(BUILD)/langimg/src/langimg/motoai.o \
	$(BUILD)/langimg/src/langimg/motorsetup.o \
	$(BUILD)/langimg/src/langimg/rumble.o \
	$(BUILD)/langimg/src/langimg/hud.o \
	$(BUILD)/langimg/src/langimg/ease.o \
	$(BUILD)/langimg/src/langimg/replayinput.o \
	$(BUILD)/langimg/src/langimg/sfx.o \
	$(BUILD)/langimg/src/langimg/scenesound.o \
	$(BUILD)/langimg/src/langimg/bikesound.o \
	$(BUILD)/langimg/src/langimg/replaypath.o \
	$(BUILD)/langimg/src/langimg/tracksections.o \
	$(BUILD)/langimg/src/langimg/traffic.o \
	$(BUILD)/langimg/src/langimg/canim.o \
	$(BUILD)/langimg/src/langimg/canimmove.o \
	$(BUILD)/langimg/src/langimg/canimside.o \
	$(BUILD)/langimg/src/langimg/canimvertex.o \
	$(BUILD)/langimg/src/langimg/sprite.o \
	$(BUILD)/langimg/src/langimg/camera.o \
	$(BUILD)/langimg/src/langimg/displaybase.o \
	$(BUILD)/langimg/src/langimg/displaytable.o \
	$(BUILD)/langimg/src/langimg/display.o \
	$(BUILD)/langimg/src/langimg/draw.o \
	$(BUILD)/langimg/src/langimg/draw_env.o \
	$(BUILD)/langimg/src/langimg/draw_colour.o \
	$(BUILD)/langimg/src/langimg/font.o \
	$(BUILD)/langimg/src/langimg/keytable.o \
	$(BUILD)/langimg/src/langimg/kerntable.o \
	$(BUILD)/langimg/src/langimg/mesh.o \
	$(BUILD)/langimg/src/langimg/shadow.o \
	$(BUILD)/langimg/src/langimg/racepanel.o \
	$(BUILD)/langimg/src/langimg/racehud.o \
	$(BUILD)/langimg/src/langimg/mapmarker.o \
	$(BUILD)/langimg/src/langimg/startlights.o \
	$(BUILD)/langimg/src/langimg/mr3pic.o \
	$(BUILD)/langimg/src/langimg/trackmap.o \
	$(BUILD)/langimg/src/langimg/workbuf.o \
	$(BUILD)/langimg/src/langimg/models.o \
	$(BUILD)/langimg/src/langimg/screenlist.o \
	$(BUILD)/langimg/src/langimg/otbufferbase.o \
	$(BUILD)/langimg/src/langimg/otbuffer.o \
	$(BUILD)/langimg/src/langimg/worldview.o \
	$(BUILD)/langimg/src/langimg/worldview_draw.o \
	$(BUILD)/langimg/src/langimg/worldview_cam.o \
	$(BUILD)/langimg/src/langimg/worldview_end.o \
	$(BUILD)/langimg/src/langimg/scenelayer.o \
	$(BUILD)/langimg/src/langimg/meshface.o \
	$(BUILD)/langimg/src/langimg/pose.o \
	$(BUILD)/langimg/src/langimg/animchannel.o \
	$(BUILD)/langimg/src/langimg/anim.o \
	$(BUILD)/langimg/src/langimg/render.o \
	$(BUILD)/langimg/src/langimg/render_vertex.o \
	$(BUILD)/langimg/src/langimg/render_world.o \
	$(BUILD)/langimg/src/langimg/screen.o \
	$(BUILD)/langimg/src/langimg/vrm.o \
	$(BUILD)/langimg/src/langimg/cd.o \
	$(BUILD)/langimg/src/langimg/bitstream.o \
	$(BUILD)/langimg/src/langimg/plane.o \
	$(BUILD)/langimg/src/langimg/script.o \
	$(BUILD)/langimg/src/langimg/matrix.o \
	$(BUILD)/langimg/src/langimg/quaternion.o \
	$(BUILD)/langimg/src/langimg/random.o \
	$(BUILD)/langimg/src/langimg/vecmath.o \
	$(BUILD)/langimg/src/langimg/main.o \
	$(BUILD)/langimg/src/langimg/menupages.o \
	$(BUILD)/langimg/src/langimg/cardpages.o \
	$(BUILD)/langimg/src/langimg/optionpages.o \
	$(BUILD)/langimg/src/langimg/worldpage.o \
	$(BUILD)/langimg/src/langimg/database.o \
	$(BUILD)/langimg/src/langimg/lzss.o \
	$(BUILD)/langimg/src/langimg/gamestate.o \
	$(BUILD)/langimg/src/langimg/loading.o \
	$(BUILD)/langimg/src/langimg/archive.o \
	$(BUILD)/langimg/src/langimg/memfill.o \
	$(BUILD)/langimg/src/langimg/memcard_sjis.o \
	$(BUILD)/langimg/src/langimg/memcard.o \
	$(BUILD)/langimg/src/langimg/memcard_requests.o \
	$(BUILD)/langimg/src/langimg/sdf.o \
	$(BUILD)/langimg/src/langimg/timer.o \
	$(BUILD)/langimg/src/langimg/strutil.o \
	$(BUILD)/langimg/src/langimg/vlc.o \
	$(BUILD)/langimg/src/langimg/helpers.o \
	$(BUILD)/langimg/lib/psyq/src/libsn/snmain.o \
	$(BUILD)/langimg/lib/psyq/src/libsn/op_dele.o \
	$(BUILD)/langimg/lib/psyq/src/libsn/op_new.o \
	$(BUILD)/langimg/lib/psyq/src/libsn/new_han.o \
	$(BUILD)/langimg/lib/psyq/src/libsn/op_vdel.o \
	$(BUILD)/langimg/lib/psyq/src/libsn/op_vnew.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/toc.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/event.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/sys.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/bios.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/bios_comm.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/iso9660.o \
	$(BUILD)/langimg/lib/psyq/src/libcd/cdread.o \
	$(BUILD)/langimg/lib/psyq/src/libpress/libpress.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/c171.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/c172.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a79.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a88.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/card.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a78.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a80.o \
	$(BUILD)/langimg/lib/psyq/src/libetc/vsync.o \
	$(BUILD)/langimg/lib/psyq/src/libetc/intr.o \
	$(BUILD)/langimg/lib/psyq/src/libetc/intr_vb.o \
	$(BUILD)/langimg/lib/psyq/src/libetc/intr_dma.o \
	$(BUILD)/langimg/lib/psyq/src/libetc/vmode.o \
	$(BUILD)/langimg/lib/psyq/src/libgpu/ext.o \
	$(BUILD)/langimg/lib/psyq/src/libgpu/font.o \
	$(BUILD)/langimg/lib/psyq/src/libgpu/sys.o \
	$(BUILD)/langimg/lib/psyq/src/libgpu/sys_comm.o \
	$(BUILD)/langimg/lib/psyq/src/libgte/msc00.o \
	$(BUILD)/langimg/lib/psyq/src/libgte/mtx_01.o \
	$(BUILD)/langimg/lib/psyq/src/libgte/reg13.o \
	$(BUILD)/langimg/lib/psyq/src/libgte/cstbl.o \
	$(BUILD)/langimg/lib/psyq/src/libgte/ratan.o \
	$(BUILD)/langimg/lib/psyq/src/libgte/patchgte.o \
	$(BUILD)/langimg/src/langimg/input/pad.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/c112.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/init.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a74.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a75.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/a76.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/patch.o \
	$(BUILD)/langimg/lib/psyq/src/libcard/end.o \
	$(BUILD)/langimg/src/common/input/padact.o \
	$(BUILD)/langimg/src/langimg/input/padana.o \
	$(BUILD)/langimg/src/langimg/input/padrel.o \
	$(BUILD)/langimg/src/langimg/input/padsel.o \
	$(BUILD)/langimg/src/langimg/input/padpoll.o \
	$(BUILD)/langimg/src/langimg/input/padtypes.o \
	$(BUILD)/langimg/src/langimg/input/padvib.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padcom.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padentry.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padmain.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padcmd.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padif.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padportd.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/padseqd.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/waitrc2.o \
	$(BUILD)/langimg/lib/psyq/src/libpad/waitrc2_comm.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_i.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_ini.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/spu.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/spu_comm.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_m.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/zerobuf.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_dcb.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_q.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_sr.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_m_util.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_srv.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_sav.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_crwa.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_sk.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_w.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_stsa.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_stm.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_itc.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_splv.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/sr_gaks.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/sn_sva.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_n2p.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_scmv.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_sccv.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_sccm.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_srmt.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_sra.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_srmd.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_rmp0.o \
	$(BUILD)/langimg/lib/psyq/src/libspu/s_rmp2.o \
	$(BUILD)/langimg/lib/psyq/src/heap/heap.o \
	$(BUILD)/langimg/lib/psyq/src/heap/heap_comm.o \
	$(BUILD)/langimg/lib/psyq/src/heap/calloc.o \
	$(BUILD)/langimg/lib/psyq/src/heap/largest.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/c58.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/c68.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/c73.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/c114.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a07.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a08.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a09.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a10.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a11.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a12.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a13.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a23.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a24.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a25.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a36.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a37.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a39.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a50.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a51.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a52.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a53.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a54.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a65.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a67.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a69.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a91.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/l02.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/l03.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/l10.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/first.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/a66.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/pad.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/chclrpad.o \
	$(BUILD)/langimg/lib/psyq/src/libapi/patch.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/atoi.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/bzero.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/ctype.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/tolower.o \
	$(BUILD)/langimg/lib/psyq/src/libc/bcmp.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/memcpy.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/memset.o \
	$(BUILD)/langimg/lib/psyq/src/libc/qsort.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/rand.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/strcat.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/strcmp.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/strcpy.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/strlen.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/strncmp.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/strncpy.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/todigit.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/sprintf.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/memchr.o \
	$(BUILD)/langimg/lib/psyq/src/libc/memmove.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/puts.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/putchar.o \
	$(BUILD)/langimg/lib/psyq/src/libc2/setjmp.o
# Its 16-byte header (tools/exe_header.py) ends with a word whose meaning
# isn't known.
langimg_WORD    := 0x0009F720

# Objects are rebuilt when the compile flags change (NON_MATCHING=1 and back).
FLAGS_STAMP := $(BUILD)/flags.txt
FLAGS_NOW   := $(CPPFLAGS) $(langimg_DEFINES) $(sces_DEFINES) $(CC1FLAGS) $(PSYQ_CFLAGS) $(CXXFLAGS) $(MASPSXFLAGS) $(langimg_G) $(sces_G) $(langimg_MASPSXFLAGS) $(sces_MASPSXFLAGS) $(langimg_CFLAGS) $(langimg_G0_CFLAGS) $(sces_CFLAGS) $(foreach c,$(CHUNK_SETTINGS),$(c):$($(c)_GCC):$($(c)_CFLAGS):$($(c)_G):$($(c)_MASPSXFLAGS):$($(c)_SMALL))
$(shell mkdir -p $(BUILD); echo '$(FLAGS_NOW)' | cmp -s - $(FLAGS_STAMP) || echo '$(FLAGS_NOW)' > $(FLAGS_STAMP))

#### Rules ####

.PHONY: setup build compare objects shift debug clean

COMPILERS := $(sort $(foreach t,$(TARGETS),$($(t)_GCC)))

setup: $(foreach v,$(COMPILERS),$(call gcc_dir,$(v))/cc1) $(PSYQ_CC1) $(PSYQ_CC1_281) tools/maspsx/maspsx.py

$(PSYQ_CC1):
	tools/get_compiler.sh psyq-gnu $(PSYQ_GNU)

tools/gcc-%/cc1:
	tools/get_compiler.sh $* tools/gcc-$*

tools/maspsx/maspsx.py:
	git submodule update --init tools/maspsx

# Both executables built and compared with the originals' hashes.
compare: build
	sha1sum -c config/checksums.sha1

# The style checks in one go (CONTRIBUTING.md, "Code style"): the formatting,
# then every file compiled again from clean, warnings being errors, and both
# executables compared.
.PHONY: check
check:
	$(PYTHON) tools/format.py --check
	$(PYTHON) tools/asm_count.py --check
	$(MAKE) clean
	$(MAKE) compare

build: $(foreach t,$(TARGETS),$($(t)_BIN) $($(t)_SYM))

# The same build with -g: cc1's line numbers go into the objects and the ELFs
# (.debug_line, which gdb and addr2line read), and no byte of the
# executables changes (the comparison checks it). Only line numbers: the
# types and variables cc1 writes for -g are ECOFF stabs (.def), which as
# drops for ELF, and -gstabs crashes GCC 2.95.2. Every object is rebuilt
# (the flags changed), and again by the next plain make.
debug:
	$(MAKE) DEBUGFLAGS=-g compare

# Every source file compiled, without linking: what CI checks when it has
# no copy of the game.
# The PsyQ modules (docs/libraries.md): each library's modules are objects
# of their own, which <target>_OBJECTS lists in link order, from
# lib/psyq/src/<library>/: C or hand-written assembly (Sony's BIOS call
# stubs, libsn's startup, ...: <module>.s); and with them, by the same
# rules, the game's pad layer, src/<target>/input/ and src/common/input/
# (INPUT_MODULES, above).
psyq_objects = $(filter $(BUILD)/$(1)/lib/psyq/% $(BUILD)/$(1)/src/$(1)/input/% $(BUILD)/$(1)/src/common/input/%,$($(1)_OBJECTS))
LIB_MODULES_S := $(foreach t,$(TARGETS),$(foreach o,$(call psyq_objects,$(t)),$(if $(wildcard $(o:$(BUILD)/$(t)/%.o=%.s)),$(o))))
LIB_MODULES_CPP := $(foreach t,$(TARGETS),$(foreach o,$(call psyq_objects,$(t)),$(if $(wildcard $(o:$(BUILD)/$(t)/%.o=%.cpp)),$(o))))
LIB_MODULES_C := $(filter-out $(LIB_MODULES_S) $(LIB_MODULES_CPP),$(foreach t,$(TARGETS),$(call psyq_objects,$(t))))
LIB_MODULES := $(LIB_MODULES_C) $(LIB_MODULES_CPP) $(LIB_MODULES_S)
SRC_OBJECTS := $(foreach t,$(TARGETS),$(patsubst %,$(BUILD)/$(t)/%.o,$(basename $(wildcard src/$(t)/*.c src/$(t)/*.cpp)))) $(LIB_MODULES)
objects: $(SRC_OBJECTS)

# The shift test (docs/decomp.md, "Shifting"): relinks the objects with
# padding inserted and lists what still sits at a fixed address.
shift: build
	CROSS=$(CROSS) $(PYTHON) tools/shift_test.py

# The disc image (docs/disc.md, "Building the disc"): the two executables
# built here, every other file and sector taken from your copy of the game
# (DISC: its .cue, or a directory holding one), then the tracks compared with
# the original's. Not part of the default goal: nothing else needs the disc.
DISC ?= iso
.PHONY: disc
disc: compare
	$(PYTHON) tools/build_disc.py '$(DISC)' $(BUILD)/disc $(BUILD)/sces.bin $(BUILD)/langimg.bin
	sha1sum -c config/disc.sha1

clean:
	rm -rf $(BUILD)

# Keep every intermediate file: the ELFs (tools/diff_func.py and
# tools/chunks.py read them).
.SECONDARY:

# Each executable: the objects in link order, with ld's default script (see
# sces_OBJECTS). -N keeps .data right after .rodata (no page alignment).
# The game's $gp is the start of its small data, as psylink set it: gp.ld
# (inserted into ld's default script) moves ld's _gp there.
$(BUILD)/langimg.elf: $(langimg_OBJECTS) src/langimg/gp.ld
	$(LD) -EL -N -Ttext=$(langimg_LOAD) -e $(langimg_ENTRY) --no-warn-rwx-segments -Map $(@:.elf=.map) $(langimg_LDSYMS) -o $@ $(langimg_OBJECTS) src/langimg/gp.ld

$(BUILD)/sces.elf: $(sces_OBJECTS)
	$(LD) -EL -N -Ttext=$(sces_LOAD) -e $(sces_ENTRY) --no-warn-rwx-segments -Map $(@:.elf=.map) $(sces_LDSYMS) -o $@ $(sces_OBJECTS)

# The symbols of each executable, one per line, `<address> <name>` in
# address order (hex, no 0x): every function and variable the ELF defines,
# the static ones too, but not ld's absolute symbols (sizes, the --defsyms'
# lengths). The build is byte for byte the original, so these are the
# original's addresses: for an emulator's debugger, Ghidra or any tool that
# reads a symbol list (the ELF and the link map, <target>.map, have them too).
$(BUILD)/%.sym: $(BUILD)/%.elf
	LC_ALL=C $(NM) -n --defined-only $< | awk '$$2 !~ /^[aAN]$$/ { print $$1, $$3 }' > $@

# LANGIMG.DAT: the 16-byte header, written from the ELF (it isn't linked),
# then the image: what ld loads (.text, .rodata, .data, .sdata), in whole
# 2 KB sectors.
$(BUILD)/langimg.bin: $(BUILD)/langimg.elf tools/exe_header.py
	$(OBJCOPY) -O binary -j .text -j .rodata -j .data -j .sdata $< $(@:.bin=.img)
	$(PYTHON) tools/exe_header.py dat $< $(@:.bin=.img) $@ --word $(langimg_WORD)

# SCES_030.37: the PS-X EXE header, written from the ELF (it isn't linked),
# then the image: what ld loads (.text, .rodata, .data and libsn's small data,
# .sdata), in whole 2 KB sectors.
$(BUILD)/sces.bin: $(BUILD)/sces.elf tools/exe_header.py
	$(OBJCOPY) -O binary -j .text -j .rodata -j .data -j .sdata $< $(@:.bin=.img)
	$(PYTHON) tools/exe_header.py psx-exe $< $(@:.bin=.img) $@ --stack $(sces_STACK) --marker '$(sces_MARKER)'

# __GNUC_MINOR__ of a target's compiler (95, 91).
gcc_minor = -D__GNUC_MINOR__=$(word 2,$(subst ., ,$(1)))

# What as includes (the INCLUDE_ASM .s files, macro.inc): as writes it
# (--MD <object>.as), and this makes it <object>.as.d with an empty rule for
# each file, so that one deleted (its function decompiled) isn't an error.
AS_MD   = --MD $(1:.o=.as)
as_deps = { cat $(1:.o=.as); tr -s ' \\' '\n\n' < $(1:.o=.as) | grep . | tail -n +2 | sed 's/$$/:/'; } > $(1:.o=.as.d)

# Objects of each target live under build/<target>/.
# OBJ_GCC, OBJ_CFLAGS, OBJ_G and OBJ_MASPSXFLAGS are each object's compiler
# and flags (OBJ_CPPFLAGS: a C object's own include paths, set on it alone): its target's or its chunk's
# (<target>.<chunk>_*).
define target_rules
$(BUILD)/$(1)/%.o: OBJ_GCC = $($(1)_GCC)
$(BUILD)/$(1)/%.o: OBJ_CFLAGS = $($(1)_CFLAGS)
$(BUILD)/$(1)/%.o: OBJ_G = $($(1)_G)
$(BUILD)/$(1)/%.o: OBJ_MASPSXFLAGS = $(MASPSXFLAGS)

$(BUILD)/$(1)/%.o: %.s
	@mkdir -p $$(dir $$@)
	$(AS) $(ASFLAGS) $$(call AS_MD,$$@) -o $$@ $$<
	@$$(call as_deps,$$@)
	$(ALIGN4) $$@

# The constructor lists (docs/decomp.md, "The constructor lists"): written
# from the other objects' static initializers and finalizers, in link order,
# so they follow the sources.
$(BUILD)/$(1)/ctors.s: $$(filter-out $(BUILD)/$(1)/ctors.o,$$($(1)_OBJECTS)) tools/ctors.py
	$(PYTHON) tools/ctors.py $$@ $$(filter-out $(BUILD)/$(1)/ctors.o,$$($(1)_OBJECTS))

$(BUILD)/$(1)/ctors.o: $(BUILD)/$(1)/ctors.s
	$(AS) $(ASFLAGS) -o $$@ $$<
	$(ALIGN4) $$@

# C and C++: preprocess, compile, fix up with maspsx (PsyQ's assembler
# behaviour), assemble. cpp writes the header dependencies (<object>.d),
# as the INCLUDE_ASM ones (<object>.as.d).
$(BUILD)/$(1)/%.o: %.cpp $(call gcc_dir,$($(1)_GCC))/cc1 $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(call gcc_dir,$$(OBJ_GCC))/cpp $(CPPFLAGS) $($(1)_DEFINES) $$(call gcc_minor,$$(OBJ_GCC)) -MD $$(@:.o=.d) -lang-c++ -D__cplusplus -D__GNUG__=2 -D_LANGUAGE_C_PLUS_PLUS $$< | $$(call gcc_dir,$$(OBJ_GCC))/cc1plus $(CC1FLAGS) -G$$(OBJ_G) $(CXXFLAGS) $$(OBJ_CFLAGS) | $(MASPSX) $$(OBJ_MASPSXFLAGS) $$($(1)_MASPSXFLAGS) -G$$(OBJ_G) | $(AS) $(ASFLAGS) $$(call AS_MD,$$@) -o $$@
	@$$(call as_deps,$$@)
	$(ALIGN_CC) $$(OBJ_OBJCOPY) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)

$(BUILD)/$(1)/%.o: %.c $(call gcc_dir,$($(1)_GCC))/cc1 $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(call gcc_dir,$$(OBJ_GCC))/cpp $(CPPFLAGS) $($(1)_DEFINES) $$(OBJ_CPPFLAGS) $$(call gcc_minor,$$(OBJ_GCC)) -MD $$(@:.o=.d) $$< | $$(call gcc_dir,$$(OBJ_GCC))/cc1 $(CC1FLAGS) -G$$(OBJ_G) $$(OBJ_CFLAGS) | $(MASPSX) $$(OBJ_MASPSXFLAGS) $$($(1)_MASPSXFLAGS) -G$$(OBJ_G) | $(AS) $(ASFLAGS) $$(call AS_MD,$$@) -o $$@
	@$$(call as_deps,$$@)
	$(ALIGN_CC) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)
endef
$(foreach t,$(TARGETS),$(eval $(call target_rules,$(t))))

# The PsyQ modules written in C.
define module_rules
$(filter $(BUILD)/$(1)/%,$(LIB_MODULES_C)): $(BUILD)/$(1)/%.o: %.c $(PSYQ_CC1) $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(if $$(MODULE_GCC),$$(call gcc_dir,$$(MODULE_GCC))/cpp $(CPPFLAGS) $($(1)_DEFINES) $$(call gcc_minor,$$(MODULE_GCC)) -MD $$(@:.o=.d) $$< | $$(call gcc_dir,$$(MODULE_GCC))/cc1 $(CC1FLAGS) $$(MODULE_CFLAGS) | $(MASPSX) $(MASPSXFLAGS) -G0 | $(AS) $(ASFLAGS) -o $$@,$(PSYQ_CPP) $(CPPFLAGS) $($(1)_DEFINES) -D__GNUC_MINOR__=7 -DVERSION=$$(PSYQ_VERSION) -MD $$(@:.o=.d) $$< | $$(or $$(MODULE_CC1),$(PSYQ_CC1)) -quiet $(PSYQ_CFLAGS) $$(MODULE_CFLAGS) $$(if $$(MODULE_MASPSX),| $(MASPSX) $$(MODULE_MASPSX) -G0 | $(AS) $(ASFLAGS) -o $$@,$$(if $$(filter $(PSYQ_CC1) $(PSYQ_CC1_PRE),$$(or $$(MODULE_CC1),$(PSYQ_CC1))),| cat - lib/psyq/pad16.s) | $(PSYQ_AS) -EL -G 0 $$(if $$(PSYQ_TEXT_PAD),--defsym psyq_text_pad=$$(PSYQ_TEXT_PAD)) -I include -o $$@))
	$(OBJCOPY) -R .mdebug --set-section-alignment .rdata=4 $$@
	$(ALIGN4) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)

# The ones in C++ (the pad layer): MODULE_GCC's cpp and cc1plus, maspsx
# with --space-to-bss (cc1plus writes an uninitialized global as .space in
# .data; the original's are .bss).
$(filter $(BUILD)/$(1)/%,$(LIB_MODULES_CPP)): $(BUILD)/$(1)/%.o: %.cpp $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(call gcc_dir,$$(MODULE_GCC))/cpp $(CPPFLAGS) $($(1)_DEFINES) $$(call gcc_minor,$$(MODULE_GCC)) -MD $$(@:.o=.d) -lang-c++ -D__cplusplus -D__GNUG__=2 -D_LANGUAGE_C_PLUS_PLUS $$< | $$(call gcc_dir,$$(MODULE_GCC))/cc1plus $(CC1FLAGS) $(CXXFLAGS) $$(MODULE_CFLAGS) | $(MASPSX) $(MASPSXFLAGS) --space-to-bss -G0 | $(AS) $(ASFLAGS) -o $$@
	$(OBJCOPY) -R .mdebug --set-section-alignment .rdata=4 $$@
	$(ALIGN4) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)

# The hand-written ones: Sony's cpp (VERSION the release's, PSYQ_VERSION) and
# binutils 2.8's as, as psy-q-decomp assembles them.
$(filter $(BUILD)/$(1)/%,$(LIB_MODULES_S)): $(BUILD)/$(1)/%.o: %.s $(PSYQ_CC1) $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$(PSYQ_CPP) -lang-asm -undef $(CPPFLAGS) -D_LANGUAGE_ASSEMBLY -DVERSION=$$(PSYQ_VERSION) -MD $$(@:.o=.d) $$< | $(PSYQ_AS) -EL -G 0 -o $$@
	$(OBJCOPY) -R .mdebug $$@
	$(ALIGN4) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)

endef
$(foreach t,$(TARGETS),$(eval $(call module_rules,$(t))))
# A chunk's own settings, on its object's exact path (which wins over the
# patterns above).
chunk_objects = $(foreach s,$(wildcard src/$(1)/$(2).c src/$(1)/$(2).cpp),$(BUILD)/$(1)/$(basename $(s)).o)
$(foreach c,$(CHUNK_SETTINGS),$(foreach v,GCC CFLAGS G MASPSXFLAGS,\
  $(if $(filter-out undefined,$(origin $(c)_$(v))),$(foreach o,$(call chunk_objects,$(word 1,$(subst ., ,$(c))),$(word 2,$(subst ., ,$(c)))),\
    $(eval $(o): OBJ_$(v) = $($(c)_$(v)))))))

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
