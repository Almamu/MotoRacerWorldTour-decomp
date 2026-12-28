nonmatching CdControlF, 0x134

glabel CdControlF
    /* 44D8 8013700C C8FFBD27 */  addiu      $sp, $sp, -0x38
    /* 44DC 80137010 1400B1AF */  sw         $s1, 0x14($sp)
    /* 44E0 80137014 2188A000 */  addu       $s1, $a1, $zero
    /* 44E4 80137018 1C00B3AF */  sw         $s3, 0x1C($sp)
    /* 44E8 8013701C 21988000 */  addu       $s3, $a0, $zero
    /* 44EC 80137020 1000B0AF */  sw         $s0, 0x10($sp)
    /* 44F0 80137024 03001024 */  addiu      $s0, $zero, 0x3
    /* 44F4 80137028 3000BEAF */  sw         $fp, 0x30($sp)
    /* 44F8 8013702C 01001E24 */  addiu      $fp, $zero, 0x1
    /* 44FC 80137030 1800B2AF */  sw         $s2, 0x18($sp)
    /* 4500 80137034 FF007232 */  andi       $s2, $s3, 0xFF
    /* 4504 80137038 1C80033C */  lui        $v1, %hi(D_801BD8C8)
    /* 4508 8013703C C8D86324 */  addiu      $v1, $v1, %lo(D_801BD8C8)
    /* 450C 80137040 2000B4AF */  sw         $s4, 0x20($sp)
    /* 4510 80137044 1C80143C */  lui        $s4, %hi(CD_cbsync)
    /* 4514 80137048 50D9948E */  lw         $s4, %lo(CD_cbsync)($s4)
    /* 4518 8013704C 80101200 */  sll        $v0, $s2, 2
    /* 451C 80137050 2400B5AF */  sw         $s5, 0x24($sp)
    /* 4520 80137054 21A84300 */  addu       $s5, $v0, $v1
    /* 4524 80137058 2800B6AF */  sw         $s6, 0x28($sp)
    /* 4528 8013705C 21B00000 */  addu       $s6, $zero, $zero
    /* 452C 80137060 2C00B7AF */  sw         $s7, 0x2C($sp)
    /* 4530 80137064 FFFF1724 */  addiu      $s7, $zero, -0x1
    /* 4534 80137068 3400BFAF */  sw         $ra, 0x34($sp)
  .L8013706C:
    /* 4538 8013706C 1C80013C */  lui        $at, %hi(CD_cbsync)
    /* 453C 80137070 0B005E12 */  beq        $s2, $fp, .L801370A0
    /* 4540 80137074 50D920AC */   sw        $zero, %lo(CD_cbsync)($at)
    /* 4544 80137078 1C80023C */  lui        $v0, %hi(D_801BD95C)
    /* 4548 8013707C 5CD94290 */  lbu        $v0, %lo(D_801BD95C)($v0)
    /* 454C 80137080 00000000 */  nop
    /* 4550 80137084 10004230 */  andi       $v0, $v0, 0x10
    /* 4554 80137088 05004010 */  beqz       $v0, .L801370A0
    /* 4558 8013708C 01000424 */   addiu     $a0, $zero, 0x1
    /* 455C 80137090 21280000 */  addu       $a1, $zero, $zero
    /* 4560 80137094 21300000 */  addu       $a2, $zero, $zero
    /* 4564 80137098 CEDF040C */  jal        CD_cw
    /* 4568 8013709C 21380000 */   addu      $a3, $zero, $zero
  .L801370A0:
    /* 456C 801370A0 0B002012 */  beqz       $s1, .L801370D0
    /* 4570 801370A4 00000000 */   nop
    /* 4574 801370A8 0000A28E */  lw         $v0, 0x0($s5)
    /* 4578 801370AC 00000000 */  nop
    /* 457C 801370B0 07004010 */  beqz       $v0, .L801370D0
    /* 4580 801370B4 02000424 */   addiu     $a0, $zero, 0x2
    /* 4584 801370B8 21282002 */  addu       $a1, $s1, $zero
    /* 4588 801370BC 21300000 */  addu       $a2, $zero, $zero
    /* 458C 801370C0 CEDF040C */  jal        CD_cw
    /* 4590 801370C4 21380000 */   addu      $a3, $zero, $zero
    /* 4594 801370C8 0A004014 */  bnez       $v0, .L801370F4
    /* 4598 801370CC 00000000 */   nop
  .L801370D0:
    /* 459C 801370D0 1C80013C */  lui        $at, %hi(CD_cbsync)
    /* 45A0 801370D4 50D934AC */  sw         $s4, %lo(CD_cbsync)($at)
    /* 45A4 801370D8 FF006432 */  andi       $a0, $s3, 0xFF
    /* 45A8 801370DC 21282002 */  addu       $a1, $s1, $zero
    /* 45AC 801370E0 21300000 */  addu       $a2, $zero, $zero
    /* 45B0 801370E4 CEDF040C */  jal        CD_cw
    /* 45B4 801370E8 01000724 */   addiu     $a3, $zero, 0x1
    /* 45B8 801370EC 08004010 */  beqz       $v0, .L80137110
    /* 45BC 801370F0 0100C226 */   addiu     $v0, $s6, 0x1
  .L801370F4:
    /* 45C0 801370F4 FFFF1026 */  addiu      $s0, $s0, -0x1
    /* 45C4 801370F8 DCFF1716 */  bne        $s0, $s7, .L8013706C
    /* 45C8 801370FC 00000000 */   nop
    /* 45CC 80137100 1C80013C */  lui        $at, %hi(CD_cbsync)
    /* 45D0 80137104 50D934AC */  sw         $s4, %lo(CD_cbsync)($at)
    /* 45D4 80137108 FFFF1624 */  addiu      $s6, $zero, -0x1
    /* 45D8 8013710C 0100C226 */  addiu      $v0, $s6, 0x1
  .L80137110:
    /* 45DC 80137110 3400BF8F */  lw         $ra, 0x34($sp)
    /* 45E0 80137114 3000BE8F */  lw         $fp, 0x30($sp)
    /* 45E4 80137118 2C00B78F */  lw         $s7, 0x2C($sp)
    /* 45E8 8013711C 2800B68F */  lw         $s6, 0x28($sp)
    /* 45EC 80137120 2400B58F */  lw         $s5, 0x24($sp)
    /* 45F0 80137124 2000B48F */  lw         $s4, 0x20($sp)
    /* 45F4 80137128 1C00B38F */  lw         $s3, 0x1C($sp)
    /* 45F8 8013712C 1800B28F */  lw         $s2, 0x18($sp)
    /* 45FC 80137130 1400B18F */  lw         $s1, 0x14($sp)
    /* 4600 80137134 1000B08F */  lw         $s0, 0x10($sp)
    /* 4604 80137138 0800E003 */  jr         $ra
    /* 4608 8013713C 3800BD27 */   addiu     $sp, $sp, 0x38
endlabel CdControlF
