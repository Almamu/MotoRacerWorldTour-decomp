nonmatching SpadStackCall, 0x50

glabel SpadStackCall
    /* 95844 800A7034 21108000 */  addu       $v0, $a0, $zero
    /* 95848 800A7038 2120A000 */  addu       $a0, $a1, $zero
    /* 9584C 800A703C 2128C000 */  addu       $a1, $a2, $zero
    /* 95850 800A7040 2130E000 */  addu       $a2, $a3, $zero
    /* 95854 800A7044 0C80033C */  lui        $v1, %hi(D_800BCF54)
    /* 95858 800A7048 54CF6324 */  addiu      $v1, $v1, %lo(D_800BCF54)
    /* 9585C 800A704C 00007FAC */  sw         $ra, 0x0($v1)
    /* 95860 800A7050 04007DAC */  sw         $sp, 0x4($v1)
    /* 95864 800A7054 801F033C */  lui        $v1, (0x1F8003B0 >> 16)
    /* 95868 800A7058 B0036334 */  ori        $v1, $v1, (0x1F8003B0 & 0xFFFF)
    /* 9586C 800A705C 21E86000 */  addu       $sp, $v1, $zero
    /* 95870 800A7060 09F84000 */  jalr       $v0
    /* 95874 800A7064 00000000 */   nop
    /* 95878 800A7068 0C80033C */  lui        $v1, %hi(D_800BCF54)
    /* 9587C 800A706C 54CF6324 */  addiu      $v1, $v1, %lo(D_800BCF54)
    /* 95880 800A7070 00007F8C */  lw         $ra, 0x0($v1)
    /* 95884 800A7074 04007D8C */  lw         $sp, 0x4($v1)
    /* 95888 800A7078 00000000 */  nop
    /* 9588C 800A707C 0800E003 */  jr         $ra
    /* 95890 800A7080 00000000 */   nop
endlabel SpadStackCall
