nonmatching func_800A92DC, 0xD8

glabel func_800A92DC
    /* 97AEC 800A92DC 0C80023C */  lui        $v0, %hi(D_800BD2DC)
    /* 97AF0 800A92E0 DCD2428C */  lw         $v0, %lo(D_800BD2DC)($v0)
    /* 97AF4 800A92E4 D8FFBD27 */  addiu      $sp, $sp, -0x28
    /* 97AF8 800A92E8 1400B1AF */  sw         $s1, 0x14($sp)
    /* 97AFC 800A92EC 0C80113C */  lui        $s1, %hi(D_800BD2F5)
    /* 97B00 800A92F0 F5D23126 */  addiu      $s1, $s1, %lo(D_800BD2F5)
    /* 97B04 800A92F4 2000BFAF */  sw         $ra, 0x20($sp)
    /* 97B08 800A92F8 1C00B3AF */  sw         $s3, 0x1C($sp)
    /* 97B0C 800A92FC 1800B2AF */  sw         $s2, 0x18($sp)
    /* 97B10 800A9300 1000B0AF */  sw         $s0, 0x10($sp)
    /* 97B14 800A9304 00004290 */  lbu        $v0, 0x0($v0)
    /* 97B18 800A9308 FFFF3326 */  addiu      $s3, $s1, -0x1
    /* 97B1C 800A930C 03005230 */  andi       $s2, $v0, 0x3
  .L800A9310:
    /* 97B20 800A9310 289F020C */  jal        func_800A7CA0
    /* 97B24 800A9314 00000000 */   nop
    /* 97B28 800A9318 21804000 */  addu       $s0, $v0, $zero
    /* 97B2C 800A931C 1A000012 */  beqz       $s0, .L800A9388
    /* 97B30 800A9320 04000232 */   andi      $v0, $s0, 0x4
    /* 97B34 800A9324 0B004010 */  beqz       $v0, .L800A9354
    /* 97B38 800A9328 02000232 */   andi      $v0, $s0, 0x2
    /* 97B3C 800A932C 0C80023C */  lui        $v0, %hi(CD_cbready)
    /* 97B40 800A9330 1CD0428C */  lw         $v0, %lo(CD_cbready)($v0)
    /* 97B44 800A9334 00000000 */  nop
    /* 97B48 800A9338 05004010 */  beqz       $v0, .L800A9350
    /* 97B4C 800A933C 00000000 */   nop
    /* 97B50 800A9340 00002492 */  lbu        $a0, 0x0($s1)
    /* 97B54 800A9344 0D80053C */  lui        $a1, %hi(D_800D6158)
    /* 97B58 800A9348 09F84000 */  jalr       $v0
    /* 97B5C 800A934C 5861A524 */   addiu     $a1, $a1, %lo(D_800D6158)
  .L800A9350:
    /* 97B60 800A9350 02000232 */  andi       $v0, $s0, 0x2
  .L800A9354:
    /* 97B64 800A9354 EEFF4010 */  beqz       $v0, .L800A9310
    /* 97B68 800A9358 00000000 */   nop
    /* 97B6C 800A935C 0C80023C */  lui        $v0, %hi(CD_cbsync)
    /* 97B70 800A9360 18D0428C */  lw         $v0, %lo(CD_cbsync)($v0)
    /* 97B74 800A9364 00000000 */  nop
    /* 97B78 800A9368 E9FF4010 */  beqz       $v0, .L800A9310
    /* 97B7C 800A936C 00000000 */   nop
    /* 97B80 800A9370 00006492 */  lbu        $a0, 0x0($s3)
    /* 97B84 800A9374 0D80053C */  lui        $a1, %hi(D_800D6150)
    /* 97B88 800A9378 09F84000 */  jalr       $v0
    /* 97B8C 800A937C 5061A524 */   addiu     $a1, $a1, %lo(D_800D6150)
    /* 97B90 800A9380 C4A40208 */  j          .L800A9310
    /* 97B94 800A9384 00000000 */   nop
  .L800A9388:
    /* 97B98 800A9388 0C80023C */  lui        $v0, %hi(D_800BD2DC)
    /* 97B9C 800A938C DCD2428C */  lw         $v0, %lo(D_800BD2DC)($v0)
    /* 97BA0 800A9390 00000000 */  nop
    /* 97BA4 800A9394 000052A0 */  sb         $s2, 0x0($v0)
    /* 97BA8 800A9398 2000BF8F */  lw         $ra, 0x20($sp)
    /* 97BAC 800A939C 1C00B38F */  lw         $s3, 0x1C($sp)
    /* 97BB0 800A93A0 1800B28F */  lw         $s2, 0x18($sp)
    /* 97BB4 800A93A4 1400B18F */  lw         $s1, 0x14($sp)
    /* 97BB8 800A93A8 1000B08F */  lw         $s0, 0x10($sp)
    /* 97BBC 800A93AC 0800E003 */  jr         $ra
    /* 97BC0 800A93B0 2800BD27 */   addiu     $sp, $sp, 0x28
endlabel func_800A92DC
