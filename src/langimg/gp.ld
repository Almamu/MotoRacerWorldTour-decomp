/* The game's $gp: the start of its small data, as psylink set it (libsn's
   SNMAIN loads it from __psyq_sdata_start). ld's own script puts _gp 0x7FF0
   above that; this assignment, inserted after .sdata, comes after ld's and
   so is the one $gp-relative relocations are worked out against
   (docs/decomp.md, "Linking"). */
SECTIONS { _gp = ADDR(.sdata); } INSERT AFTER .sdata;
