# Matching decompilation build (see docs/decomp.md).
#
#   make setup    fetch the compilers (GCC 2.95.2 and 2.91.66 for the PlayStation, and the
#                 GNU toolchain of Sony's libraries) and maspsx
#   make split    re-run splat after config changes (needs the originals in extracted/)
#   make          build and compare against the originals
#   make objects  just compile src/ and lib/ (no linking)
#   make sdk      also link Sony's PsyQ objects in place of the library asm they
#                 match, and compare that (needs tools/fetch_psyq.sh first)
#   make shift    link again with padding early in .text, .data and .bss and
#                 report every address that didn't move (tools/shift_test.py)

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
PYTHON   := python3
MASPSX   := $(PYTHON) tools/maspsx_plus.py
SPLAT    := $(PYTHON) -m splat split

# Each executable has its own compiler (docs/decomp.md): the game GCC 2.95.2,
# the boot executable GCC 2.91.66 (egcs 1.1.2), both PlayStation builds.
langimg_GCC := 2.95.2-psx
sces_GCC    := 2.91.66-psx
gcc_dir      = tools/gcc-$(1)

# Small data in $gp-relative sections: up to 8 bytes in the game, none in
# the boot executable (it never uses $gp).
langimg_G   := 8
sces_G      := 0

# maspsx's flags for every object of a target compiled with it, after the
# object's own (tools/maspsx_plus.py; docs/decomp.md, "Linking"). The game:
# $gp at the start of its small data, 0x7FF0 below ld's _gp, and each
# file's data in the small data (.sdata), but the CD audio library's and the
# -G0 files', which come before it (.data).
langimg_MASPSXFLAGS := --gp-bias=0x7FF0 --data-as-sdata
build/langimg/lib/cdaudio/langimg/chunk_01b.o: langimg_MASPSXFLAGS := --gp-bias=0x7FF0
# The game's -G0 files (no $gp in their code: the rumble's, the frame's, the
# game state's, the CD reader's, the memory card's, the timer's): their data
# .data, in link order before the libraries', their uninitialized globals
# .bss (docs/data_map.md, ".bss").
langimg_G0_FILES := chunk_44b chunk_52 chunk_71b chunk_72d chunk_72b chunk_72c chunk_73 chunk_74b
$(foreach c,$(langimg_G0_FILES),build/langimg/src/langimg/$(c).o): langimg_MASPSXFLAGS := --gp-bias=0x7FF0 --space-to-bss
$(foreach c,$(langimg_G0_FILES),$(eval langimg.$(c)_G := 0))

# Per-target compiler flags. The boot executable's compiler had signed plain
# char (the MIPS default); decompals' builds default to unsigned.
langimg_CFLAGS := -mno-split-addresses
sces_CFLAGS    := -fsigned-char

# Libraries (lib/<name>/<target>/, docs/libraries.md) built with another
# compiler or flags than the rest of their target (a setting that's set,
# even to nothing, replaces the target's): LIB_<name>_GCC, LIB_<name>_CFLAGS,
# LIB_<name>_G (-G), and maspsx's flags from LIB_<name>_MASPSXFLAGS.
LIBS             := $(notdir $(wildcard lib/*))
# The game's sound engine: GCC 2.91.66, divisions without checks, and its
# arrays small data to cc1 (-G1024 there; maspsx keeps -G8): an la then costs
# what an addiu does, so CSE leaves each field's address its own la; and every
# loop invariant hoisted (-fmove-all-movables, func_800131D0).
LIB_sound_GCC    := 2.91.66-psx
LIB_sound_CFLAGS := -mno-split-addresses -G1024 -fmove-all-movables
LIB_sound_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks
# The game's CD audio: GCC 2.91.66, split addresses, no $gp.
LIB_cdaudio_GCC    := 2.91.66-psx
LIB_cdaudio_CFLAGS :=
LIB_cdaudio_G      := 0

# Sony's PsyQ libraries: the modules no SDK release has, decompiled
# (lib/psyq/<target>/<library>/<module>.c, included by the chunk they're in),
# are built with the GNU toolchain Sony built them with, cygnus-2.7.2-970404's
# cpp and cc1 and binutils 2.8's as, without maspsx (that as filled the delay
# slots itself). PSYQ_CFLAGS are cc1's; a module's own go in its object's
# MODULE_CFLAGS (build/<target>/lib/psyq/<target>/<library>/<module>.o: MODULE_CFLAGS := ...),
# and one built with the tarball's other cc1 (PSYQ_CC1_PRE) names it in MODULE_CC1.
PSYQ_GNU    := tools/gcc-psyq-gnu
PSYQ_CPP    := $(PSYQ_GNU)/gcc-cygnus-2.7.2-970404/cpp
PSYQ_CC1    := $(PSYQ_GNU)/gcc-cygnus-2.7.2-970404/cc1
PSYQ_CC1_PRE := $(PSYQ_GNU)/gcc-cygnus-2.7.2-pre970318/cc1
PSYQ_AS     := $(PSYQ_GNU)/binutils-2.8-970404-elf/as
PSYQ_CFLAGS := -O2 -G0 -fsigned-char
# libcd's CDREAD with cygnus-2.7.2-pre970318's cc1, as psy-q-decomp builds 4.3's
# libcd BIOS, SYS, EVENT and CDREAD2 with: 970404's copies the first of
# CdControl(CdlPause, NULL, NULL)'s zeros into the second (cd_read_retry).
build/langimg/lib/psyq/langimg/libcd/cdread.o build/sces/lib/psyq/sces/libcd/cdread.o: MODULE_CC1 := $(PSYQ_CC1_PRE)
# A module of a library built with one of the executables' compilers instead
# (tools/gcc-<MODULE_GCC>, its cc1 given MODULE_CFLAGS, then maspsx): the
# developers' pad and memory card layer (lib/psyq/<target>/input/, not Sony's
# code), with the boot executable's GCC 2.91.66, -G0 and signed char.
INPUT_MODULES := $(foreach f,$(wildcard lib/psyq/*/input/*.c),build/$(word 3,$(subst /, ,$(f)))/$(f:.c=.o))
$(INPUT_MODULES): MODULE_GCC := 2.91.66-psx
$(INPUT_MODULES): MODULE_CFLAGS := -G0 -fsigned-char
# But the wrappers of PadStartCom and PadStopCom (padcom), with Sony's GNU
# toolchain as the rest here: 2.91.66 and 2.8.1 put their $$sp restore in the
# jr's delay slot, that as before the jr.
INPUT_GNU := build/langimg/lib/psyq/langimg/input/padcom.o build/sces/lib/psyq/sces/input/padcom.o
$(INPUT_GNU): MODULE_GCC :=
$(INPUT_GNU): MODULE_CFLAGS :=
# The heap (InitHeap, malloc, free, ...; no SDK release has it) with GCC 2.8.1's
# cc1: split addresses, which 2.7.2 hasn't, and 2.7.2's loop optimizer, which
# 2.9x's isn't (docs/libraries.md).
PSYQ_CC1_281 := tools/gcc-2.8.1-psx/cc1
HEAP_MODULES := build/langimg/lib/psyq/langimg/heap/heap.o build/langimg/lib/psyq/langimg/heap/calloc.o \
                build/sces/lib/psyq/sces/heap/heap.o
$(HEAP_MODULES): MODULE_CC1 := $(PSYQ_CC1_281)
$(HEAP_MODULES): $(PSYQ_CC1_281)
# The boot executable's copy of the pad layer (but its padcom) is an older
# build than the game's: GCC 2.8.1 and maspsx (docs/libraries.md, "input").
# 2.91.66 allocates its registers otherwise, folds a field's offset into the
# symbol and makes a pointer per field in its loops; Sony's as puts a load's
# nop before a loop's label where the original has it after.
INPUT_281 := $(filter-out $(INPUT_GNU),$(filter build/sces/%,$(INPUT_MODULES)))
$(INPUT_281): MODULE_GCC := 2.8.1-psx
$(INPUT_281): $(PSYQ_CC1_281)
# But the largest free block, an object of its own, with GCC 2.95.2's cc1 and
# -fno-schedule-insns2: 2.8.1 folds _ramsize + 0x80000000 into a subu.
HEAP_LARGEST := build/langimg/lib/psyq/langimg/heap/largest.o build/sces/lib/psyq/sces/heap/largest.o
$(HEAP_LARGEST): MODULE_CC1 := $(call gcc_dir,2.95.2-psx)/cc1
$(HEAP_LARGEST): MODULE_CFLAGS := -fno-schedule-insns2
$(HEAP_LARGEST): $(call gcc_dir,2.95.2-psx)/cc1

# A chunk built unlike the rest of its library (another source file with
# other options): <target>.<chunk>_GCC, _CFLAGS, _G and _MASPSXFLAGS replace
# its library's or target's, the same way.
# The sound engine's note code (chunk_00b) with split addresses (docs/libraries.md).
langimg.chunk_00b_CFLAGS := -G1024 -fmove-all-movables
langimg.chunk_01_G := 0
langimg.chunk_01_CFLAGS := $(LIB_sound_CFLAGS) -fwritable-strings
langimg.chunk_01_MASPSXFLAGS = $(LIB_sound_MASPSXFLAGS)
# The game's code built with GCC 2.91.66 (its classes are 2.95.2's).
langimg.chunk_02_GCC  := 2.91.66-psx
langimg.chunk_02_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_02_MASPSXFLAGS = $(MASPSXFLAGS) --small-externs=
langimg.chunk_02b_GCC := 2.91.66-psx
langimg.chunk_02b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCobjetAngleLast,gCobjetMatrixDepth
langimg.chunk_02c_GCC := 2.91.66-psx
langimg.chunk_02c_CFLAGS := -msplit-addresses
langimg.chunk_02c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCobjetAngleLast
langimg.chunk_02d_GCC := 2.91.66-psx
langimg.chunk_02d_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCobjetAngleLast,gCobjetMatrixDepth
langimg.chunk_03_GCC  := 2.91.66-psx
langimg.chunk_03_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_03_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C4988,D_800CA778
langimg.chunk_04_GCC  := 2.91.66-psx
langimg.chunk_04_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_04_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_05_GCC  := 2.91.66-psx
langimg.chunk_05_CFLAGS := -fmove-all-movables
langimg.chunk_05_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_06_GCC  := 2.91.66-psx
langimg.chunk_06_CFLAGS := -fmove-all-movables
langimg.chunk_06_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gRandomFractionNext,gFrustumRefs
langimg.chunk_07_GCC  := 2.91.66-psx
langimg.chunk_07_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_07b_GCC  := 2.91.66-psx
# chunk_07b with split addresses: SkidMarksDrawSeen has D_800CC0E8's lui %hi and its %lo in two registers.
langimg.chunk_07b_CFLAGS := -msplit-addresses
langimg.chunk_07b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_07c_GCC  := 2.91.66-psx
langimg.chunk_07c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gRandomFractionsRefs
langimg.chunk_08_GCC  := 2.91.66-psx
# chunk_08 with split addresses: RiderAnimRide loads gSinCosTable as lui %hi and addiu %lo apart.
langimg.chunk_08_CFLAGS :=
langimg.chunk_08_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_09_GCC  := 2.91.66-psx
langimg.chunk_09_CFLAGS := -mno-split-addresses -fmove-all-movables
langimg.chunk_09_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_10_GCC  := 2.91.66-psx
langimg.chunk_10_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_11_GCC  := 2.91.66-psx
# chunk_11 with split addresses: MotoSpeedTimers has a lui %hi into $v0 and its addiu %lo apart.
langimg.chunk_11_CFLAGS := -fwritable-strings
langimg.chunk_11_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_12_GCC  := 2.91.66-psx
langimg.chunk_12_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_12b_GCC  := 2.91.66-psx
langimg.chunk_12b_CFLAGS := -fno-gcse
langimg.chunk_12b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_12c_GCC  := 2.91.66-psx
langimg.chunk_12c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_23_GCC  := 2.91.66-psx
langimg.chunk_23_CFLAGS := -fwritable-strings
langimg.chunk_23_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_45b_GCC  := 2.91.66-psx
langimg.chunk_45b_CFLAGS := -fno-gcse
langimg.chunk_45b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gReplayDesyncs,gSceneSounds,D_800C7F2C,D_800C7F2D,D_800C7F2E,gHudTextItems,gHudSpriteUsers,gHudUsers,gSfxRaceKind,gSfxTrack,gSfxBike
langimg.chunk_45c_GCC  := 2.91.66-psx
langimg.chunk_45c_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_45c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gReplayDesyncs,gSceneSounds,D_800C7F2C,D_800C7F2D,D_800C7F2E,gHudTextItems,gHudSpriteUsers,gHudUsers,gSfxRaceKind,gSfxTrack,gSfxBike,gSceneSoundPlayer,D_800C8388,gSndWorldUsers,gBikeSoundsUsers
langimg.chunk_72_GCC  := 2.91.66-psx
langimg.chunk_72_CFLAGS := -fmove-all-movables
langimg.chunk_72_MASPSXFLAGS = $(MASPSXFLAGS) --small-externs=gSpinnerSize,gSpinnerStep,D_800C9F30,D_800C9F34
langimg.chunk_72d_GCC  := 2.91.66-psx
langimg.chunk_72d_CFLAGS := -fmove-all-movables
langimg.chunk_72d_MASPSXFLAGS = $(MASPSXFLAGS)
langimg.chunk_72e_GCC  := 2.91.66-psx
langimg.chunk_72e_CFLAGS := -fmove-all-movables
langimg.chunk_72e_MASPSXFLAGS = $(MASPSXFLAGS) --small-externs=D_800C9F34
langimg.chunk_72b_GCC  := 2.91.66-psx
langimg.chunk_72b_CFLAGS := -fmove-all-movables -fno-cse-follow-jumps -fno-cse-skip-blocks
langimg.chunk_72b_MASPSXFLAGS = $(MASPSXFLAGS) --small-externs=gSpinnerSize,gSpinnerStep,D_800C9F30,D_800C9F34
langimg.chunk_72c_GCC  := 2.91.66-psx
langimg.chunk_72c_CFLAGS := -fmove-all-movables
langimg.chunk_72c_MASPSXFLAGS = $(MASPSXFLAGS) --small-externs=gSpinnerSize,gSpinnerStep,D_800C9F30,D_800C9F34
langimg.chunk_71_GCC  := 2.91.66-psx
langimg.chunk_71_CFLAGS := -fno-cse-follow-jumps
langimg.chunk_71_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gSndPreview,gSndPreviewStopTime,gSndPreviewOn,gSndPreviewMaster,gDbFileName,gSndPreviewVolume,D_800CBF20
langimg.chunk_71b_GCC  := 2.91.66-psx
langimg.chunk_71b_CFLAGS := -fno-cse-follow-jumps -fmove-all-movables
langimg.chunk_71b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks
langimg.chunk_60_GCC  := 2.91.66-psx
langimg.chunk_60_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_60_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gPacketStart,gPacketNext,D_800C8C74,gPacketSize,D_800C8D2C,D_800C8D30,D_800C8D31
langimg.chunk_60b_GCC  := 2.91.66-psx
langimg.chunk_60b_CFLAGS := -fmove-all-movables
langimg.chunk_60b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gPacketStart,gPacketNext,D_800C8C74,gPacketSize,D_800C8D2C,D_800C8D30,D_800C8D31
langimg.chunk_60c_GCC  := 2.91.66-psx
langimg.chunk_60c_CFLAGS := -fmove-all-movables
langimg.chunk_60c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gPacketStart,gPacketNext,D_800C8C74,gPacketSize,D_800C8D2C,D_800C8D30,D_800C8D31
langimg.chunk_51_GCC  := 2.91.66-psx
langimg.chunk_51_CFLAGS := -fexceptions
langimg.chunk_51_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --no-frame-info --small-externs=D_800C885C,D_800C885D,D_800C8860,D_800C8861,D_800C8862,D_800C8868,D_800C8870,gDisplayTableRefs
# Its exception table (.gcc_except_table) isn't linked: the original's copy is
# the 8 words at the start of .text (asm/langimg/text_table.s). It goes from
# the object (OBJ_REMOVE: objcopy options), as ld's own script would put it
# between .rodata and .data.
build/langimg/src/langimg/chunk_51.o: OBJ_REMOVE := --remove-section=.gcc_except_table
langimg.chunk_44_GCC  := 2.91.66-psx
langimg.chunk_44_CFLAGS := -fmove-all-movables
langimg.chunk_44_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gHudTextItems
langimg.chunk_44b_GCC  := 2.91.66-psx
langimg.chunk_44b_CFLAGS := -fmove-all-movables
langimg.chunk_44b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks
langimg.hud_GCC  := 2.91.66-psx
langimg.hud_CFLAGS := -fmove-all-movables
langimg.hud_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gReplayDesyncs,gSceneSounds,D_800C7F2C,D_800C7F2D,D_800C7F2E,gHudTextItems,gHudSpriteUsers,gHudUsers,gSfxRaceKind,gSfxTrack,gSfxBike
langimg.chunk_68_GCC  := 2.91.66-psx
langimg.chunk_68_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_68_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_70_GCC  := 2.91.66-psx
langimg.chunk_70_CFLAGS := -fwritable-strings
langimg.chunk_70_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gMenuBindings,gOptionBindings,D_800C9C04,gMenuDataRefs
langimg.chunk_74_GCC  := 2.91.66-psx
langimg.chunk_74_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_74_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_74b_GCC  := 2.91.66-psx
langimg.chunk_74b_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_74b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks
langimg.chunk_46_GCC  := 2.91.66-psx
langimg.chunk_46_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_46_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gSceneSounds,gSceneSoundPlayer,gSfxRaceKind,gSfxBike,D_800C7F2C,D_800C7F2D,D_800C7F2E,D_800C8388,gSndWorldUsers,gBikeSoundsUsers
langimg.chunk_46b_GCC  := 2.91.66-psx
langimg.chunk_46b_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_46b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gSceneSounds,gSceneSoundPlayer,gSfxRaceKind,gSfxBike,D_800C7F2C,D_800C7F2D,D_800C7F2E,D_800C8388,gSndWorldUsers,gBikeSoundsUsers
langimg.chunk_56_GCC  := 2.91.66-psx
langimg.chunk_56_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_56_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gRacePanel,D_800C89F8,D_800CBD48,D_800CBD58,D_800CBD5C,D_800CBD60,D_800CBD64
langimg.chunk_31_GCC  := 2.91.66-psx
langimg.chunk_31_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_31_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_29_GCC  := 2.91.66-psx
langimg.chunk_29_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_29_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C5E2C,D_800CAFA8,D_800CAFAC,D_800CB1BC,D_800CB2C0,D_800CB2C4,D_800CB2C8,D_800CB2CC,D_800CB2D0,D_800CB2D8,D_800CB2DC,D_800CB2E0,D_800CB2E4,D_800CB2F4,D_800CB2F8
langimg.chunk_52_GCC  := 2.91.66-psx
langimg.chunk_52_CFLAGS :=
langimg.chunk_52_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks
langimg.chunk_52a_GCC  := 2.91.66-psx
langimg.chunk_52a_CFLAGS :=
langimg.chunk_52a_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_52b_GCC  := 2.91.66-psx
langimg.chunk_52b_CFLAGS := -fmove-all-movables
langimg.chunk_52b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_41_GCC  := 2.91.66-psx
langimg.chunk_41_CFLAGS := -fmove-all-movables
langimg.chunk_41_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB428,D_800CB42C,D_800CB430,D_800CB434,D_800CB438,D_800CB43C,D_800CB440,D_800CB444,D_800CB448,D_800CB44C,D_800CB450,D_800CB454,D_800CB458,D_800CB45C,D_800CB460,D_800CB464,D_800CB468,D_800CB46C,D_800CB470,D_800CB474
langimg.chunk_67_GCC  := 2.91.66-psx
langimg.chunk_67_CFLAGS :=
langimg.chunk_67_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_49_GCC  := 2.91.66-psx
langimg.chunk_49_CFLAGS := -fmove-all-movables
langimg.chunk_49_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCanimStepNow,gCanimStepRun,gCanimStepGame,gCanimTimeNow,gCanimTimeRun,gCanimTimeGame
langimg.chunk_49b_GCC  := 2.91.66-psx
langimg.chunk_49b_CFLAGS := -fmove-all-movables -fno-rerun-cse-after-loop
langimg.chunk_49b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCanimStepNow,gCanimStepRun,gCanimStepGame,gCanimTimeNow,gCanimTimeRun,gCanimTimeGame
langimg.chunk_73_GCC  := 2.91.66-psx
langimg.chunk_73_CFLAGS :=
langimg.chunk_73_MASPSXFLAGS = $(MASPSXFLAGS) --small-externs= --jtbl-bias=4
langimg.chunk_58_GCC  := 2.91.66-psx
langimg.chunk_58_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_58_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C8BAC,D_800CBD30,D_800CBD34,D_800CBD3C,D_800CBD44
langimg.chunk_69_GCC  := 2.91.66-psx
langimg.chunk_69_CFLAGS := -fwritable-strings
langimg.chunk_69_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCheatSeqCount
langimg.chunk_61_GCC  := 2.91.66-psx
langimg.chunk_61_CFLAGS := -fmove-all-movables -fno-expensive-optimizations
langimg.chunk_61_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CBDC8,D_800CBDCA,D_800CBDCC,D_800CBDD0,D_800CBDD4,D_800CBDD8,D_800CBDDC,D_800CBDE0,D_800CBDE4,D_800CBDE8,D_800CBDEC,D_800CBDF0,D_800CBDF4,D_800CBDF8,D_800CBDFC,D_800CBE00,D_800CBE08,D_800CBE0C,D_800CBE10,D_800CBE18,D_800CBE1C,D_800CBE20,D_800CBE28,D_800CBE2C,D_800CBE30,D_800CBE38,D_800CBE3C,D_800CBE40,D_800CBE48,D_800CBE4C,D_800CBE50
langimg.chunk_61b_GCC  := 2.91.66-psx
langimg.chunk_61b_CFLAGS := -fmove-all-movables
langimg.chunk_61b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CBDC8,D_800CBDCA,D_800CBDCC,D_800CBDD0,D_800CBDD4,D_800CBDD8,D_800CBDDC,D_800CBDE0,D_800CBDE4,D_800CBDE8,D_800CBDEC,D_800CBDF0,D_800CBDF4,D_800CBDF8,D_800CBDFC,D_800CBE00,D_800CBE08,D_800CBE0C,D_800CBE10,D_800CBE18,D_800CBE1C,D_800CBE20,D_800CBE28,D_800CBE2C,D_800CBE30,D_800CBE38,D_800CBE3C,D_800CBE40,D_800CBE48,D_800CBE4C,D_800CBE50
langimg.chunk_55_GCC  := 2.91.66-psx
langimg.chunk_55_CFLAGS := -fmove-all-movables
langimg.chunk_55_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gFontFlags,gFontMode,gFontGrey,gFontColour,gFontColourG,gFontColourB,gFontPrimColour,gFontSpacing,gFontPalette,gFontBlink,gFontBlinkFalling,D_800CBC98,gFontBoxX,gFontBoxY,gFontBoxW,gFontBoxH
langimg.chunk_22_GCC  := 2.91.66-psx
langimg.chunk_22_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_22_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_22b_GCC  := 2.91.66-psx
langimg.chunk_22b_CFLAGS := -fmove-all-movables -fno-gcse -fwritable-strings
langimg.chunk_22b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_57_GCC  := 2.91.66-psx
langimg.chunk_57_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_57_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gDashboardBar,gDashboardGear,gDashboardWarn,gDashboardShift,D_800CBD30,D_800CBD3C,D_800CBD40,D_800CBD48,D_800CBD4A,D_800CBD4C,D_800CBD4E,D_800CBD58,D_800CBD5C
langimg.chunk_50_GCC  := 2.91.66-psx
langimg.chunk_50_CFLAGS := -fmove-all-movables
langimg.chunk_50_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_28_GCC  := 2.91.66-psx
langimg.chunk_28_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_28_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C5E2C,D_800CAFA8,D_800CAFAC,D_800CB1BC
langimg.chunk_19_GCC  := 2.91.66-psx
langimg.chunk_19_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_19_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_59_GCC  := 2.91.66-psx
langimg.chunk_59_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_59_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_27_GCC  := 2.91.66-psx
langimg.chunk_27_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_27_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C5868
langimg.chunk_27a_GCC  := 2.91.66-psx
langimg.chunk_27a_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_27a_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_27b_GCC  := 2.91.66-psx
langimg.chunk_27b_CFLAGS := -mno-split-addresses -fmove-all-movables
langimg.chunk_27b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C5868
langimg.chunk_26_GCC  := 2.91.66-psx
langimg.chunk_26_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_26_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CAE60,D_800CAE74,gModuleAdding,D_800CAE84,gModuleRunnerUsers
langimg.chunk_21_GCC  := 2.91.66-psx
langimg.chunk_21_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_21_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C4D88,gSceneKeyTaken,D_800C4D9C
langimg.chunk_17_GCC  := 2.91.66-psx
langimg.chunk_17_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_17_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gCockpitBlink
langimg.chunk_64_GCC  := 2.91.66-psx
langimg.chunk_64_CFLAGS := -fmove-all-movables
langimg.chunk_64_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gPoseDefaultPositionRefs,gPoseDefaultAnglesRefs,gPoseDefaultAngles
langimg.chunk_33_GCC  := 2.91.66-psx
langimg.chunk_33_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_33_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C679C,D_800C67A0,D_800C67A4,D_800C67A8 --jtbl-align=2
langimg.chunk_37_GCC  := 2.91.66-psx
langimg.chunk_37_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_37_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB3C0
langimg.chunk_20_GCC  := 2.91.66-psx
langimg.chunk_20_CFLAGS := -fmove-all-movables
langimg.chunk_20_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_38_GCC  := 2.91.66-psx
langimg.chunk_38_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_38_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB3C8,D_800C75F6,D_800C75F7,D_800CB410,D_800CB418,D_800CB420
langimg.chunk_32_GCC  := 2.91.66-psx
langimg.chunk_32_CFLAGS := -fmove-all-movables
langimg.chunk_32_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C676C,D_800CB374
langimg.chunk_65_GCC  := 2.91.66-psx
langimg.chunk_65_CFLAGS := -fmove-all-movables
langimg.chunk_65_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=gRndSplitLength,gVrm,gVrmChunks,gVrmData,gVrmChunkCount
langimg.chunk_15_GCC  := 2.91.66-psx
langimg.chunk_15_CFLAGS :=
langimg.chunk_15_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_62_GCC  := 2.91.66-psx
langimg.chunk_62_CFLAGS := -fmove-all-movables
langimg.chunk_62_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_24_GCC  := 2.91.66-psx
langimg.chunk_24_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_24_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CABB7,D_800CABB8
langimg.chunk_48_GCC  := 2.91.66-psx
langimg.chunk_48_CFLAGS := -fmove-all-movables
langimg.chunk_48_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C8454,D_800C8458
langimg.chunk_36_GCC  := 2.91.66-psx
langimg.chunk_36_CFLAGS :=
langimg.chunk_36_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB3A0,D_800CB3BC,D_800CB3C4
langimg.chunk_36b_GCC  := 2.91.66-psx
langimg.chunk_36b_CFLAGS := -fno-gcse
langimg.chunk_36b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB3A0,D_800CB3BC,D_800CB3C4
langimg.chunk_36c_GCC  := 2.91.66-psx
langimg.chunk_36c_CFLAGS :=
langimg.chunk_36c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB3A0,D_800CB3BC,D_800CB3C4
langimg.chunk_14_GCC  := 2.91.66-psx
langimg.chunk_14_CFLAGS := -fwritable-strings
langimg.chunk_14_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_63_GCC  := 2.91.66-psx
langimg.chunk_63_CFLAGS := -fmove-all-movables
langimg.chunk_63_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_34_GCC  := 2.91.66-psx
langimg.chunk_34_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_34_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_35_GCC  := 2.91.66-psx
langimg.chunk_35_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_35_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C68BC,D_800CB3C4
langimg.chunk_16_GCC  := 2.91.66-psx
langimg.chunk_16_CFLAGS :=
langimg.chunk_16_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_18_GCC  := 2.91.66-psx
langimg.chunk_18_CFLAGS := -fmove-all-movables
langimg.chunk_18_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
langimg.chunk_53_GCC  := 2.91.66-psx
langimg.chunk_53_CFLAGS := -fmove-all-movables
langimg.chunk_53_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C88FC,D_800C8900,D_800C8904
langimg.chunk_42_GCC  := 2.91.66-psx
langimg.chunk_42_CFLAGS := -fmove-all-movables
langimg.chunk_42_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB428,D_800CB42C,D_800CB430,D_800CB434,D_800CB438,D_800CB43C,D_800CB440,D_800CB444,D_800CB448,D_800CB44C,D_800CB450,D_800CB454,D_800CB458,D_800CB45C,D_800CB460,D_800CB464,D_800CB468,D_800CB46C,D_800CB470,D_800CB474
langimg.chunk_30_GCC  := 2.91.66-psx
langimg.chunk_30_CFLAGS := -fmove-all-movables -fwritable-strings
langimg.chunk_30_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800CB2C0,D_800CB2C4,D_800CB2C8,D_800CB2CC,D_800CB2D0,D_800CB2D8,D_800CB2DC,D_800CB2E0,D_800CB2E4,D_800CB2F4,D_800CB2F8
langimg.chunk_54_GCC  := 2.91.66-psx
langimg.chunk_54_CFLAGS := -fmove-all-movables
langimg.chunk_54_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C88FC,D_800CBCA4
langimg.chunk_54c_GCC  := 2.91.66-psx
langimg.chunk_54c_CFLAGS := -fmove-all-movables -fno-gcse
langimg.chunk_54c_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C88FC,D_800CBCA4
langimg.chunk_54b_GCC  := 2.91.66-psx
langimg.chunk_54b_CFLAGS := -mno-split-addresses
langimg.chunk_54b_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=D_800C88FC,D_800CBCA4
langimg.chunk_13_GCC  := 2.91.66-psx
langimg.chunk_13_CFLAGS :=
langimg.chunk_13_MASPSXFLAGS = $(MASPSXFLAGS) --div-no-checks --small-externs=
CHUNK_SETTINGS := langimg.chunk_00 langimg.chunk_00b langimg.chunk_00c langimg.chunk_01 langimg.chunk_02 langimg.chunk_02b langimg.chunk_02c langimg.chunk_02d langimg.chunk_03 langimg.chunk_04 langimg.chunk_05 langimg.chunk_06 langimg.chunk_07 langimg.chunk_07b langimg.chunk_07c langimg.chunk_08 langimg.chunk_09 langimg.chunk_10 langimg.chunk_11 langimg.chunk_12 langimg.chunk_12b langimg.chunk_12c langimg.chunk_23 langimg.chunk_45b langimg.chunk_45c langimg.chunk_72 langimg.chunk_72d langimg.chunk_72e langimg.chunk_72b langimg.chunk_72c langimg.chunk_71 langimg.chunk_71b langimg.chunk_60 langimg.chunk_60b langimg.chunk_60c langimg.chunk_51 langimg.chunk_44 langimg.chunk_44b langimg.hud langimg.chunk_68 langimg.chunk_70 langimg.chunk_74 langimg.chunk_74b langimg.chunk_46 langimg.chunk_46b langimg.chunk_56 langimg.chunk_31 langimg.chunk_29 langimg.chunk_52 langimg.chunk_52a langimg.chunk_52b langimg.chunk_41 langimg.chunk_67 langimg.chunk_49 langimg.chunk_49b langimg.chunk_73 langimg.chunk_58 langimg.chunk_69 langimg.chunk_61 langimg.chunk_61b langimg.chunk_55 langimg.chunk_22 langimg.chunk_22b langimg.chunk_57 langimg.chunk_50 langimg.chunk_28 langimg.chunk_19 langimg.chunk_59 langimg.chunk_27 langimg.chunk_27a langimg.chunk_27b langimg.chunk_26 langimg.chunk_21 langimg.chunk_17 langimg.chunk_64 langimg.chunk_33 langimg.chunk_37 langimg.chunk_20 langimg.chunk_38 langimg.chunk_32 langimg.chunk_65 langimg.chunk_15 langimg.chunk_62 langimg.chunk_24 langimg.chunk_48 langimg.chunk_36 langimg.chunk_36b langimg.chunk_36c langimg.chunk_14 langimg.chunk_63 langimg.chunk_34 langimg.chunk_35 langimg.chunk_16 langimg.chunk_18 langimg.chunk_53 langimg.chunk_42 langimg.chunk_30 langimg.chunk_54 langimg.chunk_54c langimg.chunk_54b langimg.chunk_13

# -O2; the C++ has no exceptions (but chunk_51, whose CFLAGS come after) and no RTTI.
CC1FLAGS    := -O2 -quiet
CXXFLAGS    := -fno-exceptions -fno-rtti
CPPFLAGS    := -nostdinc -D__GNUC__=2 -Dmips -D__mips__ -I include -I src $(patsubst %,-I %,$(wildcard lib/*/include))
ifeq ($(NON_MATCHING),1)
CPPFLAGS    += -DNON_MATCHING
endif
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

# langimg: data\LANGIMG.DAT (the game), sces: SCES_030.37 (the boot
# executable). Everything the build needs is in the repository: the sources
# and the disassembly splat wrote (asm/). Only re-splitting needs the
# originals in extracted/.
langimg_ORIGINAL := extracted/mr3dat/data/LANGIMG.DAT
sces_ORIGINAL    := extracted/disc/SCES_030.37

# What make split remakes (with the originals): the stamp of the config the
# tracked asm/ came from (tools/chunks.py stamp).
langimg_SPLIT := asm/langimg.stamp
sces_SPLIT    := asm/sces.stamp

define target_vars
$(1)_ELF      := $(BUILD)/$(1).elf
$(1)_BIN      := $(BUILD)/$(1).bin
endef
$(foreach t,$(TARGETS),$(eval $(call target_vars,$(t))))

# Both executables link as the originals did, without a linker script of
# ours (docs/decomp.md, "Linking"): their objects in link order on ld's
# command line, with ld's own script, .text at the load address (-Ttext) and
# the entry point (-e). ld lays out each output section (.text, .rodata,
# .data, .sdata, .bss) from the objects in command-line order, so an object
# with only data goes where its data belongs: here ctors.rodata.o first, for
# __CTOR_LIST__ at the start of .rodata, resources.o after the VLC decoder,
# and the libraries' data, .sbss and .bss disassembly around the two modules
# of theirs that define their own (the pad layer's in lib_04, the heap's in
# lib_10): the pieces before each linked before its chunk, the rest after.
sces_LOAD    := 0x80133334
sces_ENTRY   := __SN_ENTRY_POINT
sces_OBJECTS := \
	$(BUILD)/sces/asm/sces/data/ctors.rodata.o \
	$(BUILD)/sces/src/sces/chunk_00.o \
	$(BUILD)/sces/src/sces/chunk_01.o \
	$(BUILD)/sces/src/sces/chunk_01b.o \
	$(BUILD)/sces/asm/sces/vlc.o \
	$(BUILD)/sces/src/sces/resources.o \
	$(BUILD)/sces/lib/psyq/sces/lib_00.o \
	$(BUILD)/sces/lib/psyq/sces/lib_01.o \
	$(BUILD)/sces/lib/psyq/sces/lib_02.o \
	$(BUILD)/sces/lib/psyq/sces/lib_03.o \
	$(BUILD)/sces/asm/sces/data/data_801BD884.data.o \
	$(BUILD)/sces/asm/sces/data/sbss.sbss.o \
	$(BUILD)/sces/asm/sces/data/bss.bss.o \
	$(BUILD)/sces/lib/psyq/sces/lib_04.o \
	$(BUILD)/sces/asm/sces/data/data_801BFE54.data.o \
	$(BUILD)/sces/asm/sces/data/bss_801CE780.bss.o \
	$(BUILD)/sces/lib/psyq/sces/lib_05.o \
	$(BUILD)/sces/lib/psyq/sces/lib_06.o \
	$(BUILD)/sces/lib/psyq/sces/lib_07.o \
	$(BUILD)/sces/lib/psyq/sces/lib_08.o \
	$(BUILD)/sces/lib/psyq/sces/lib_09.o \
	$(BUILD)/sces/lib/psyq/sces/lib_10.o \
	$(BUILD)/sces/asm/sces/data/bss_801CFDB8.bss.o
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
# per-file data (from 0x800C46F0, $gp) is .sdata, the rest .data: text_table's
# data, splat's head, chunk_01b, the -G0 files' and the PsyQ libraries'
# (data_800BCF5C), before every .sdata.
langimg_LOAD    := 0x80011800
langimg_ENTRY   := __SN_ENTRY_POINT
langimg_OBJECTS := \
	$(BUILD)/langimg/asm/langimg/text_table.o \
	$(BUILD)/langimg/lib/sound/langimg/chunk_00.o \
	$(BUILD)/langimg/lib/sound/langimg/chunk_00b.o \
	$(BUILD)/langimg/lib/sound/langimg/chunk_00c.o \
	$(BUILD)/langimg/lib/sound/langimg/chunk_00d.o \
	$(BUILD)/langimg/lib/sound/langimg/chunk_01.o \
	$(BUILD)/langimg/asm/langimg/data/ctors.rodata.o \
	$(BUILD)/langimg/asm/langimg/data/data.data.o \
	$(BUILD)/langimg/lib/cdaudio/langimg/chunk_01b.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800C9F48.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_02.o \
	$(BUILD)/langimg/src/langimg/chunk_02a.o \
	$(BUILD)/langimg/src/langimg/chunk_02b.o \
	$(BUILD)/langimg/src/langimg/chunk_02c.o \
	$(BUILD)/langimg/src/langimg/chunk_02d.o \
	$(BUILD)/langimg/src/langimg/chunk_03.o \
	$(BUILD)/langimg/src/langimg/chunk_04.o \
	$(BUILD)/langimg/src/langimg/chunk_05.o \
	$(BUILD)/langimg/src/langimg/chunk_06.o \
	$(BUILD)/langimg/src/langimg/chunk_07.o \
	$(BUILD)/langimg/src/langimg/chunk_07b.o \
	$(BUILD)/langimg/src/langimg/chunk_07c.o \
	$(BUILD)/langimg/src/langimg/chunk_08.o \
	$(BUILD)/langimg/src/langimg/chunk_09.o \
	$(BUILD)/langimg/src/langimg/chunk_10.o \
	$(BUILD)/langimg/src/langimg/chunk_11.o \
	$(BUILD)/langimg/src/langimg/chunk_12.o \
	$(BUILD)/langimg/src/langimg/chunk_12b.o \
	$(BUILD)/langimg/src/langimg/chunk_12c.o \
	$(BUILD)/langimg/src/langimg/chunk_13.o \
	$(BUILD)/langimg/src/langimg/chunk_14.o \
	$(BUILD)/langimg/src/langimg/chunk_15.o \
	$(BUILD)/langimg/src/langimg/chunk_16.o \
	$(BUILD)/langimg/src/langimg/chunk_17.o \
	$(BUILD)/langimg/src/langimg/chunk_18.o \
	$(BUILD)/langimg/src/langimg/chunk_19.o \
	$(BUILD)/langimg/src/langimg/chunk_20.o \
	$(BUILD)/langimg/src/langimg/chunk_21.o \
	$(BUILD)/langimg/src/langimg/chunk_22.o \
	$(BUILD)/langimg/src/langimg/chunk_22b.o \
	$(BUILD)/langimg/src/langimg/chunk_23.o \
	$(BUILD)/langimg/src/langimg/chunk_24.o \
	$(BUILD)/langimg/src/langimg/chunk_26.o \
	$(BUILD)/langimg/src/langimg/chunk_27.o \
	$(BUILD)/langimg/src/langimg/chunk_27a.o \
	$(BUILD)/langimg/src/langimg/chunk_27b.o \
	$(BUILD)/langimg/src/langimg/chunk_28.o \
	$(BUILD)/langimg/src/langimg/chunk_29.o \
	$(BUILD)/langimg/src/langimg/chunk_30.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CB368.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_31.o \
	$(BUILD)/langimg/src/langimg/chunk_32.o \
	$(BUILD)/langimg/src/langimg/chunk_33.o \
	$(BUILD)/langimg/src/langimg/chunk_34.o \
	$(BUILD)/langimg/src/langimg/chunk_35.o \
	$(BUILD)/langimg/src/langimg/chunk_36.o \
	$(BUILD)/langimg/src/langimg/chunk_36b.o \
	$(BUILD)/langimg/src/langimg/chunk_36c.o \
	$(BUILD)/langimg/src/langimg/chunk_37.o \
	$(BUILD)/langimg/src/langimg/chunk_38.o \
	$(BUILD)/langimg/src/langimg/chunk_41.o \
	$(BUILD)/langimg/src/langimg/chunk_42.o \
	$(BUILD)/langimg/src/langimg/chunk_44.o \
	$(BUILD)/langimg/src/langimg/chunk_44b.o \
	$(BUILD)/langimg/src/langimg/hud.o \
	$(BUILD)/langimg/src/langimg/chunk_45b.o \
	$(BUILD)/langimg/src/langimg/chunk_45c.o \
	$(BUILD)/langimg/src/langimg/chunk_46.o \
	$(BUILD)/langimg/src/langimg/chunk_46b.o \
	$(BUILD)/langimg/src/langimg/chunk_48.o \
	$(BUILD)/langimg/src/langimg/chunk_49.o \
	$(BUILD)/langimg/src/langimg/chunk_49b.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CB88C.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_50.o \
	$(BUILD)/langimg/src/langimg/chunk_51.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CBC98.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_52.o \
	$(BUILD)/langimg/src/langimg/chunk_52a.o \
	$(BUILD)/langimg/src/langimg/chunk_52b.o \
	$(BUILD)/langimg/src/langimg/chunk_53.o \
	$(BUILD)/langimg/src/langimg/chunk_54.o \
	$(BUILD)/langimg/src/langimg/chunk_54c.o \
	$(BUILD)/langimg/src/langimg/chunk_54b.o \
	$(BUILD)/langimg/src/langimg/chunk_55.o \
	$(BUILD)/langimg/src/langimg/chunk_56.o \
	$(BUILD)/langimg/src/langimg/chunk_57.o \
	$(BUILD)/langimg/src/langimg/chunk_58.o \
	$(BUILD)/langimg/src/langimg/chunk_59.o \
	$(BUILD)/langimg/src/langimg/chunk_60.o \
	$(BUILD)/langimg/src/langimg/chunk_60b.o \
	$(BUILD)/langimg/src/langimg/chunk_60c.o \
	$(BUILD)/langimg/src/langimg/chunk_61.o \
	$(BUILD)/langimg/src/langimg/chunk_61b.o \
	$(BUILD)/langimg/src/langimg/chunk_62.o \
	$(BUILD)/langimg/src/langimg/chunk_63.o \
	$(BUILD)/langimg/src/langimg/chunk_64.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CBE6C.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_65.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CBE90.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_67.o \
	$(BUILD)/langimg/src/langimg/chunk_68.o \
	$(BUILD)/langimg/src/langimg/chunk_69.o \
	$(BUILD)/langimg/src/langimg/chunk_70.o \
	$(BUILD)/langimg/src/langimg/chunk_71.o \
	$(BUILD)/langimg/src/langimg/chunk_71b.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CBF24.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_72.o \
	$(BUILD)/langimg/asm/langimg/data/sbss_800CC4C0.sbss.o \
	$(BUILD)/langimg/src/langimg/chunk_72d.o \
	$(BUILD)/langimg/src/langimg/chunk_72e.o \
	$(BUILD)/langimg/src/langimg/chunk_72b.o \
	$(BUILD)/langimg/src/langimg/chunk_72c.o \
	$(BUILD)/langimg/src/langimg/chunk_73.o \
	$(BUILD)/langimg/src/langimg/chunk_74.o \
	$(BUILD)/langimg/src/langimg/chunk_74b.o \
	$(BUILD)/langimg/asm/langimg/data/bss_800D6150.bss.o \
	$(BUILD)/langimg/asm/langimg/data/sdata_800C9F40.sdata.o \
	$(BUILD)/langimg/asm/langimg/data/data_800BCF5C.data.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_00.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_01.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_02.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_03.o \
	$(BUILD)/langimg/asm/langimg/data/data_800C3C54.data.o \
	$(BUILD)/langimg/asm/langimg/data/bss_800DE378.bss.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_04.o \
	$(BUILD)/langimg/asm/langimg/data/data_800C3C80.data.o \
	$(BUILD)/langimg/asm/langimg/data/bss_800DE420.bss.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_05.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_06.o \
	$(BUILD)/langimg/lib/psyq/langimg/lib_07.o \
	$(BUILD)/langimg/asm/langimg/data/bss_800DE720.bss.o
# Its 16-byte header (tools/exe_header.py) ends with a word whose meaning
# isn't known.
langimg_WORD    := 0x0009F720

# Objects are rebuilt when the compile flags change (NON_MATCHING=1 and back).
FLAGS_STAMP := $(BUILD)/flags.txt
FLAGS_NOW   := $(CPPFLAGS) $(CC1FLAGS) $(PSYQ_CFLAGS) $(CXXFLAGS) $(MASPSXFLAGS) $(langimg_G) $(sces_G) $(langimg_MASPSXFLAGS) $(sces_MASPSXFLAGS) $(langimg_CFLAGS) $(sces_CFLAGS) $(foreach l,$(LIBS),$(l):$(LIB_$(l)_GCC):$(LIB_$(l)_CFLAGS):$(LIB_$(l)_G):$(LIB_$(l)_MASPSXFLAGS)) $(foreach c,$(CHUNK_SETTINGS),$(c):$($(c)_GCC):$($(c)_CFLAGS):$($(c)_G):$($(c)_MASPSXFLAGS))
$(shell mkdir -p $(BUILD); echo '$(FLAGS_NOW)' | cmp -s - $(FLAGS_STAMP) || echo '$(FLAGS_NOW)' > $(FLAGS_STAMP))

#### Rules ####

.PHONY: setup split build compare objects sdk shift clean

COMPILERS := $(sort $(foreach t,$(TARGETS),$($(t)_GCC)))

setup: $(foreach v,$(COMPILERS),$(call gcc_dir,$(v))/cc1) $(PSYQ_CC1) $(PSYQ_CC1_281) tools/maspsx/maspsx.py

$(PSYQ_CC1):
	tools/get_compiler.sh psyq-gnu $(PSYQ_GNU)

tools/gcc-%/cc1:
	tools/get_compiler.sh $* tools/gcc-$*

tools/maspsx/maspsx.py:
	git submodule update --init tools/maspsx

split: $(foreach t,$(TARGETS),$($(t)_SPLIT))

# splat runs again when a target's config or symbols change, if the original
# is in extracted/ (without it, the tracked outputs are used as they are, and
# tools/chunks.py check reports them as out of date). It rewrites asm/;
# commit what changes, with the stamp (asm/<target>.stamp). Its linker
# scripts go to build/, where nothing uses them.
define split_rule
ifneq ($$(wildcard $$($(1)_ORIGINAL)),)
$$($(1)_SPLIT): config/$(1).yaml config/$(1)/symbol_addrs.txt
	$$(SPLAT) $$<
	$$(PYTHON) tools/chunks.py stamp $(1)
endif
endef
$(foreach t,$(TARGETS),$(eval $(call split_rule,$(t))))

# splat runs first (it rewrites asm/), then the build in a second make.
compare: split
	$(MAKE) build
	sha1sum -c config/checksums.sha1

build: $(foreach t,$(TARGETS),$($(t)_BIN))

# Every source file compiled, without linking: what CI checks when it has
# no copy of the game.
# A library chunk's modules written in C (lib/<name>/<target>/<library>/*.c,
# docs/libraries.md): each is its own object, which the chunk that includes it
# is joined from (tools/lib_chunk.py), and make sdk links.
LIB_MODULES := $(foreach t,$(TARGETS),$(patsubst %,$(BUILD)/$(t)/%.o,$(basename $(wildcard lib/*/$(t)/*/*.c))))
MODULE_CHUNKS := $(foreach t,$(TARGETS),$(patsubst %,$(BUILD)/$(t)/%.o,$(basename $(shell grep -l '^[[:space:]]*[#][[:space:]]*include[[:space:]]*".*[.]c"' $(wildcard lib/*/$(t)/*.c) /dev/null))))
SRC_OBJECTS := $(foreach t,$(TARGETS),$(patsubst %,$(BUILD)/$(t)/%.o,$(basename $(wildcard src/$(t)/*.c src/$(t)/*.cpp lib/*/$(t)/*.c lib/*/$(t)/*.cpp)))) $(LIB_MODULES)
objects: $(SRC_OBJECTS)

# The library code with Sony's own objects linked in where they match
# (docs/decomp.md, "Libraries"); the normal build stays on the asm.
sdk: compare
	tools/sdk_build.sh

# The shift test (docs/decomp.md, "Shifting"): relinks the objects with
# padding inserted and lists what still sits at a fixed address.
shift: build
	CROSS=$(CROSS) $(PYTHON) tools/shift_test.py

clean:
	rm -rf $(BUILD)

# Keep every intermediate file: the ELFs (tools/diff_func.py and
# tools/chunks.py read them) and the objects make sdk links again.
.SECONDARY:

# Each executable: the objects in link order, with ld's default script (see
# sces_OBJECTS). -N keeps .data right after .rodata (no page alignment).
$(BUILD)/langimg.elf: $(langimg_OBJECTS)
	$(LD) -EL -N -Ttext=$(langimg_LOAD) -e $(langimg_ENTRY) --no-warn-rwx-segments -Map $(@:.elf=.map) -o $@ $(langimg_OBJECTS)

$(BUILD)/sces.elf: $(sces_OBJECTS)
	$(LD) -EL -N -Ttext=$(sces_LOAD) -e $(sces_ENTRY) --no-warn-rwx-segments -Map $(@:.elf=.map) -o $@ $(sces_OBJECTS)

# LANGIMG.DAT: the 16-byte header, written from the ELF (it isn't linked),
# then the image: what ld loads (.text, .rodata, .data, .sdata), in whole
# 2 KB sectors.
$(BUILD)/langimg.bin: $(BUILD)/langimg.elf tools/exe_header.py
	$(OBJCOPY) -O binary -j .text -j .rodata -j .data -j .sdata $< $(@:.bin=.img)
	$(PYTHON) tools/exe_header.py dat $< $(@:.bin=.img) $@ --word $(langimg_WORD)

# SCES_030.37: the PS-X EXE header, written from the ELF (it isn't linked),
# then the image: what ld loads (.text, .rodata, .data), in whole 2 KB sectors.
$(BUILD)/sces.bin: $(BUILD)/sces.elf tools/exe_header.py
	$(OBJCOPY) -O binary -j .text -j .rodata -j .data $< $(@:.bin=.img)
	$(PYTHON) tools/exe_header.py psx-exe $< $(@:.bin=.img) $@ --stack $(sces_STACK) --marker '$(sces_MARKER)'

# __GNUC_MINOR__ of a target's compiler (95, 91).
gcc_minor = -D__GNUC_MINOR__=$(word 2,$(subst ., ,$(1)))

# What as includes (the INCLUDE_ASM .s files, macro.inc): as writes it
# (--MD <object>.as), and this makes it <object>.as.d with an empty rule for
# each file, so that one deleted (its function decompiled) isn't an error.
AS_MD   = --MD $(1:.o=.as)
as_deps = { cat $(1:.o=.as); tr -s ' \\' '\n\n' < $(1:.o=.as) | grep . | tail -n +2 | sed 's/$$/:/'; } > $(1:.o=.as.d)

# Objects of each target live under build/<target>/ (splat's build_path).
# OBJ_GCC, OBJ_CFLAGS, OBJ_G and OBJ_MASPSXFLAGS are each object's compiler
# and flags (OBJ_CPPFLAGS: a C object's own include paths, set on it alone): its target's, its library's (LIB_<name>_*) or its chunk's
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

# C and C++: preprocess, compile, fix up with maspsx (PsyQ's assembler
# behaviour), assemble. cpp writes the header dependencies (<object>.d),
# as the INCLUDE_ASM ones (<object>.as.d).
$(BUILD)/$(1)/%.o: %.cpp $(call gcc_dir,$($(1)_GCC))/cc1 $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(call gcc_dir,$$(OBJ_GCC))/cpp $(CPPFLAGS) $$(call gcc_minor,$$(OBJ_GCC)) -MD $$(@:.o=.d) -lang-c++ -D__cplusplus -D__GNUG__=2 -D_LANGUAGE_C_PLUS_PLUS $$< | $$(call gcc_dir,$$(OBJ_GCC))/cc1plus $(CC1FLAGS) -G$$(OBJ_G) $(CXXFLAGS) $$(OBJ_CFLAGS) | $(MASPSX) $$(OBJ_MASPSXFLAGS) $$($(1)_MASPSXFLAGS) -G$$(OBJ_G) | $(AS) $(ASFLAGS) $$(call AS_MD,$$@) -o $$@
	@$$(call as_deps,$$@)
	$(ALIGN_CC) $$(OBJ_REMOVE) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)

$(BUILD)/$(1)/%.o: %.c $(call gcc_dir,$($(1)_GCC))/cc1 $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(call gcc_dir,$$(OBJ_GCC))/cpp $(CPPFLAGS) $$(OBJ_CPPFLAGS) $$(call gcc_minor,$$(OBJ_GCC)) -MD $$(@:.o=.d) $$< | $$(call gcc_dir,$$(OBJ_GCC))/cc1 $(CC1FLAGS) -G$$(OBJ_G) $$(OBJ_CFLAGS) | $(MASPSX) $$(OBJ_MASPSXFLAGS) $$($(1)_MASPSXFLAGS) -G$$(OBJ_G) | $(AS) $(ASFLAGS) $$(call AS_MD,$$@) -o $$@
	@$$(call as_deps,$$@)
	$(ALIGN_CC) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)
endef
$(foreach t,$(TARGETS),$(eval $(call target_rules,$(t))))

# The PsyQ modules written in C, and the chunks that include them: the chunk's
# asm built as any other's, between the modules' objects.
define module_rules
$(filter $(BUILD)/$(1)/%,$(LIB_MODULES)): $(BUILD)/$(1)/%.o: %.c $(PSYQ_CC1) $(FLAGS_STAMP)
	@mkdir -p $$(dir $$@)
	$$(if $$(MODULE_GCC),$$(call gcc_dir,$$(MODULE_GCC))/cpp $(CPPFLAGS) $$(call gcc_minor,$$(MODULE_GCC)) -MD $$(@:.o=.d) $$< | $$(call gcc_dir,$$(MODULE_GCC))/cc1 $(CC1FLAGS) $$(MODULE_CFLAGS) | $(MASPSX) $(MASPSXFLAGS) -G0 | $(AS) $(ASFLAGS) -o $$@,$(PSYQ_CPP) $(CPPFLAGS) -D__GNUC_MINOR__=7 -MD $$(@:.o=.d) $$< | $$(or $$(MODULE_CC1),$(PSYQ_CC1)) -quiet $(PSYQ_CFLAGS) $$(MODULE_CFLAGS) | $(PSYQ_AS) -EL -G 0 -I include -o $$@)
	$(OBJCOPY) -R .mdebug --set-section-alignment .rdata=4 $$@
	$(ALIGN4) $$@
	@sed -i 's|^[^:]*:|$$@:|' $$(@:.o=.d)

$(filter $(BUILD)/$(1)/%,$(MODULE_CHUNKS)): $(BUILD)/$(1)/%.o: %.c $(call gcc_dir,$($(1)_GCC))/cc1 $(FLAGS_STAMP) $(filter $(BUILD)/$(1)/%,$(LIB_MODULES))
	@mkdir -p $$(dir $$@)
	$(PYTHON) tools/lib_chunk.py $$< $$@ $(LD) '$$(call gcc_dir,$$(OBJ_GCC))/cpp $(CPPFLAGS) $$(call gcc_minor,$$(OBJ_GCC)) -MD {dep} {in} | $$(call gcc_dir,$$(OBJ_GCC))/cc1 $(CC1FLAGS) -G$$(OBJ_G) $$(OBJ_CFLAGS) | $(MASPSX) $$(OBJ_MASPSXFLAGS) $$($(1)_MASPSXFLAGS) -G$$(OBJ_G) | $(AS) $(ASFLAGS) --MD {asdep} -o {out} && $(ALIGN4) {out}'
	$(ALIGN4) $$@
endef
$(foreach t,$(TARGETS),$(eval $(call module_rules,$(t))))
$(foreach t,$(TARGETS),$(foreach l,$(LIBS),\
  $(if $(filter-out undefined,$(origin LIB_$(l)_GCC)),$(eval $(BUILD)/$(t)/lib/$(l)/%.o: OBJ_GCC = $(LIB_$(l)_GCC)))\
  $(if $(filter-out undefined,$(origin LIB_$(l)_CFLAGS)),$(eval $(BUILD)/$(t)/lib/$(l)/%.o: OBJ_CFLAGS = $(LIB_$(l)_CFLAGS)))\
  $(if $(filter-out undefined,$(origin LIB_$(l)_MASPSXFLAGS)),$(eval $(BUILD)/$(t)/lib/$(l)/%.o: OBJ_MASPSXFLAGS = $(LIB_$(l)_MASPSXFLAGS)))\
  $(if $(filter-out undefined,$(origin LIB_$(l)_G)),$(eval $(BUILD)/$(t)/lib/$(l)/%.o: OBJ_G = $(LIB_$(l)_G)))))
# A chunk's own settings, on its object's exact path (which wins over the
# patterns above).
chunk_objects = $(foreach s,$(wildcard src/$(1)/$(2).c src/$(1)/$(2).cpp lib/*/$(1)/$(2).c lib/*/$(1)/$(2).cpp),$(BUILD)/$(1)/$(basename $(s)).o)
$(foreach c,$(CHUNK_SETTINGS),$(foreach v,GCC CFLAGS G MASPSXFLAGS,\
  $(if $(filter-out undefined,$(origin $(c)_$(v))),$(foreach o,$(call chunk_objects,$(word 1,$(subst ., ,$(c))),$(word 2,$(subst ., ,$(c)))),\
    $(eval $(o): OBJ_$(v) = $($(c)_$(v)))))))

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
