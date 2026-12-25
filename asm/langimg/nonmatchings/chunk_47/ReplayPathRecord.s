nonmatching ReplayPathRecord, 0x268

glabel ReplayPathRecord
    /* 5EB24 80070314 90FFBD27 */  addiu      $sp, $sp, -0x70
    /* 5EB28 80070318 6000B4AF */  sw         $s4, 0x60($sp)
    /* 5EB2C 8007031C 21A08000 */  addu       $s4, $a0, $zero
    /* 5EB30 80070320 08008426 */  addiu      $a0, $s4, 0x8
    /* 5EB34 80070324 5000B0AF */  sw         $s0, 0x50($sp)
    /* 5EB38 80070328 2180A000 */  addu       $s0, $a1, $zero
    /* 5EB3C 8007032C 6800BFAF */  sw         $ra, 0x68($sp)
    /* 5EB40 80070330 6400B5AF */  sw         $s5, 0x64($sp)
    /* 5EB44 80070334 5C00B3AF */  sw         $s3, 0x5C($sp)
    /* 5EB48 80070338 5800B2AF */  sw         $s2, 0x58($sp)
    /* 5EB4C 8007033C 5400B1AF */  sw         $s1, 0x54($sp)
    /* 5EB50 80070340 7800A6AF */  sw         $a2, 0x78($sp)
    /* 5EB54 80070344 215A020C */  jal        BitStreamHasBuffer
    /* 5EB58 80070348 7C00A7AF */   sw        $a3, 0x7C($sp)
    /* 5EB5C 8007034C 82004010 */  beqz       $v0, .L80070558
    /* 5EB60 80070350 00000000 */   nop
    /* 5EB64 80070354 5EBF010C */  jal        ReplayPathHasRoom
    /* 5EB68 80070358 21208002 */   addu      $a0, $s4, $zero
    /* 5EB6C 8007035C 7E004014 */  bnez       $v0, .L80070558
    /* 5EB70 80070360 00000000 */   nop
    /* 5EB74 80070364 E800828E */  lw         $v0, 0xE8($s4)
    /* 5EB78 80070368 3000838E */  lw         $v1, 0x30($s4)
    /* 5EB7C 8007036C 21105000 */  addu       $v0, $v0, $s0
    /* 5EB80 80070370 77006014 */  bnez       $v1, .L80070550
    /* 5EB84 80070374 E80082AE */   sw        $v0, 0xE8($s4)
    /* 5EB88 80070378 2800A427 */  addiu      $a0, $sp, 0x28
    /* 5EB8C 8007037C 32000524 */  addiu      $a1, $zero, 0x32
    /* 5EB90 80070380 7800AD8F */  lw         $t5, 0x78($sp)
    /* 5EB94 80070384 7C00AE8F */  lw         $t6, 0x7C($sp)
    /* 5EB98 80070388 8000AF8F */  lw         $t7, 0x80($sp)
    /* 5EB9C 8007038C 2800ADAF */  sw         $t5, 0x28($sp)
    /* 5EBA0 80070390 2C00AEAF */  sw         $t6, 0x2C($sp)
    /* 5EBA4 80070394 3000AFAF */  sw         $t7, 0x30($sp)
    /* 5EBA8 80070398 8700AD8B */  lwl        $t5, 0x87($sp)
    /* 5EBAC 8007039C 8400AD9B */  lwr        $t5, 0x84($sp)
    /* 5EBB0 800703A0 8B00AE8B */  lwl        $t6, 0x8B($sp)
    /* 5EBB4 800703A4 8800AE9B */  lwr        $t6, 0x88($sp)
    /* 5EBB8 800703A8 3B00ADAB */  swl        $t5, 0x3B($sp)
    /* 5EBBC 800703AC 3800ADBB */  swr        $t5, 0x38($sp)
    /* 5EBC0 800703B0 3F00AEAB */  swl        $t6, 0x3F($sp)
    /* 5EBC4 800703B4 3C00AEBB */  swr        $t6, 0x3C($sp)
    /* 5EBC8 800703B8 7165020C */  jal        VecMulFix
    /* 5EBCC 800703BC 1000B327 */   addiu     $s3, $sp, 0x10
    /* 5EBD0 800703C0 4000A427 */  addiu      $a0, $sp, 0x40
    /* 5EBD4 800703C4 64008B26 */  addiu      $t3, $s4, 0x64
    /* 5EBD8 800703C8 21286001 */  addu       $a1, $t3, $zero
    /* 5EBDC 800703CC 58008826 */  addiu      $t0, $s4, 0x58
    /* 5EBE0 800703D0 21300001 */  addu       $a2, $t0, $zero
    /* 5EBE4 800703D4 4C009126 */  addiu      $s1, $s4, 0x4C
    /* 5EBE8 800703D8 40009026 */  addiu      $s0, $s4, 0x40
    /* 5EBEC 800703DC 3800A297 */  lhu        $v0, 0x38($sp)
    /* 5EBF0 800703E0 3A00A397 */  lhu        $v1, 0x3A($sp)
    /* 5EBF4 800703E4 3C00A797 */  lhu        $a3, 0x3C($sp)
    /* 5EBF8 800703E8 00140200 */  sll        $v0, $v0, 16
    /* 5EBFC 800703EC 03150200 */  sra        $v0, $v0, 20
    /* 5EC00 800703F0 001C0300 */  sll        $v1, $v1, 16
    /* 5EC04 800703F4 031D0300 */  sra        $v1, $v1, 20
    /* 5EC08 800703F8 3800A2A7 */  sh         $v0, 0x38($sp)
    /* 5EC0C 800703FC 6400828E */  lw         $v0, 0x64($s4)
    /* 5EC10 80070400 0400698D */  lw         $t1, 0x4($t3)
    /* 5EC14 80070404 08006A8D */  lw         $t2, 0x8($t3)
    /* 5EC18 80070408 003C0700 */  sll        $a3, $a3, 16
    /* 5EC1C 8007040C 3A00A3A7 */  sh         $v1, 0x3A($sp)
    /* 5EC20 80070410 580082AE */  sw         $v0, 0x58($s4)
    /* 5EC24 80070414 040009AD */  sw         $t1, 0x4($t0)
    /* 5EC28 80070418 08000AAD */  sw         $t2, 0x8($t0)
    /* 5EC2C 8007041C 4C00828E */  lw         $v0, 0x4C($s4)
    /* 5EC30 80070420 0400288E */  lw         $t0, 0x4($s1)
    /* 5EC34 80070424 0800298E */  lw         $t1, 0x8($s1)
    /* 5EC38 80070428 033D0700 */  sra        $a3, $a3, 20
    /* 5EC3C 8007042C 3C00A7A7 */  sh         $a3, 0x3C($sp)
    /* 5EC40 80070430 400082AE */  sw         $v0, 0x40($s4)
    /* 5EC44 80070434 2800A38F */  lw         $v1, 0x28($sp)
    /* 5EC48 80070438 2C00A78F */  lw         $a3, 0x2C($sp)
    /* 5EC4C 8007043C 3000A28F */  lw         $v0, 0x30($sp)
    /* 5EC50 80070440 34009226 */  addiu      $s2, $s4, 0x34
    /* 5EC54 80070444 040008AE */  sw         $t0, 0x4($s0)
    /* 5EC58 80070448 080009AE */  sw         $t1, 0x8($s0)
    /* 5EC5C 8007044C 640083AE */  sw         $v1, 0x64($s4)
    /* 5EC60 80070450 040067AD */  sw         $a3, 0x4($t3)
    /* 5EC64 80070454 3466020C */  jal        VecSubTo
    /* 5EC68 80070458 080062AD */   sw        $v0, 0x8($t3)
    /* 5EC6C 8007045C 4000A427 */  addiu      $a0, $sp, 0x40
    /* 5EC70 80070460 21282002 */  addu       $a1, $s1, $zero
    /* 5EC74 80070464 4000A28F */  lw         $v0, 0x40($sp)
    /* 5EC78 80070468 4400A38F */  lw         $v1, 0x44($sp)
    /* 5EC7C 8007046C 4800A78F */  lw         $a3, 0x48($sp)
    /* 5EC80 80070470 21300002 */  addu       $a2, $s0, $zero
    /* 5EC84 80070474 4C0082AE */  sw         $v0, 0x4C($s4)
    /* 5EC88 80070478 040023AE */  sw         $v1, 0x4($s1)
    /* 5EC8C 8007047C 3466020C */  jal        VecSubTo
    /* 5EC90 80070480 080027AE */   sw        $a3, 0x8($s1)
    /* 5EC94 80070484 70009026 */  addiu      $s0, $s4, 0x70
    /* 5EC98 80070488 21200002 */  addu       $a0, $s0, $zero
    /* 5EC9C 8007048C 4000A28F */  lw         $v0, 0x40($sp)
    /* 5ECA0 80070490 4400A38F */  lw         $v1, 0x44($sp)
    /* 5ECA4 80070494 4800A68F */  lw         $a2, 0x48($sp)
    /* 5ECA8 80070498 3800A787 */  lh         $a3, 0x38($sp)
    /* 5ECAC 8007049C 3A00A887 */  lh         $t0, 0x3A($sp)
    /* 5ECB0 800704A0 3C00A987 */  lh         $t1, 0x3C($sp)
    /* 5ECB4 800704A4 4000A527 */  addiu      $a1, $sp, 0x40
    /* 5ECB8 800704A8 340082AE */  sw         $v0, 0x34($s4)
    /* 5ECBC 800704AC 040043AE */  sw         $v1, 0x4($s2)
    /* 5ECC0 800704B0 080046AE */  sw         $a2, 0x8($s2)
    /* 5ECC4 800704B4 4000A7AF */  sw         $a3, 0x40($sp)
    /* 5ECC8 800704B8 4400A8AF */  sw         $t0, 0x44($sp)
    /* 5ECCC 800704BC CBC2010C */  jal        ReplayHistFromValue
    /* 5ECD0 800704C0 4800A9AF */   sw        $t1, 0x48($sp)
    /* 5ECD4 800704C4 21208002 */  addu       $a0, $s4, $zero
    /* 5ECD8 800704C8 21286002 */  addu       $a1, $s3, $zero
    /* 5ECDC 800704CC 3400868E */  lw         $a2, 0x34($s4)
    /* 5ECE0 800704D0 0400478E */  lw         $a3, 0x4($s2)
    /* 5ECE4 800704D4 0800488E */  lw         $t0, 0x8($s2)
    /* 5ECE8 800704D8 7000898E */  lw         $t1, 0x70($s4)
    /* 5ECEC 800704DC 04000A8E */  lw         $t2, 0x4($s0)
    /* 5ECF0 800704E0 08000B8E */  lw         $t3, 0x8($s0)
    /* 5ECF4 800704E4 E800838E */  lw         $v1, 0xE8($s4)
    /* 5ECF8 800704E8 E400828E */  lw         $v0, 0xE4($s4)
    /* 5ECFC 800704EC E0008C8E */  lw         $t4, 0xE0($s4)
    /* 5ED00 800704F0 23106200 */  subu       $v0, $v1, $v0
    /* 5ED04 800704F4 1400A6AF */  sw         $a2, 0x14($sp)
    /* 5ED08 800704F8 1800A7AF */  sw         $a3, 0x18($sp)
    /* 5ED0C 800704FC 1C00A8AF */  sw         $t0, 0x1C($sp)
    /* 5ED10 80070500 4000A9A7 */  sh         $t1, 0x40($sp)
    /* 5ED14 80070504 4200AAA7 */  sh         $t2, 0x42($sp)
    /* 5ED18 80070508 4400ABA7 */  sh         $t3, 0x44($sp)
    /* 5ED1C 8007050C 4300AD8B */  lwl        $t5, 0x43($sp)
    /* 5ED20 80070510 4000AD9B */  lwr        $t5, 0x40($sp)
    /* 5ED24 80070514 4700AE8B */  lwl        $t6, 0x47($sp)
    /* 5ED28 80070518 4400AE9B */  lwr        $t6, 0x44($sp)
    /* 5ED2C 8007051C 2300ADAB */  swl        $t5, 0x23($sp)
    /* 5ED30 80070520 2000ADBB */  swr        $t5, 0x20($sp)
    /* 5ED34 80070524 2700AEAB */  swl        $t6, 0x27($sp)
    /* 5ED38 80070528 2400AEBB */  swr        $t6, 0x24($sp)
    /* 5ED3C 8007052C E00082AE */  sw         $v0, 0xE0($s4)
    /* 5ED40 80070530 23104C00 */  subu       $v0, $v0, $t4
    /* 5ED44 80070534 DC008CAE */  sw         $t4, 0xDC($s4)
    /* 5ED48 80070538 E40083AE */  sw         $v1, 0xE4($s4)
    /* 5ED4C 8007053C DEBF010C */  jal        ReplayPathWriteFrame
    /* 5ED50 80070540 1000A2AF */   sw        $v0, 0x10($sp)
    /* 5ED54 80070544 03000324 */  addiu      $v1, $zero, 0x3
    /* 5ED58 80070548 03000224 */  addiu      $v0, $zero, 0x3
    /* 5ED5C 8007054C 300082AE */  sw         $v0, 0x30($s4)
  .L80070550:
    /* 5ED60 80070550 FFFF6224 */  addiu      $v0, $v1, -0x1
    /* 5ED64 80070554 300082AE */  sw         $v0, 0x30($s4)
  .L80070558:
    /* 5ED68 80070558 6800BF8F */  lw         $ra, 0x68($sp)
    /* 5ED6C 8007055C 6400B58F */  lw         $s5, 0x64($sp)
    /* 5ED70 80070560 6000B48F */  lw         $s4, 0x60($sp)
    /* 5ED74 80070564 5C00B38F */  lw         $s3, 0x5C($sp)
    /* 5ED78 80070568 5800B28F */  lw         $s2, 0x58($sp)
    /* 5ED7C 8007056C 5400B18F */  lw         $s1, 0x54($sp)
    /* 5ED80 80070570 5000B08F */  lw         $s0, 0x50($sp)
    /* 5ED84 80070574 0800E003 */  jr         $ra
    /* 5ED88 80070578 7000BD27 */   addiu     $sp, $sp, 0x70
endlabel ReplayPathRecord
