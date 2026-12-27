/* Handwritten function */
nonmatching WorldViewDrawGT3, 0x15C

glabel WorldViewDrawGT3
    /* 79A18 8008B208 2150A000 */  addu       $t2, $a1, $zero
    /* 79A1C 8008B20C 801F0D3C */  lui        $t5, (0x1F800000 >> 16)
    /* 79A20 8008B210 F0F00F34 */  ori        $t7, $zero, 0xF0F0
    /* 79A24 8008B214 0D80023C */  lui        $v0, %hi(gOtBuffer)
    /* 79A28 8008B218 C4BD428C */  lw         $v0, %lo(gOtBuffer)($v0)
    /* 79A2C 8008B21C 0D80033C */  lui        $v1, %hi(gOt)
    /* 79A30 8008B220 C0BD638C */  lw         $v1, %lo(gOt)($v1)
    /* 79A34 8008B224 0400448C */  lw         $a0, 0x4($v0)
    /* 79A38 8008B228 04006E24 */  addiu      $t6, $v1, 0x4
    /* 79A3C 8008B22C FEFF8C24 */  addiu      $t4, $a0, -0x2
  .L8008B230:
    /* 79A40 8008B230 0C00428D */  lw         $v0, 0xC($t2)
    /* 79A44 8008B234 00000000 */  nop
    /* 79A48 8008B238 C0200200 */  sll        $a0, $v0, 3
    /* 79A4C 8008B23C FC038430 */  andi       $a0, $a0, 0x3FC
    /* 79A50 8008B240 2120A401 */  addu       $a0, $t5, $a0
    /* 79A54 8008B244 42190200 */  srl        $v1, $v0, 5
    /* 79A58 8008B248 FC036330 */  andi       $v1, $v1, 0x3FC
    /* 79A5C 8008B24C 2118A301 */  addu       $v1, $t5, $v1
    /* 79A60 8008B250 42130200 */  srl        $v0, $v0, 13
    /* 79A64 8008B254 FC034230 */  andi       $v0, $v0, 0x3FC
    /* 79A68 8008B258 2110A201 */  addu       $v0, $t5, $v0
    /* 79A6C 8008B25C 040091C8 */  lwc2       $17, (0x1F800004 & 0xFFFF)($a0)
    /* 79A70 8008B260 040072C8 */  lwc2       $18, (0x1F800004 & 0xFFFF)($v1)
    /* 79A74 8008B264 040053C8 */  lwc2       $19, (0x1F800004 & 0xFFFF)($v0)
    /* 79A78 8008B268 0000848C */  lw         $a0, (0x1F800000 & 0xFFFF)($a0)
    /* 79A7C 8008B26C 0000638C */  lw         $v1, (0x1F800000 & 0xFFFF)($v1)
    /* 79A80 8008B270 2D00584B */  avsz3
    /* 79A84 8008B274 0000468C */  lw         $a2, (0x1F800000 & 0xFFFF)($v0)
    /* 79A88 8008B278 00608448 */  mtc2       $a0, $12 /* handwritten instruction */
    /* 79A8C 8008B27C 00688348 */  mtc2       $v1, $13 /* handwritten instruction */
    /* 79A90 8008B280 00708648 */  mtc2       $a2, $14 /* handwritten instruction */
    /* 79A94 8008B284 04004B8D */  lw         $t3, 0x4($t2)
    /* 79A98 8008B288 00380748 */  mfc2       $a3, $7 /* handwritten instruction */
    /* 79A9C 8008B28C 0600404B */  nclip
    /* 79AA0 8008B290 0800498D */  lw         $t1, 0x8($t2)
    /* 79AA4 8008B294 00000000 */  nop
    /* 79AA8 8008B298 10002231 */  andi       $v0, $t1, 0x10
    /* 79AAC 8008B29C 05004014 */  bnez       $v0, .L8008B2B4
    /* 79AB0 8008B2A0 03140900 */   sra       $v0, $t1, 16
    /* 79AB4 8008B2A4 00C00248 */  mfc2       $v0, $24 /* handwritten instruction */
    /* 79AB8 8008B2A8 00000000 */  nop
    /* 79ABC 8008B2AC 28004004 */  bltz       $v0, .L8008B350
    /* 79AC0 8008B2B0 03140900 */   sra       $v0, $t1, 16
  .L8008B2B4:
    /* 79AC4 8008B2B4 2128E200 */  addu       $a1, $a3, $v0
    /* 79AC8 8008B2B8 10004825 */  addiu      $t0, $t2, 0x10
    /* 79ACC 8008B2BC 2A108501 */  slt        $v0, $t4, $a1
    /* 79AD0 8008B2C0 080004AD */  sw         $a0, 0x8($t0)
    /* 79AD4 8008B2C4 140003AD */  sw         $v1, 0x14($t0)
    /* 79AD8 8008B2C8 02004010 */  beqz       $v0, .L8008B2D4
    /* 79ADC 8008B2CC 200006AD */   sw        $a2, 0x20($t0)
    /* 79AE0 8008B2D0 21288001 */  addu       $a1, $t4, $zero
  .L8008B2D4:
    /* 79AE4 8008B2D4 80100500 */  sll        $v0, $a1, 2
    /* 79AE8 8008B2D8 2110C201 */  addu       $v0, $t6, $v0
    /* 79AEC 8008B2DC 02004588 */  lwl        $a1, 0x2($v0)
    /* 79AF0 8008B2E0 00220800 */  sll        $a0, $t0, 8
    /* 79AF4 8008B2E4 020005A9 */  swl        $a1, 0x2($t0)
    /* 79AF8 8008B2E8 020044A8 */  swl        $a0, 0x2($v0)
    /* 79AFC 8008B2EC 20002331 */  andi       $v1, $t1, 0x20
    /* 79B00 8008B2F0 17006010 */  beqz       $v1, .L8008B350
    /* 79B04 8008B2F4 433A0700 */   sra       $a3, $a3, 9
    /* 79B08 8008B2F8 0F002231 */  andi       $v0, $t1, 0xF
    /* 79B0C 8008B2FC 14004710 */  beq        $v0, $a3, .L8008B350
    /* 79B10 8008B300 00000000 */   nop
    /* 79B14 8008B304 F0FF0620 */  addi       $a2, $zero, -0x10 /* handwritten instruction */
    /* 79B18 8008B308 24102601 */  and        $v0, $t1, $a2
    /* 79B1C 8008B30C 25484700 */  or         $t1, $v0, $a3
    /* 79B20 8008B310 0720EF00 */  srav       $a0, $t7, $a3
    /* 79B24 8008B314 0000438D */  lw         $v1, 0x0($t2)
    /* 79B28 8008B318 0F0F8634 */  ori        $a2, $a0, 0xF0F
    /* 79B2C 8008B31C 00006294 */  lhu        $v0, 0x0($v1)
    /* 79B30 8008B320 04006594 */  lhu        $a1, 0x4($v1)
    /* 79B34 8008B324 08006494 */  lhu        $a0, 0x8($v1)
    /* 79B38 8008B328 0610E200 */  srlv       $v0, $v0, $a3
    /* 79B3C 8008B32C 0628E500 */  srlv       $a1, $a1, $a3
    /* 79B40 8008B330 0620E400 */  srlv       $a0, $a0, $a3
    /* 79B44 8008B334 24104600 */  and        $v0, $v0, $a2
    /* 79B48 8008B338 2428A600 */  and        $a1, $a1, $a2
    /* 79B4C 8008B33C 24208600 */  and        $a0, $a0, $a2
    /* 79B50 8008B340 0C0002A5 */  sh         $v0, 0xC($t0)
    /* 79B54 8008B344 180005A5 */  sh         $a1, 0x18($t0)
    /* 79B58 8008B348 240004A5 */  sh         $a0, 0x24($t0)
    /* 79B5C 8008B34C 080049AD */  sw         $t1, 0x8($t2)
  .L8008B350:
    /* 79B60 8008B350 21506001 */  addu       $t2, $t3, $zero
    /* 79B64 8008B354 B6FF4015 */  bnez       $t2, .L8008B230
    /* 79B68 8008B358 00000000 */   nop
    /* 79B6C 8008B35C 0800E003 */  jr         $ra
    /* 79B70 8008B360 00000000 */   nop
endlabel WorldViewDrawGT3
