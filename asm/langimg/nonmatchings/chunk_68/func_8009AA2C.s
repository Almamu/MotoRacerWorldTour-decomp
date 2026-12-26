nonmatching func_8009AA2C, 0x750

glabel func_8009AA2C
    /* 8923C 8009AA2C 98FBBD27 */  addiu      $sp, $sp, -0x468
    /* 89240 8009AA30 6404BFAF */  sw         $ra, 0x464($sp)
    /* 89244 8009AA34 6004BEAF */  sw         $fp, 0x460($sp)
    /* 89248 8009AA38 5C04B7AF */  sw         $s7, 0x45C($sp)
    /* 8924C 8009AA3C 5804B6AF */  sw         $s6, 0x458($sp)
    /* 89250 8009AA40 5404B5AF */  sw         $s5, 0x454($sp)
    /* 89254 8009AA44 5004B4AF */  sw         $s4, 0x450($sp)
    /* 89258 8009AA48 4C04B3AF */  sw         $s3, 0x44C($sp)
    /* 8925C 8009AA4C 4804B2AF */  sw         $s2, 0x448($sp)
    /* 89260 8009AA50 4404B1AF */  sw         $s1, 0x444($sp)
    /* 89264 8009AA54 4004B0AF */  sw         $s0, 0x440($sp)
    /* 89268 8009AA58 800A828C */  lw         $v0, 0xA80($a0)
    /* 8926C 8009AA5C 1800A627 */  addiu      $a2, $sp, 0x18
    /* 89270 8009AA60 6000558C */  lw         $s5, 0x60($v0)
    /* 89274 8009AA64 0D80043C */  lui        $a0, %hi(gCamera)
    /* 89278 8009AA68 6488848C */  lw         $a0, %lo(gCamera)($a0)
    /* 8927C 8009AA6C 6421A58E */  lw         $a1, 0x2164($s5)
    /* 89280 8009AA70 5562000C */  jal        CobjetScreenPosition
    /* 89284 8009AA74 60008424 */   addiu     $a0, $a0, 0x60
    /* 89288 8009AA78 1C00A627 */  addiu      $a2, $sp, 0x1C
    /* 8928C 8009AA7C 0D80043C */  lui        $a0, %hi(gCamera)
    /* 89290 8009AA80 6488848C */  lw         $a0, %lo(gCamera)($a0)
    /* 89294 8009AA84 6821A58E */  lw         $a1, 0x2168($s5)
    /* 89298 8009AA88 5562000C */  jal        CobjetScreenPosition
    /* 8929C 8009AA8C 60008424 */   addiu     $a0, $a0, 0x60
    /* 892A0 8009AA90 1800A787 */  lh         $a3, 0x18($sp)
    /* 892A4 8009AA94 1A00A387 */  lh         $v1, 0x1A($sp)
    /* 892A8 8009AA98 1C00A287 */  lh         $v0, 0x1C($sp)
    /* 892AC 8009AA9C 0A00F824 */  addiu      $t8, $a3, 0xA
    /* 892B0 8009AAA0 21980003 */  addu       $s3, $t8, $zero
    /* 892B4 8009AAA4 F6FF6324 */  addiu      $v1, $v1, -0xA
    /* 892B8 8009AAA8 21B86000 */  addu       $s7, $v1, $zero
    /* 892BC 8009AAAC F6FF5924 */  addiu      $t9, $v0, -0xA
    /* 892C0 8009AAB0 23104700 */  subu       $v0, $v0, $a3
    /* 892C4 8009AAB4 3404A3AF */  sw         $v1, 0x434($sp)
    /* 892C8 8009AAB8 1E00A387 */  lh         $v1, 0x1E($sp)
    /* 892CC 8009AABC ECFF4224 */  addiu      $v0, $v0, -0x14
    /* 892D0 8009AAC0 2804B8AF */  sw         $t8, 0x428($sp)
    /* 892D4 8009AAC4 2C04B9AF */  sw         $t9, 0x42C($sp)
    /* 892D8 8009AAC8 3004A2AF */  sw         $v0, 0x430($sp)
    /* 892DC 8009AACC 0A006324 */  addiu      $v1, $v1, 0xA
    /* 892E0 8009AAD0 23C0E302 */  subu       $t8, $s7, $v1
    /* 892E4 8009AAD4 3804A3AF */  sw         $v1, 0x438($sp)
    /* 892E8 8009AAD8 9C014010 */  beqz       $v0, .L8009B14C
    /* 892EC 8009AADC 3C04B8AF */   sw        $t8, 0x43C($sp)
    /* 892F0 8009AAE0 9A010013 */  beqz       $t8, .L8009B14C
    /* 892F4 8009AAE4 00000000 */   nop
    /* 892F8 8009AAE8 0D80023C */  lui        $v0, %hi(D_800D5F34)
    /* 892FC 8009AAEC 345F428C */  lw         $v0, %lo(D_800D5F34)($v0)
    /* 89300 8009AAF0 0D80063C */  lui        $a2, %hi(D_800D5F50)
    /* 89304 8009AAF4 505FC68C */  lw         $a2, %lo(D_800D5F50)($a2)
    /* 89308 8009AAF8 1400A48E */  lw         $a0, 0x14($s5)
    /* 8930C 8009AAFC 6021A58E */  lw         $a1, 0x2160($s5)
    /* 89310 8009AB00 C0100200 */  sll        $v0, $v0, 3
    /* 89314 8009AB04 2130C200 */  addu       $a2, $a2, $v0
    /* 89318 8009AB08 00210400 */  sll        $a0, $a0, 4
    /* 8931C 8009AB0C 2130C400 */  addu       $a2, $a2, $a0
    /* 89320 8009AB10 4800A28C */  lw         $v0, 0x48($a1)
    /* 89324 8009AB14 0400A58E */  lw         $a1, 0x4($s5)
    /* 89328 8009AB18 0000A48E */  lw         $a0, 0x0($s5)
    /* 8932C 8009AB1C 0000438C */  lw         $v1, 0x0($v0)
    /* 89330 8009AB20 40100600 */  sll        $v0, $a2, 1
    /* 89334 8009AB24 21104600 */  addu       $v0, $v0, $a2
    /* 89338 8009AB28 9401A78C */  lw         $a3, 0x194($a1)
    /* 8933C 8009AB2C FFFF6324 */  addiu      $v1, $v1, -0x1
    /* 89340 8009AB30 80180300 */  sll        $v1, $v1, 2
    /* 89344 8009AB34 2138E300 */  addu       $a3, $a3, $v1
    /* 89348 8009AB38 00190200 */  sll        $v1, $v0, 4
    /* 8934C 8009AB3C 21104300 */  addu       $v0, $v0, $v1
    /* 89350 8009AB40 C0800200 */  sll        $s0, $v0, 3
    /* 89354 8009AB44 21200402 */  addu       $a0, $s0, $a0
    /* 89358 8009AB48 D800E594 */  lhu        $a1, 0xD8($a3)
    /* 8935C 8009AB4C 5400828C */  lw         $v0, 0x54($a0)
    /* 89360 8009AB50 00000000 */  nop
    /* 89364 8009AB54 1800A200 */  mult       $a1, $v0
    /* 89368 8009AB58 0D80033C */  lui        $v1, %hi(D_800C92C8)
    /* 8936C 8009AB5C 6C21A28E */  lw         $v0, 0x216C($s5)
    /* 89370 8009AB60 12300000 */  mflo       $a2
    /* 89374 8009AB64 0200C104 */  bgez       $a2, .L8009AB70
    /* 89378 8009AB68 C8927124 */   addiu     $s1, $v1, %lo(D_800C92C8)
    /* 8937C 8009AB6C FF0FC624 */  addiu      $a2, $a2, 0xFFF
  .L8009AB70:
    /* 89380 8009AB70 21282002 */  addu       $a1, $s1, $zero
    /* 89384 8009AB74 0C00448C */  lw         $a0, 0xC($v0)
    /* 89388 8009AB78 96D9020C */  jal        sprintf
    /* 8938C 8009AB7C 03330600 */   sra       $a2, $a2, 12
    /* 89390 8009AB80 6021A38E */  lw         $v1, 0x2160($s5)
    /* 89394 8009AB84 00000000 */  nop
    /* 89398 8009AB88 4800628C */  lw         $v0, 0x48($v1)
    /* 8939C 8009AB8C 0000A38E */  lw         $v1, 0x0($s5)
    /* 893A0 8009AB90 0400A58E */  lw         $a1, 0x4($s5)
    /* 893A4 8009AB94 21180302 */  addu       $v1, $s0, $v1
    /* 893A8 8009AB98 0000448C */  lw         $a0, 0x0($v0)
    /* 893AC 8009AB9C 9401A28C */  lw         $v0, 0x194($a1)
    /* 893B0 8009ABA0 FFFF8424 */  addiu      $a0, $a0, -0x1
    /* 893B4 8009ABA4 80200400 */  sll        $a0, $a0, 2
    /* 893B8 8009ABA8 21104400 */  addu       $v0, $v0, $a0
    /* 893BC 8009ABAC DA004594 */  lhu        $a1, 0xDA($v0)
    /* 893C0 8009ABB0 3400648C */  lw         $a0, 0x34($v1)
    /* 893C4 8009ABB4 00000000 */  nop
    /* 893C8 8009ABB8 1800A400 */  mult       $a1, $a0
    /* 893CC 8009ABBC 7021A28E */  lw         $v0, 0x2170($s5)
    /* 893D0 8009ABC0 12300000 */  mflo       $a2
    /* 893D4 8009ABC4 0200C104 */  bgez       $a2, .L8009ABD0
    /* 893D8 8009ABC8 00000000 */   nop
    /* 893DC 8009ABCC FF0FC624 */  addiu      $a2, $a2, 0xFFF
  .L8009ABD0:
    /* 893E0 8009ABD0 21282002 */  addu       $a1, $s1, $zero
    /* 893E4 8009ABD4 0C00448C */  lw         $a0, 0xC($v0)
    /* 893E8 8009ABD8 96D9020C */  jal        sprintf
    /* 893EC 8009ABDC 03330600 */   sra       $a2, $a2, 12
    /* 893F0 8009ABE0 0000A28E */  lw         $v0, 0x0($s5)
    /* 893F4 8009ABE4 7421A38E */  lw         $v1, 0x2174($s5)
    /* 893F8 8009ABE8 21100202 */  addu       $v0, $s0, $v0
    /* 893FC 8009ABEC 0C00648C */  lw         $a0, 0xC($v1)
    /* 89400 8009ABF0 3400468C */  lw         $a2, 0x34($v0)
    /* 89404 8009ABF4 96D9020C */  jal        sprintf
    /* 89408 8009ABF8 21282002 */   addu      $a1, $s1, $zero
    /* 8940C 8009ABFC A800A38E */  lw         $v1, 0xA8($s5)
    /* 89410 8009AC00 B000A28E */  lw         $v0, 0xB0($s5)
    /* 89414 8009AC04 3004B88F */  lw         $t8, 0x430($sp)
    /* 89418 8009AC08 23186200 */  subu       $v1, $v1, $v0
    /* 8941C 8009AC0C 1A007800 */  div        $zero, $v1, $t8
    /* 89420 8009AC10 12C00000 */  mflo       $t8
    /* 89424 8009AC14 21A00000 */  addu       $s4, $zero, $zero
    /* 89428 8009AC18 21F00000 */  addu       $fp, $zero, $zero
    /* 8942C 8009AC1C 2004B8AF */  sw         $t8, 0x420($sp)
    /* 89430 8009AC20 AC00A28E */  lw         $v0, 0xAC($s5)
    /* 89434 8009AC24 B400A38E */  lw         $v1, 0xB4($s5)
    /* 89438 8009AC28 3C04B88F */  lw         $t8, 0x43C($sp)
    /* 8943C 8009AC2C 23104300 */  subu       $v0, $v0, $v1
    /* 89440 8009AC30 1A005800 */  div        $zero, $v0, $t8
    /* 89444 8009AC34 12C00000 */  mflo       $t8
    /* 89448 8009AC38 00000000 */  nop
    /* 8944C 8009AC3C 2404B8AF */  sw         $t8, 0x424($sp)
  .L8009AC40:
    /* 89450 8009AC40 6021A28E */  lw         $v0, 0x2160($s5)
    /* 89454 8009AC44 0400A58E */  lw         $a1, 0x4($s5)
    /* 89458 8009AC48 4800438C */  lw         $v1, 0x48($v0)
    /* 8945C 8009AC4C 9401A78C */  lw         $a3, 0x194($a1)
    /* 89460 8009AC50 0000648C */  lw         $a0, 0x0($v1)
    /* 89464 8009AC54 B000A38E */  lw         $v1, 0xB0($s5)
    /* 89468 8009AC58 FFFF8424 */  addiu      $a0, $a0, -0x1
    /* 8946C 8009AC5C 80200400 */  sll        $a0, $a0, 2
    /* 89470 8009AC60 21209E00 */  addu       $a0, $a0, $fp
    /* 89474 8009AC64 2110E400 */  addu       $v0, $a3, $a0
    /* 89478 8009AC68 C6004594 */  lhu        $a1, 0xC6($v0)
    /* 8947C 8009AC6C 2004B88F */  lw         $t8, 0x420($sp)
    /* 89480 8009AC70 2328A300 */  subu       $a1, $a1, $v1
    /* 89484 8009AC74 1A00B800 */  div        $zero, $a1, $t8
    /* 89488 8009AC78 12280000 */  mflo       $a1
    /* 8948C 8009AC7C 21384000 */  addu       $a3, $v0, $zero
    /* 89490 8009AC80 C400E294 */  lhu        $v0, 0xC4($a3)
    /* 89494 8009AC84 B400A38E */  lw         $v1, 0xB4($s5)
    /* 89498 8009AC88 2404B88F */  lw         $t8, 0x424($sp)
    /* 8949C 8009AC8C 23104300 */  subu       $v0, $v0, $v1
    /* 894A0 8009AC90 1A005800 */  div        $zero, $v0, $t8
    /* 894A4 8009AC94 12100000 */  mflo       $v0
    /* 894A8 8009AC98 2804B98F */  lw         $t9, 0x428($sp)
    /* 894AC 8009AC9C 3404B88F */  lw         $t8, 0x434($sp)
    /* 894B0 8009ACA0 2188B900 */  addu       $s1, $a1, $t9
    /* 894B4 8009ACA4 53008012 */  beqz       $s4, .L8009ADF4
    /* 894B8 8009ACA8 23B00203 */   subu      $s6, $t8, $v0
    /* 894BC 8009ACAC 01001924 */  addiu      $t9, $zero, 0x1
    /* 894C0 8009ACB0 13009916 */  bne        $s4, $t9, .L8009AD00
    /* 894C4 8009ACB4 2A103302 */   slt       $v0, $s1, $s3
    /* 894C8 8009ACB8 21004014 */  bnez       $v0, .L8009AD40
    /* 894CC 8009ACBC 21806002 */   addu      $s0, $s3, $zero
    /* 894D0 8009ACC0 2000B227 */  addiu      $s2, $sp, 0x20
  .L8009ACC4:
    /* 894D4 8009ACC4 21200002 */  addu       $a0, $s0, $zero
    /* 894D8 8009ACC8 21286002 */  addu       $a1, $s3, $zero
    /* 894DC 8009ACCC 21302002 */  addu       $a2, $s1, $zero
    /* 894E0 8009ACD0 2138E002 */  addu       $a3, $s7, $zero
    /* 894E4 8009ACD4 696A020C */  jal        func_8009A9A4
    /* 894E8 8009ACD8 1000B6AF */   sw        $s6, 0x10($sp)
    /* 894EC 8009ACDC 23181302 */  subu       $v1, $s0, $s3
    /* 894F0 8009ACE0 01001026 */  addiu      $s0, $s0, 0x1
    /* 894F4 8009ACE4 80180300 */  sll        $v1, $v1, 2
    /* 894F8 8009ACE8 21184302 */  addu       $v1, $s2, $v1
    /* 894FC 8009ACEC 2A203002 */  slt        $a0, $s1, $s0
    /* 89500 8009ACF0 F4FF8010 */  beqz       $a0, .L8009ACC4
    /* 89504 8009ACF4 000062AC */   sw        $v0, 0x0($v1)
    /* 89508 8009ACF8 516B0208 */  j          .L8009AD44
    /* 8950C 8009ACFC 21806002 */   addu      $s0, $s3, $zero
  .L8009AD00:
    /* 89510 8009AD00 0F004014 */  bnez       $v0, .L8009AD40
    /* 89514 8009AD04 21806002 */   addu      $s0, $s3, $zero
    /* 89518 8009AD08 2000B227 */  addiu      $s2, $sp, 0x20
  .L8009AD0C:
    /* 8951C 8009AD0C 21200002 */  addu       $a0, $s0, $zero
    /* 89520 8009AD10 21282002 */  addu       $a1, $s1, $zero
    /* 89524 8009AD14 21306002 */  addu       $a2, $s3, $zero
    /* 89528 8009AD18 2138C002 */  addu       $a3, $s6, $zero
    /* 8952C 8009AD1C 696A020C */  jal        func_8009A9A4
    /* 89530 8009AD20 1000B7AF */   sw        $s7, 0x10($sp)
    /* 89534 8009AD24 23181302 */  subu       $v1, $s0, $s3
    /* 89538 8009AD28 01001026 */  addiu      $s0, $s0, 0x1
    /* 8953C 8009AD2C 80180300 */  sll        $v1, $v1, 2
    /* 89540 8009AD30 21184302 */  addu       $v1, $s2, $v1
    /* 89544 8009AD34 2A203002 */  slt        $a0, $s1, $s0
    /* 89548 8009AD38 F4FF8010 */  beqz       $a0, .L8009AD0C
    /* 8954C 8009AD3C 000062AC */   sw        $v0, 0x0($v1)
  .L8009AD40:
    /* 89550 8009AD40 21806002 */  addu       $s0, $s3, $zero
  .L8009AD44:
    /* 89554 8009AD44 2A107102 */  slt        $v0, $s3, $s1
    /* 89558 8009AD48 2A004010 */  beqz       $v0, .L8009ADF4
    /* 8955C 8009AD4C 23101302 */   subu      $v0, $s0, $s3
    /* 89560 8009AD50 2000A927 */  addiu      $t1, $sp, 0x20
    /* 89564 8009AD54 00030A3C */  lui        $t2, (0x3000000 >> 16)
    /* 89568 8009AD58 0040083C */  lui        $t0, (0x4000FFFF >> 16)
    /* 8956C 8009AD5C FFFF0835 */  ori        $t0, $t0, (0x4000FFFF & 0xFFFF)
  .L8009AD60:
    /* 89570 8009AD60 80180200 */  sll        $v1, $v0, 2
    /* 89574 8009AD64 21182301 */  addu       $v1, $t1, $v1
    /* 89578 8009AD68 01004224 */  addiu      $v0, $v0, 0x1
    /* 8957C 8009AD6C 80100200 */  sll        $v0, $v0, 2
    /* 89580 8009AD70 21102201 */  addu       $v0, $t1, $v0
    /* 89584 8009AD74 0000458C */  lw         $a1, 0x0($v0)
    /* 89588 8009AD78 FFFF0232 */  andi       $v0, $s0, 0xFFFF
    /* 8958C 8009AD7C 01000726 */  addiu      $a3, $s0, 0x1
    /* 89590 8009AD80 0000648C */  lw         $a0, 0x0($v1)
    /* 89594 8009AD84 FFFFE330 */  andi       $v1, $a3, 0xFFFF
    /* 89598 8009AD88 0D80063C */  lui        $a2, %hi(gPacketNext)
    /* 8959C 8009AD8C 708CC68C */  lw         $a2, %lo(gPacketNext)($a2)
    /* 895A0 8009AD90 00240400 */  sll        $a0, $a0, 16
    /* 895A4 8009AD94 25104400 */  or         $v0, $v0, $a0
    /* 895A8 8009AD98 002C0500 */  sll        $a1, $a1, 16
    /* 895AC 8009AD9C 25186500 */  or         $v1, $v1, $a1
    /* 895B0 8009ADA0 0000CAAC */  sw         $t2, 0x0($a2)
    /* 895B4 8009ADA4 0400C8AC */  sw         $t0, 0x4($a2)
    /* 895B8 8009ADA8 0800C2AC */  sw         $v0, 0x8($a2)
    /* 895BC 8009ADAC 0C00C3AC */  sw         $v1, 0xC($a2)
    /* 895C0 8009ADB0 0D80023C */  lui        $v0, %hi(gOt)
    /* 895C4 8009ADB4 C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 895C8 8009ADB8 0D80183C */  lui        $t8, %hi(gPacketNext)
    /* 895CC 8009ADBC 708C188F */  lw         $t8, %lo(gPacketNext)($t8)
    /* 895D0 8009ADC0 04004224 */  addiu      $v0, $v0, 0x4
    /* 895D4 8009ADC4 02004588 */  lwl        $a1, 0x2($v0)
    /* 895D8 8009ADC8 00221800 */  sll        $a0, $t8, 8
    /* 895DC 8009ADCC 020005AB */  swl        $a1, 0x2($t8)
    /* 895E0 8009ADD0 020044A8 */  swl        $a0, 0x2($v0)
    /* 895E4 8009ADD4 21180003 */  addu       $v1, $t8, $zero
    /* 895E8 8009ADD8 2180E000 */  addu       $s0, $a3, $zero
    /* 895EC 8009ADDC 10006324 */  addiu      $v1, $v1, 0x10
    /* 895F0 8009ADE0 2A101102 */  slt        $v0, $s0, $s1
    /* 895F4 8009ADE4 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 895F8 8009ADE8 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 895FC 8009ADEC DCFF4014 */  bnez       $v0, .L8009AD60
    /* 89600 8009ADF0 23101302 */   subu      $v0, $s0, $s3
  .L8009ADF4:
    /* 89604 8009ADF4 21982002 */  addu       $s3, $s1, $zero
    /* 89608 8009ADF8 21B8C002 */  addu       $s7, $s6, $zero
    /* 8960C 8009ADFC 01009426 */  addiu      $s4, $s4, 0x1
    /* 89610 8009AE00 0300822A */  slti       $v0, $s4, 0x3
    /* 89614 8009AE04 8EFF4014 */  bnez       $v0, .L8009AC40
    /* 89618 8009AE08 1400DE27 */   addiu     $fp, $fp, 0x14
    /* 8961C 8009AE0C 5555053C */  lui        $a1, (0x55555555 >> 16)
    /* 89620 8009AE10 5555A534 */  ori        $a1, $a1, (0x55555555 & 0xFFFF)
    /* 89624 8009AE14 0048033C */  lui        $v1, (0x4800FF00 >> 16)
    /* 89628 8009AE18 00FF6334 */  ori        $v1, $v1, (0x4800FF00 & 0xFFFF)
    /* 8962C 8009AE1C 0D80063C */  lui        $a2, %hi(gPacketNext)
    /* 89630 8009AE20 708CC68C */  lw         $a2, %lo(gPacketNext)($a2)
    /* 89634 8009AE24 0005023C */  lui        $v0, (0x5000000 >> 16)
    /* 89638 8009AE28 0000C2AC */  sw         $v0, 0x0($a2)
    /* 8963C 8009AE2C 1400C5AC */  sw         $a1, 0x14($a2)
    /* 89640 8009AE30 0400C3AC */  sw         $v1, 0x4($a2)
    /* 89644 8009AE34 2804B98F */  lw         $t9, 0x428($sp)
    /* 89648 8009AE38 3804B88F */  lw         $t8, 0x438($sp)
    /* 8964C 8009AE3C FFFF2433 */  andi       $a0, $t9, 0xFFFF
    /* 89650 8009AE40 008C1800 */  sll        $s1, $t8, 16
    /* 89654 8009AE44 25109100 */  or         $v0, $a0, $s1
    /* 89658 8009AE48 0800C2AC */  sw         $v0, 0x8($a2)
    /* 8965C 8009AE4C 3404B98F */  lw         $t9, 0x434($sp)
    /* 89660 8009AE50 00000000 */  nop
    /* 89664 8009AE54 001C1900 */  sll        $v1, $t9, 16
    /* 89668 8009AE58 25208300 */  or         $a0, $a0, $v1
    /* 8966C 8009AE5C 0C00C4AC */  sw         $a0, 0xC($a2)
    /* 89670 8009AE60 2C04B88F */  lw         $t8, 0x42C($sp)
    /* 89674 8009AE64 00000000 */  nop
    /* 89678 8009AE68 FFFF0733 */  andi       $a3, $t8, 0xFFFF
    /* 8967C 8009AE6C 2518E300 */  or         $v1, $a3, $v1
    /* 89680 8009AE70 1000C3AC */  sw         $v1, 0x10($a2)
    /* 89684 8009AE74 0D80023C */  lui        $v0, %hi(gOt)
    /* 89688 8009AE78 C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 8968C 8009AE7C 0D80193C */  lui        $t9, %hi(gPacketNext)
    /* 89690 8009AE80 708C398F */  lw         $t9, %lo(gPacketNext)($t9)
    /* 89694 8009AE84 04004224 */  addiu      $v0, $v0, 0x4
    /* 89698 8009AE88 02004588 */  lwl        $a1, 0x2($v0)
    /* 8969C 8009AE8C 00221900 */  sll        $a0, $t9, 8
    /* 896A0 8009AE90 020025AB */  swl        $a1, 0x2($t9)
    /* 896A4 8009AE94 020044A8 */  swl        $a0, 0x2($v0)
    /* 896A8 8009AE98 21182003 */  addu       $v1, $t9, $zero
    /* 896AC 8009AE9C 3404B48F */  lw         $s4, 0x434($sp)
    /* 896B0 8009AEA0 3804B88F */  lw         $t8, 0x438($sp)
    /* 896B4 8009AEA4 18006324 */  addiu      $v1, $v1, 0x18
    /* 896B8 8009AEA8 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 896BC 8009AEAC 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 896C0 8009AEB0 2A101403 */  slt        $v0, $t8, $s4
    /* 896C4 8009AEB4 50004010 */  beqz       $v0, .L8009AFF8
    /* 896C8 8009AEB8 6666043C */   lui       $a0, (0x66666667 >> 16)
    /* 896CC 8009AEBC 00030C3C */  lui        $t4, (0x3000000 >> 16)
    /* 896D0 8009AEC0 00420B3C */  lui        $t3, (0x4200FF00 >> 16)
    /* 896D4 8009AEC4 67668434 */  ori        $a0, $a0, (0x66666667 & 0xFFFF)
    /* 896D8 8009AEC8 00FF6B35 */  ori        $t3, $t3, (0x4200FF00 & 0xFFFF)
    /* 896DC 8009AECC 3C04B88F */  lw         $t8, 0x43C($sp)
    /* 896E0 8009AED0 2178E000 */  addu       $t7, $a3, $zero
    /* 896E4 8009AED4 18000403 */  mult       $t8, $a0
    /* 896E8 8009AED8 0001123C */  lui        $s2, (0x1000000 >> 16)
    /* 896EC 8009AEDC 00E10A3C */  lui        $t2, (0xE1000200 >> 16)
    /* 896F0 8009AEE0 00024A35 */  ori        $t2, $t2, (0xE1000200 & 0xFFFF)
    /* 896F4 8009AEE4 0040093C */  lui        $t1, (0x4000FF00 >> 16)
    /* 896F8 8009AEE8 2804B98F */  lw         $t9, 0x428($sp)
    /* 896FC 8009AEEC 00FF2935 */  ori        $t1, $t1, (0x4000FF00 & 0xFFFF)
    /* 89700 8009AEF0 FEFF2227 */  addiu      $v0, $t9, -0x2
    /* 89704 8009AEF4 FFFF5030 */  andi       $s0, $v0, 0xFFFF
    /* 89708 8009AEF8 02002227 */  addiu      $v0, $t9, 0x2
    /* 8970C 8009AEFC FFFF4E30 */  andi       $t6, $v0, 0xFFFF
    /* 89710 8009AF00 C31F1800 */  sra        $v1, $t8, 31
    /* 89714 8009AF04 10200000 */  mfhi       $a0
    /* 89718 8009AF08 43200400 */  sra        $a0, $a0, 1
    /* 8971C 8009AF0C 23688300 */  subu       $t5, $a0, $v1
    /* 89720 8009AF10 003C1400 */  sll        $a3, $s4, 16
  .L8009AF14:
    /* 89724 8009AF14 25400702 */  or         $t0, $s0, $a3
    /* 89728 8009AF18 0D80043C */  lui        $a0, %hi(gPacketNext)
    /* 8972C 8009AF1C 708C848C */  lw         $a0, %lo(gPacketNext)($a0)
    /* 89730 8009AF20 2518E701 */  or         $v1, $t7, $a3
    /* 89734 8009AF24 00008CAC */  sw         $t4, 0x0($a0)
    /* 89738 8009AF28 04008BAC */  sw         $t3, 0x4($a0)
    /* 8973C 8009AF2C 080088AC */  sw         $t0, 0x8($a0)
    /* 89740 8009AF30 0C0083AC */  sw         $v1, 0xC($a0)
    /* 89744 8009AF34 0D80023C */  lui        $v0, %hi(gOt)
    /* 89748 8009AF38 C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 8974C 8009AF3C 0D80183C */  lui        $t8, %hi(gPacketNext)
    /* 89750 8009AF40 708C188F */  lw         $t8, %lo(gPacketNext)($t8)
    /* 89754 8009AF44 04004224 */  addiu      $v0, $v0, 0x4
    /* 89758 8009AF48 02004588 */  lwl        $a1, 0x2($v0)
    /* 8975C 8009AF4C 00221800 */  sll        $a0, $t8, 8
    /* 89760 8009AF50 020005AB */  swl        $a1, 0x2($t8)
    /* 89764 8009AF54 020044A8 */  swl        $a0, 0x2($v0)
    /* 89768 8009AF58 21180003 */  addu       $v1, $t8, $zero
    /* 8976C 8009AF5C 100072AC */  sw         $s2, 0x10($v1)
    /* 89770 8009AF60 10006324 */  addiu      $v1, $v1, 0x10
    /* 89774 8009AF64 04006AAC */  sw         $t2, 0x4($v1)
    /* 89778 8009AF68 0D80023C */  lui        $v0, %hi(gOt)
    /* 8977C 8009AF6C C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 89780 8009AF70 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 89784 8009AF74 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 89788 8009AF78 04004224 */  addiu      $v0, $v0, 0x4
    /* 8978C 8009AF7C 02004588 */  lwl        $a1, 0x2($v0)
    /* 89790 8009AF80 00220300 */  sll        $a0, $v1, 8
    /* 89794 8009AF84 020065A8 */  swl        $a1, 0x2($v1)
    /* 89798 8009AF88 020044A8 */  swl        $a0, 0x2($v0)
    /* 8979C 8009AF8C 21306000 */  addu       $a2, $v1, $zero
    /* 897A0 8009AF90 0800C324 */  addiu      $v1, $a2, 0x8
    /* 897A4 8009AF94 2538C701 */  or         $a3, $t6, $a3
    /* 897A8 8009AF98 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 897AC 8009AF9C 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 897B0 8009AFA0 0800CCAC */  sw         $t4, 0x8($a2)
    /* 897B4 8009AFA4 040069AC */  sw         $t1, 0x4($v1)
    /* 897B8 8009AFA8 080068AC */  sw         $t0, 0x8($v1)
    /* 897BC 8009AFAC 0C0067AC */  sw         $a3, 0xC($v1)
    /* 897C0 8009AFB0 0D80023C */  lui        $v0, %hi(gOt)
    /* 897C4 8009AFB4 C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 897C8 8009AFB8 0D80193C */  lui        $t9, %hi(gPacketNext)
    /* 897CC 8009AFBC 708C398F */  lw         $t9, %lo(gPacketNext)($t9)
    /* 897D0 8009AFC0 04004224 */  addiu      $v0, $v0, 0x4
    /* 897D4 8009AFC4 02004588 */  lwl        $a1, 0x2($v0)
    /* 897D8 8009AFC8 00221900 */  sll        $a0, $t9, 8
    /* 897DC 8009AFCC 020025AB */  swl        $a1, 0x2($t9)
    /* 897E0 8009AFD0 020044A8 */  swl        $a0, 0x2($v0)
    /* 897E4 8009AFD4 21182003 */  addu       $v1, $t9, $zero
    /* 897E8 8009AFD8 23A08D02 */  subu       $s4, $s4, $t5
    /* 897EC 8009AFDC 3804B88F */  lw         $t8, 0x438($sp)
    /* 897F0 8009AFE0 10006324 */  addiu      $v1, $v1, 0x10
    /* 897F4 8009AFE4 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 897F8 8009AFE8 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 897FC 8009AFEC 2A101403 */  slt        $v0, $t8, $s4
    /* 89800 8009AFF0 C8FF4014 */  bnez       $v0, .L8009AF14
    /* 89804 8009AFF4 003C1400 */   sll       $a3, $s4, 16
  .L8009AFF8:
    /* 89808 8009AFF8 2804B48F */  lw         $s4, 0x428($sp)
    /* 8980C 8009AFFC 2C04B98F */  lw         $t9, 0x42C($sp)
    /* 89810 8009B000 00000000 */  nop
    /* 89814 8009B004 2A109902 */  slt        $v0, $s4, $t9
    /* 89818 8009B008 50004010 */  beqz       $v0, .L8009B14C
    /* 8981C 8009B00C 6666043C */   lui       $a0, (0x66666667 >> 16)
    /* 89820 8009B010 00030C3C */  lui        $t4, (0x3000000 >> 16)
    /* 89824 8009B014 00420B3C */  lui        $t3, (0x4200FF00 >> 16)
    /* 89828 8009B018 67668434 */  ori        $a0, $a0, (0x66666667 & 0xFFFF)
    /* 8982C 8009B01C 00FF6B35 */  ori        $t3, $t3, (0x4200FF00 & 0xFFFF)
    /* 89830 8009B020 3004B88F */  lw         $t8, 0x430($sp)
    /* 89834 8009B024 21782002 */  addu       $t7, $s1, $zero
    /* 89838 8009B028 18000403 */  mult       $t8, $a0
    /* 8983C 8009B02C 0001113C */  lui        $s1, (0x1000000 >> 16)
    /* 89840 8009B030 00E10A3C */  lui        $t2, (0xE1000200 >> 16)
    /* 89844 8009B034 00024A35 */  ori        $t2, $t2, (0xE1000200 & 0xFFFF)
    /* 89848 8009B038 0040093C */  lui        $t1, (0x4000FF00 >> 16)
    /* 8984C 8009B03C 3404B98F */  lw         $t9, 0x434($sp)
    /* 89850 8009B040 00FF2935 */  ori        $t1, $t1, (0x4000FF00 & 0xFFFF)
    /* 89854 8009B044 FEFF2227 */  addiu      $v0, $t9, -0x2
    /* 89858 8009B048 00840200 */  sll        $s0, $v0, 16
    /* 8985C 8009B04C 02002227 */  addiu      $v0, $t9, 0x2
    /* 89860 8009B050 00740200 */  sll        $t6, $v0, 16
    /* 89864 8009B054 C31F1800 */  sra        $v1, $t8, 31
    /* 89868 8009B058 10200000 */  mfhi       $a0
    /* 8986C 8009B05C 43200400 */  sra        $a0, $a0, 1
    /* 89870 8009B060 23688300 */  subu       $t5, $a0, $v1
    /* 89874 8009B064 FFFF8732 */  andi       $a3, $s4, 0xFFFF
  .L8009B068:
    /* 89878 8009B068 2540F000 */  or         $t0, $a3, $s0
    /* 8987C 8009B06C 0D80043C */  lui        $a0, %hi(gPacketNext)
    /* 89880 8009B070 708C848C */  lw         $a0, %lo(gPacketNext)($a0)
    /* 89884 8009B074 2518EF00 */  or         $v1, $a3, $t7
    /* 89888 8009B078 00008CAC */  sw         $t4, 0x0($a0)
    /* 8988C 8009B07C 04008BAC */  sw         $t3, 0x4($a0)
    /* 89890 8009B080 080088AC */  sw         $t0, 0x8($a0)
    /* 89894 8009B084 0C0083AC */  sw         $v1, 0xC($a0)
    /* 89898 8009B088 0D80023C */  lui        $v0, %hi(gOt)
    /* 8989C 8009B08C C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 898A0 8009B090 0D80183C */  lui        $t8, %hi(gPacketNext)
    /* 898A4 8009B094 708C188F */  lw         $t8, %lo(gPacketNext)($t8)
    /* 898A8 8009B098 04004224 */  addiu      $v0, $v0, 0x4
    /* 898AC 8009B09C 02004588 */  lwl        $a1, 0x2($v0)
    /* 898B0 8009B0A0 00221800 */  sll        $a0, $t8, 8
    /* 898B4 8009B0A4 020005AB */  swl        $a1, 0x2($t8)
    /* 898B8 8009B0A8 020044A8 */  swl        $a0, 0x2($v0)
    /* 898BC 8009B0AC 21180003 */  addu       $v1, $t8, $zero
    /* 898C0 8009B0B0 100071AC */  sw         $s1, 0x10($v1)
    /* 898C4 8009B0B4 10006324 */  addiu      $v1, $v1, 0x10
    /* 898C8 8009B0B8 04006AAC */  sw         $t2, 0x4($v1)
    /* 898CC 8009B0BC 0D80023C */  lui        $v0, %hi(gOt)
    /* 898D0 8009B0C0 C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 898D4 8009B0C4 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 898D8 8009B0C8 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 898DC 8009B0CC 04004224 */  addiu      $v0, $v0, 0x4
    /* 898E0 8009B0D0 02004588 */  lwl        $a1, 0x2($v0)
    /* 898E4 8009B0D4 00220300 */  sll        $a0, $v1, 8
    /* 898E8 8009B0D8 020065A8 */  swl        $a1, 0x2($v1)
    /* 898EC 8009B0DC 020044A8 */  swl        $a0, 0x2($v0)
    /* 898F0 8009B0E0 21306000 */  addu       $a2, $v1, $zero
    /* 898F4 8009B0E4 0800C324 */  addiu      $v1, $a2, 0x8
    /* 898F8 8009B0E8 2538EE00 */  or         $a3, $a3, $t6
    /* 898FC 8009B0EC 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 89900 8009B0F0 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 89904 8009B0F4 0800CCAC */  sw         $t4, 0x8($a2)
    /* 89908 8009B0F8 040069AC */  sw         $t1, 0x4($v1)
    /* 8990C 8009B0FC 080068AC */  sw         $t0, 0x8($v1)
    /* 89910 8009B100 0C0067AC */  sw         $a3, 0xC($v1)
    /* 89914 8009B104 0D80023C */  lui        $v0, %hi(gOt)
    /* 89918 8009B108 C0BD428C */  lw         $v0, %lo(gOt)($v0)
    /* 8991C 8009B10C 0D80193C */  lui        $t9, %hi(gPacketNext)
    /* 89920 8009B110 708C398F */  lw         $t9, %lo(gPacketNext)($t9)
    /* 89924 8009B114 04004224 */  addiu      $v0, $v0, 0x4
    /* 89928 8009B118 02004588 */  lwl        $a1, 0x2($v0)
    /* 8992C 8009B11C 00221900 */  sll        $a0, $t9, 8
    /* 89930 8009B120 020025AB */  swl        $a1, 0x2($t9)
    /* 89934 8009B124 020044A8 */  swl        $a0, 0x2($v0)
    /* 89938 8009B128 21182003 */  addu       $v1, $t9, $zero
    /* 8993C 8009B12C 21A08D02 */  addu       $s4, $s4, $t5
    /* 89940 8009B130 2C04B88F */  lw         $t8, 0x42C($sp)
    /* 89944 8009B134 10006324 */  addiu      $v1, $v1, 0x10
    /* 89948 8009B138 0D80013C */  lui        $at, %hi(gPacketNext)
    /* 8994C 8009B13C 708C23AC */  sw         $v1, %lo(gPacketNext)($at)
    /* 89950 8009B140 2A109802 */  slt        $v0, $s4, $t8
    /* 89954 8009B144 C8FF4014 */  bnez       $v0, .L8009B068
    /* 89958 8009B148 FFFF8732 */   andi      $a3, $s4, 0xFFFF
  .L8009B14C:
    /* 8995C 8009B14C 6404BF8F */  lw         $ra, 0x464($sp)
    /* 89960 8009B150 6004BE8F */  lw         $fp, 0x460($sp)
    /* 89964 8009B154 5C04B78F */  lw         $s7, 0x45C($sp)
    /* 89968 8009B158 5804B68F */  lw         $s6, 0x458($sp)
    /* 8996C 8009B15C 5404B58F */  lw         $s5, 0x454($sp)
    /* 89970 8009B160 5004B48F */  lw         $s4, 0x450($sp)
    /* 89974 8009B164 4C04B38F */  lw         $s3, 0x44C($sp)
    /* 89978 8009B168 4804B28F */  lw         $s2, 0x448($sp)
    /* 8997C 8009B16C 4404B18F */  lw         $s1, 0x444($sp)
    /* 89980 8009B170 4004B08F */  lw         $s0, 0x440($sp)
    /* 89984 8009B174 0800E003 */  jr         $ra
    /* 89988 8009B178 6804BD27 */   addiu     $sp, $sp, 0x468
endlabel func_8009AA2C
