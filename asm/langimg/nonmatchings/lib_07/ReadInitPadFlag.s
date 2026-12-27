nonmatching ReadInitPadFlag, 0x10

glabel ReadInitPadFlag
    /* A4730 800B5F20 0C80023C */  lui        $v0, %hi(D_800C4620)
    /* A4734 800B5F24 2046428C */  lw         $v0, %lo(D_800C4620)($v0)
    /* A4738 800B5F28 0800E003 */  jr         $ra
    /* A473C 800B5F2C 00000000 */   nop
endlabel ReadInitPadFlag
