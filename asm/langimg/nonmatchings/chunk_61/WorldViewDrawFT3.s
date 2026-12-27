/* Handwritten function */
nonmatching WorldViewDrawFT3, 0x15C

glabel WorldViewDrawFT3
    /* 79D10 8008B500 2150A000 */  addu       $t2, $a1, $zero
    /* 79D14 8008B504 801F0D3C */  lui        $t5, (0x1F800000 >> 16)
    /* 79D18 8008B508 F0F00F34 */  ori        $t7, $zero, 0xF0F0
    /* 79D1C 8008B50C 0D80023C */  lui        $v0, %hi(gOtBuffer)
    /* 79D20 8008B510 C4BD428C */  lw         $v0, %lo(gOtBuffer)($v0)
    /* 79D24 8008B514 0D80033C */  lui        $v1, %hi(gOt)
    /* 79D28 8008B518 C0BD638C */  lw         $v1, %lo(gOt)($v1)
    /* 79D2C 8008B51C 0400448C */  lw         $a0, 0x4($v0)
    /* 79D30 8008B520 04006E24 */  addiu      $t6, $v1, 0x4
    /* 79D34 8008B524 FEFF8C24 */  addiu      $t4, $a0, -0x2
  .L8008B528:
    /* 79D38 8008B528 0C00428D */  lw         $v0, 0xC($t2)
    /* 79D3C 8008B52C 00000000 */  nop
    /* 79D40 8008B530 C0200200 */  sll        $a0, $v0, 3
    /* 79D44 8008B534 FC038430 */  andi       $a0, $a0, 0x3FC
    /* 79D48 8008B538 2120A401 */  addu       $a0, $t5, $a0
    /* 79D4C 8008B53C 42190200 */  srl        $v1, $v0, 5
    /* 79D50 8008B540 FC036330 */  andi       $v1, $v1, 0x3FC
    /* 79D54 8008B544 2118A301 */  addu       $v1, $t5, $v1
    /* 79D58 8008B548 42130200 */  srl        $v0, $v0, 13
    /* 79D5C 8008B54C FC034230 */  andi       $v0, $v0, 0x3FC
    /* 79D60 8008B550 2110A201 */  addu       $v0, $t5, $v0
    /* 79D64 8008B554 040091C8 */  lwc2       $17, (0x1F800004 & 0xFFFF)($a0)
    /* 79D68 8008B558 040072C8 */  lwc2       $18, (0x1F800004 & 0xFFFF)($v1)
    /* 79D6C 8008B55C 040053C8 */  lwc2       $19, (0x1F800004 & 0xFFFF)($v0)
    /* 79D70 8008B560 0000848C */  lw         $a0, (0x1F800000 & 0xFFFF)($a0)
    /* 79D74 8008B564 0000638C */  lw         $v1, (0x1F800000 & 0xFFFF)($v1)
    /* 79D78 8008B568 2D00584B */  avsz3
    /* 79D7C 8008B56C 0000468C */  lw         $a2, (0x1F800000 & 0xFFFF)($v0)
    /* 79D80 8008B570 00608448 */  mtc2       $a0, $12 /* handwritten instruction */
    /* 79D84 8008B574 00688348 */  mtc2       $v1, $13 /* handwritten instruction */
    /* 79D88 8008B578 00708648 */  mtc2       $a2, $14 /* handwritten instruction */
    /* 79D8C 8008B57C 04004B8D */  lw         $t3, 0x4($t2)
    /* 79D90 8008B580 00380748 */  mfc2       $a3, $7 /* handwritten instruction */
    /* 79D94 8008B584 0600404B */  nclip
    /* 79D98 8008B588 0800498D */  lw         $t1, 0x8($t2)
    /* 79D9C 8008B58C 00000000 */  nop
    /* 79DA0 8008B590 10002231 */  andi       $v0, $t1, 0x10
    /* 79DA4 8008B594 05004014 */  bnez       $v0, .L8008B5AC
    /* 79DA8 8008B598 03140900 */   sra       $v0, $t1, 16
    /* 79DAC 8008B59C 00C00248 */  mfc2       $v0, $24 /* handwritten instruction */
    /* 79DB0 8008B5A0 00000000 */  nop
    /* 79DB4 8008B5A4 28004004 */  bltz       $v0, .L8008B648
    /* 79DB8 8008B5A8 03140900 */   sra       $v0, $t1, 16
  .L8008B5AC:
    /* 79DBC 8008B5AC 2128E200 */  addu       $a1, $a3, $v0
    /* 79DC0 8008B5B0 10004825 */  addiu      $t0, $t2, 0x10
    /* 79DC4 8008B5B4 2A108501 */  slt        $v0, $t4, $a1
    /* 79DC8 8008B5B8 080004AD */  sw         $a0, 0x8($t0)
    /* 79DCC 8008B5BC 100003AD */  sw         $v1, 0x10($t0)
    /* 79DD0 8008B5C0 02004010 */  beqz       $v0, .L8008B5CC
    /* 79DD4 8008B5C4 180006AD */   sw        $a2, 0x18($t0)
    /* 79DD8 8008B5C8 21288001 */  addu       $a1, $t4, $zero
  .L8008B5CC:
    /* 79DDC 8008B5CC 80100500 */  sll        $v0, $a1, 2
    /* 79DE0 8008B5D0 2110C201 */  addu       $v0, $t6, $v0
    /* 79DE4 8008B5D4 02004588 */  lwl        $a1, 0x2($v0)
    /* 79DE8 8008B5D8 00220800 */  sll        $a0, $t0, 8
    /* 79DEC 8008B5DC 020005A9 */  swl        $a1, 0x2($t0)
    /* 79DF0 8008B5E0 020044A8 */  swl        $a0, 0x2($v0)
    /* 79DF4 8008B5E4 20002331 */  andi       $v1, $t1, 0x20
    /* 79DF8 8008B5E8 17006010 */  beqz       $v1, .L8008B648
    /* 79DFC 8008B5EC 433A0700 */   sra       $a3, $a3, 9
    /* 79E00 8008B5F0 0F002231 */  andi       $v0, $t1, 0xF
    /* 79E04 8008B5F4 14004710 */  beq        $v0, $a3, .L8008B648
    /* 79E08 8008B5F8 00000000 */   nop
    /* 79E0C 8008B5FC F0FF0620 */  addi       $a2, $zero, -0x10 /* handwritten instruction */
    /* 79E10 8008B600 24102601 */  and        $v0, $t1, $a2
    /* 79E14 8008B604 25484700 */  or         $t1, $v0, $a3
    /* 79E18 8008B608 0720EF00 */  srav       $a0, $t7, $a3
    /* 79E1C 8008B60C 0000438D */  lw         $v1, 0x0($t2)
    /* 79E20 8008B610 0F0F8634 */  ori        $a2, $a0, 0xF0F
    /* 79E24 8008B614 00006294 */  lhu        $v0, 0x0($v1)
    /* 79E28 8008B618 04006594 */  lhu        $a1, 0x4($v1)
    /* 79E2C 8008B61C 08006494 */  lhu        $a0, 0x8($v1)
    /* 79E30 8008B620 0610E200 */  srlv       $v0, $v0, $a3
    /* 79E34 8008B624 0628E500 */  srlv       $a1, $a1, $a3
    /* 79E38 8008B628 0620E400 */  srlv       $a0, $a0, $a3
    /* 79E3C 8008B62C 24104600 */  and        $v0, $v0, $a2
    /* 79E40 8008B630 2428A600 */  and        $a1, $a1, $a2
    /* 79E44 8008B634 24208600 */  and        $a0, $a0, $a2
    /* 79E48 8008B638 0C0002A5 */  sh         $v0, 0xC($t0)
    /* 79E4C 8008B63C 140005A5 */  sh         $a1, 0x14($t0)
    /* 79E50 8008B640 1C0004A5 */  sh         $a0, 0x1C($t0)
    /* 79E54 8008B644 080049AD */  sw         $t1, 0x8($t2)
  .L8008B648:
    /* 79E58 8008B648 21506001 */  addu       $t2, $t3, $zero
    /* 79E5C 8008B64C B6FF4015 */  bnez       $t2, .L8008B528
    /* 79E60 8008B650 00000000 */   nop
    /* 79E64 8008B654 0800E003 */  jr         $ra
    /* 79E68 8008B658 00000000 */   nop
endlabel WorldViewDrawFT3
