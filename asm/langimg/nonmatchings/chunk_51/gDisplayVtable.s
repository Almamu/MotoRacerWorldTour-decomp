.section .rodata

nonmatching gDisplayVtable

dlabel gDisplayVtable
    /* A5FF0 800B77E0 00000000 */ .word 0x00000000
    /* A5FF4 800B77E4 00000000 */ .word 0x00000000
    /* A5FF8 800B77E8 00000000 */ .word 0x00000000
    /* A5FFC 800B77EC DC900780 */ .word DisplayDelete
    /* A6000 800B77F0 00000000 */ .word 0x00000000
    /* A6004 800B77F4 74910780 */ .word DisplaySetup
    /* A6008 800B77F8 00000000 */ .word 0x00000000
    /* A600C 800B77FC 28930780 */ .word DisplayClose
    /* A6010 800B7800 00000000 */ .word 0x00000000
    /* A6014 800B7804 E8940780 */ .word DisplayClear
    /* A6018 800B7808 00000000 */ .word 0x00000000
    /* A601C 800B780C 38940780 */ .word DisplayBeginFrame
    /* A6020 800B7810 00000000 */ .word 0x00000000
    /* A6024 800B7814 BC940780 */ .word DisplayEndFrame
    /* A6028 800B7818 00000000 */ .word 0x00000000
    /* A602C 800B781C B4940780 */ .word func_800794B4
    /* A6030 800B7820 00000000 */ .word 0x00000000
    /* A6034 800B7824 8C960780 */ .word DisplayFlip
    /* A6038 800B7828 00000000 */ .word 0x00000000
    /* A603C 800B782C 908B0780 */ .word func_80078B90
    /* A6040 800B7830 00000000 */ .word 0x00000000
    /* A6044 800B7834 988B0780 */ .word func_80078B98
    /* A6048 800B7838 00000000 */ .word 0x00000000
    /* A604C 800B783C 6C8C0780 */ .word func_80078C6C
    /* A6050 800B7840 00000000 */ .word 0x00000000
    /* A6054 800B7844 A0950780 */ .word DisplayAllocPackets
    /* A6058 800B7848 00000000 */ .word 0x00000000
    /* A605C 800B784C FC950780 */ .word DisplayFreePackets
    /* A6060 800B7850 00000000 */ .word 0x00000000
    /* A6064 800B7854 94940780 */ .word DisplaySelectScreen
enddlabel gDisplayVtable
