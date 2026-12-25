nonmatching func_8006E144, 0x1E4

glabel func_8006E144
    /* 5C954 8006E144 D8FFBD27 */  addiu      $sp, $sp, -0x28
    /* 5C958 8006E148 2000B4AF */  sw         $s4, 0x20($sp)
    /* 5C95C 8006E14C 21A0A000 */  addu       $s4, $a1, $zero
    /* 5C960 8006E150 2400BFAF */  sw         $ra, 0x24($sp)
    /* 5C964 8006E154 1C00B3AF */  sw         $s3, 0x1C($sp)
    /* 5C968 8006E158 1800B2AF */  sw         $s2, 0x18($sp)
    /* 5C96C 8006E15C 1400B1AF */  sw         $s1, 0x14($sp)
    /* 5C970 8006E160 1000B0AF */  sw         $s0, 0x10($sp)
    /* 5C974 8006E164 3000908E */  lw         $s0, 0x30($s4)
    /* 5C978 8006E168 00000000 */  nop
    /* 5C97C 8006E16C 58010282 */  lb         $v0, 0x158($s0)
    /* 5C980 8006E170 00000000 */  nop
    /* 5C984 8006E174 07004010 */  beqz       $v0, .L8006E194
    /* 5C988 8006E178 21908000 */   addu      $s2, $a0, $zero
    /* 5C98C 8006E17C 0D80023C */  lui        $v0, %hi(gTimerNow)
    /* 5C990 8006E180 2461428C */  lw         $v0, %lo(gTimerNow)($v0)
    /* 5C994 8006E184 00000000 */  nop
    /* 5C998 8006E188 80100200 */  sll        $v0, $v0, 2
    /* 5C99C 8006E18C 83100200 */  sra        $v0, $v0, 2
    /* 5C9A0 8006E190 000042AE */  sw         $v0, 0x0($s2)
  .L8006E194:
    /* 5C9A4 8006E194 08004392 */  lbu        $v1, 0x8($s2)
    /* 5C9A8 8006E198 21200002 */  addu       $a0, $s0, $zero
    /* 5C9AC 8006E19C 8C8E010C */  jal        func_80063A30
    /* 5C9B0 8006E1A0 090043A2 */   sb        $v1, 0x9($s2)
    /* 5C9B4 8006E1A4 080042A2 */  sb         $v0, 0x8($s2)
    /* 5C9B8 8006E1A8 00160200 */  sll        $v0, $v0, 24
    /* 5C9BC 8006E1AC 05000324 */  addiu      $v1, $zero, 0x5
    /* 5C9C0 8006E1B0 E06E848F */  lw         $a0, %gp_rel(D_800CB5D0)($gp)
    /* 5C9C4 8006E1B4 1001058E */  lw         $a1, 0x110($s0)
    /* 5C9C8 8006E1B8 0A008310 */  beq        $a0, $v1, .L8006E1E4
    /* 5C9CC 8006E1BC 03360200 */   sra       $a2, $v0, 24
    /* 5C9D0 8006E1C0 0D80033C */  lui        $v1, %hi(D_800C8350)
    /* 5C9D4 8006E1C4 50836324 */  addiu      $v1, $v1, %lo(D_800C8350)
    /* 5C9D8 8006E1C8 01000224 */  addiu      $v0, $zero, 0x1
    /* 5C9DC 8006E1CC 08008214 */  bne        $a0, $v0, .L8006E1F0
    /* 5C9E0 8006E1D0 40100600 */   sll       $v0, $a2, 1
    /* 5C9E4 8006E1D4 0D80033C */  lui        $v1, %hi(D_800C8340)
    /* 5C9E8 8006E1D8 40836324 */  addiu      $v1, $v1, %lo(D_800C8340)
    /* 5C9EC 8006E1DC 7DB80108 */  j          .L8006E1F4
    /* 5C9F0 8006E1E0 21104300 */   addu      $v0, $v0, $v1
  .L8006E1E4:
    /* 5C9F4 8006E1E4 0D80033C */  lui        $v1, %hi(D_800C8330)
    /* 5C9F8 8006E1E8 30836324 */  addiu      $v1, $v1, %lo(D_800C8330)
    /* 5C9FC 8006E1EC 40100600 */  sll        $v0, $a2, 1
  .L8006E1F0:
    /* 5CA00 8006E1F0 21104300 */  addu       $v0, $v0, $v1
  .L8006E1F4:
    /* 5CA04 8006E1F4 00005384 */  lh         $s3, 0x0($v0)
    /* 5CA08 8006E1F8 C3270500 */  sra        $a0, $a1, 31
    /* 5CA0C 8006E1FC 2618A400 */  xor        $v1, $a1, $a0
    /* 5CA10 8006E200 23206400 */  subu       $a0, $v1, $a0
    /* 5CA14 8006E204 0F008018 */  blez       $a0, .L8006E244
    /* 5CA18 8006E208 0100023C */   lui       $v0, (0x13FFF >> 16)
    /* 5CA1C 8006E20C FF3F4234 */  ori        $v0, $v0, (0x13FFF & 0xFFFF)
    /* 5CA20 8006E210 2A104400 */  slt        $v0, $v0, $a0
    /* 5CA24 8006E214 0C004014 */  bnez       $v0, .L8006E248
    /* 5CA28 8006E218 7F001124 */   addiu     $s1, $zero, 0x7F
    /* 5CA2C 8006E21C 6666023C */  lui        $v0, (0x66666667 >> 16)
    /* 5CA30 8006E220 67664234 */  ori        $v0, $v0, (0x66666667 & 0xFFFF)
    /* 5CA34 8006E224 C0190400 */  sll        $v1, $a0, 7
    /* 5CA38 8006E228 23186400 */  subu       $v1, $v1, $a0
    /* 5CA3C 8006E22C 18006200 */  mult       $v1, $v0
    /* 5CA40 8006E230 C31F0300 */  sra        $v1, $v1, 31
    /* 5CA44 8006E234 10100000 */  mfhi       $v0
    /* 5CA48 8006E238 C3130200 */  sra        $v0, $v0, 15
    /* 5CA4C 8006E23C 92B80108 */  j          .L8006E248
    /* 5CA50 8006E240 23884300 */   subu      $s1, $v0, $v1
  .L8006E244:
    /* 5CA54 8006E244 21880000 */  addu       $s1, $zero, $zero
  .L8006E248:
    /* 5CA58 8006E248 27002012 */  beqz       $s1, .L8006E2E8
    /* 5CA5C 8006E24C FFFF1024 */   addiu     $s0, $zero, -0x1
    /* 5CA60 8006E250 25007012 */  beq        $s3, $s0, .L8006E2E8
    /* 5CA64 8006E254 00000000 */   nop
    /* 5CA68 8006E258 89018282 */  lb         $v0, 0x189($s4)
    /* 5CA6C 8006E25C 00000000 */  nop
    /* 5CA70 8006E260 21004014 */  bnez       $v0, .L8006E2E8
    /* 5CA74 8006E264 00000000 */   nop
    /* 5CA78 8006E268 09004282 */  lb         $v0, 0x9($s2)
    /* 5CA7C 8006E26C 00000000 */  nop
    /* 5CA80 8006E270 08004610 */  beq        $v0, $a2, .L8006E294
    /* 5CA84 8006E274 00000000 */   nop
    /* 5CA88 8006E278 0400458E */  lw         $a1, 0x4($s2)
    /* 5CA8C 8006E27C 00000000 */  nop
    /* 5CA90 8006E280 0800B010 */  beq        $a1, $s0, .L8006E2A4
    /* 5CA94 8006E284 0D80043C */   lui       $a0, %hi(D_800D11D0)
    /* 5CA98 8006E288 DD52000C */  jal        func_80014B74
    /* 5CA9C 8006E28C D0118424 */   addiu     $a0, $a0, %lo(D_800D11D0)
    /* 5CAA0 8006E290 040050AE */  sw         $s0, 0x4($s2)
  .L8006E294:
    /* 5CAA4 8006E294 0400428E */  lw         $v0, 0x4($s2)
    /* 5CAA8 8006E298 00000000 */  nop
    /* 5CAAC 8006E29C 0C005014 */  bne        $v0, $s0, .L8006E2D0
    /* 5CAB0 8006E2A0 0D80043C */   lui       $a0, %hi(D_800D11D0)
  .L8006E2A4:
    /* 5CAB4 8006E2A4 0D80103C */  lui        $s0, %hi(D_800D11D0)
    /* 5CAB8 8006E2A8 D0111026 */  addiu      $s0, $s0, %lo(D_800D11D0)
    /* 5CABC 8006E2AC 21200002 */  addu       $a0, $s0, $zero
    /* 5CAC0 8006E2B0 21286002 */  addu       $a1, $s3, $zero
    /* 5CAC4 8006E2B4 A652000C */  jal        func_80014A98
    /* 5CAC8 8006E2B8 21300000 */   addu      $a2, $zero, $zero
    /* 5CACC 8006E2BC 040042AE */  sw         $v0, 0x4($s2)
    /* 5CAD0 8006E2C0 21200002 */  addu       $a0, $s0, $zero
    /* 5CAD4 8006E2C4 C652000C */  jal        func_80014B18
    /* 5CAD8 8006E2C8 21284000 */   addu      $a1, $v0, $zero
    /* 5CADC 8006E2CC 0D80043C */  lui        $a0, %hi(D_800D11D0)
  .L8006E2D0:
    /* 5CAE0 8006E2D0 D0118424 */  addiu      $a0, $a0, %lo(D_800D11D0)
    /* 5CAE4 8006E2D4 0400458E */  lw         $a1, 0x4($s2)
    /* 5CAE8 8006E2D8 DA50000C */  jal        func_80014368
    /* 5CAEC 8006E2DC 21302002 */   addu      $a2, $s1, $zero
    /* 5CAF0 8006E2E0 C2B80108 */  j          .L8006E308
    /* 5CAF4 8006E2E4 00000000 */   nop
  .L8006E2E8:
    /* 5CAF8 8006E2E8 0400458E */  lw         $a1, 0x4($s2)
    /* 5CAFC 8006E2EC FFFF1024 */  addiu      $s0, $zero, -0x1
    /* 5CB00 8006E2F0 0500B010 */  beq        $a1, $s0, .L8006E308
    /* 5CB04 8006E2F4 00000000 */   nop
    /* 5CB08 8006E2F8 0D80043C */  lui        $a0, %hi(D_800D11D0)
    /* 5CB0C 8006E2FC DD52000C */  jal        func_80014B74
    /* 5CB10 8006E300 D0118424 */   addiu     $a0, $a0, %lo(D_800D11D0)
    /* 5CB14 8006E304 040050AE */  sw         $s0, 0x4($s2)
  .L8006E308:
    /* 5CB18 8006E308 2400BF8F */  lw         $ra, 0x24($sp)
    /* 5CB1C 8006E30C 2000B48F */  lw         $s4, 0x20($sp)
    /* 5CB20 8006E310 1C00B38F */  lw         $s3, 0x1C($sp)
    /* 5CB24 8006E314 1800B28F */  lw         $s2, 0x18($sp)
    /* 5CB28 8006E318 1400B18F */  lw         $s1, 0x14($sp)
    /* 5CB2C 8006E31C 1000B08F */  lw         $s0, 0x10($sp)
    /* 5CB30 8006E320 0800E003 */  jr         $ra
    /* 5CB34 8006E324 2800BD27 */   addiu     $sp, $sp, 0x28
endlabel func_8006E144
