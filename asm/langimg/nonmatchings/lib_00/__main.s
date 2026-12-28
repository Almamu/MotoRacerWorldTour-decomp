nonmatching __main, 0x70

glabel __main
    /* 9593C 800A712C 0C80083C */  lui        $t0, %hi(D_800BCF5C)
    /* 95940 800A7130 5CCF088D */  lw         $t0, %lo(D_800BCF5C)($t0)
    /* 95944 800A7134 F0FFBD27 */  addiu      $sp, $sp, -0x10
    /* 95948 800A7138 0400B0AF */  sw         $s0, 0x4($sp)
    /* 9594C 800A713C 0800B1AF */  sw         $s1, 0x8($sp)
    /* 95950 800A7140 0C00BFAF */  sw         $ra, 0xC($sp)
    /* 95954 800A7144 0F000015 */  bnez       $t0, .L800A7184
    /* 95958 800A7148 01000824 */   addiu     $t0, $zero, 0x1
    /* 9595C 800A714C 0C80013C */  lui        $at, %hi(D_800BCF5C)
    /* 95960 800A7150 5CCF28AC */  sw         $t0, %lo(D_800BCF5C)($at)
    /* 95964 800A7154 0B80103C */  lui        $s0, %hi(__CTOR_LIST__)
    /* 95968 800A7158 6C711026 */  addiu      $s0, $s0, %lo(__CTOR_LIST__)
    /* 9596C 800A715C 0000113C */  lui        $s1, %hi(0x13)
    /* 95970 800A7160 13003126 */  addiu      $s1, $s1, %lo(0x13)
    /* 95974 800A7164 07002012 */  beqz       $s1, .L800A7184
    /* 95978 800A7168 00000000 */   nop
  .L800A716C:
    /* 9597C 800A716C 0000088E */  lw         $t0, 0x0($s0)
    /* 95980 800A7170 04001026 */  addiu      $s0, $s0, 0x4
    /* 95984 800A7174 09F80001 */  jalr       $t0
    /* 95988 800A7178 FFFF3126 */   addiu     $s1, $s1, -0x1
    /* 9598C 800A717C FBFF2016 */  bnez       $s1, .L800A716C
    /* 95990 800A7180 00000000 */   nop
  .L800A7184:
    /* 95994 800A7184 0C00BF8F */  lw         $ra, 0xC($sp)
    /* 95998 800A7188 0800B18F */  lw         $s1, 0x8($sp)
    /* 9599C 800A718C 0400B08F */  lw         $s0, 0x4($sp)
    /* 959A0 800A7190 1000BD27 */  addiu      $sp, $sp, 0x10
    /* 959A4 800A7194 0800E003 */  jr         $ra
    /* 959A8 800A7198 00000000 */   nop
endlabel __main
