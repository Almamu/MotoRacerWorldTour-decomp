#ifndef MEMMAP_H
#define MEMMAP_H

/* The fixed places in RAM. The SDK names only the scratchpad's
 * (libetc.h's getScratchAddr); these are the game's own. */

/* The cached RAM's base (KSEG0): a 24-bit address (an ordering table tag's,
 * GPU_TAG_ADDR_MASK) or'ed with it is a pointer */
#define RAM_KSEG0 0x80000000

/* What the boot executable (SCES_030.37) leaves for the game, below its load
 * address: BootInfo (BOOT_INFO_MAGIC, then the language chosen on its menu),
 * MR3.DAT's header as the boot opened it, and LANGIMG.DAT itself, loaded
 * there by the boot (its first word the game's entry point) */
#define RAM_BOOT_INFO 0x80010000
#define RAM_BOOT_LANGUAGE (RAM_BOOT_INFO + 4) /* BootInfo::m_language */
#define RAM_MAIN_ARCHIVE 0x80010008
#define RAM_GAME_LOAD 0x800117F0

#define BOOT_INFO_MAGIC 0x12345670 /* BootInfo::m_magic */

#endif
