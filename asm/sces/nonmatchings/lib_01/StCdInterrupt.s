nonmatching StCdInterrupt, 0xAF0

glabel StCdInterrupt
    /* 7558 8013A08C C0FFBD27 */  addiu      $sp, $sp, -0x40
    /* 755C 8013A090 1C80023C */  lui        $v0, %hi(StFinalSector)
    /* 7560 8013A094 7C64428C */  lw         $v0, %lo(StFinalSector)($v0)
    /* 7564 8013A098 01000424 */  addiu      $a0, $zero, 0x1
    /* 7568 8013A09C 3E024410 */  beq        $v0, $a0, .L8013A998
    /* 756C 8013A0A0 3800BFAF */   sw        $ra, 0x38($sp)
    /* 7570 8013A0A4 1C80023C */  lui        $v0, %hi(StRgb24)
    /* 7574 8013A0A8 6864428C */  lw         $v0, %lo(StRgb24)($v0)
    /* 7578 8013A0AC 00000000 */  nop
    /* 757C 8013A0B0 17004010 */  beqz       $v0, .L8013A110
    /* 7580 8013A0B4 00000000 */   nop
    /* 7584 8013A0B8 1C80023C */  lui        $v0, %hi(D_801BDD48)
    /* 7588 8013A0BC 48DD428C */  lw         $v0, %lo(D_801BDD48)($v0)
    /* 758C 8013A0C0 00000000 */  nop
    /* 7590 8013A0C4 0000428C */  lw         $v0, 0x0($v0)
    /* 7594 8013A0C8 0001033C */  lui        $v1, (0x1000000 >> 16)
    /* 7598 8013A0CC 24104300 */  and        $v0, $v0, $v1
    /* 759C 8013A0D0 0F004010 */  beqz       $v0, .L8013A110
    /* 75A0 8013A0D4 00000000 */   nop
    /* 75A4 8013A0D8 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 75A8 8013A0DC 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 75AC 8013A0E0 1C80013C */  lui        $at, %hi(StCdIntrFlag)
    /* 75B0 8013A0E4 07004010 */  beqz       $v0, .L8013A104
    /* 75B4 8013A0E8 6C6424AC */   sw        $a0, %lo(StCdIntrFlag)($at)
    /* 75B8 8013A0EC 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 75BC 8013A0F0 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 75C0 8013A0F4 00000000 */  nop
    /* 75C4 8013A0F8 01004224 */  addiu      $v0, $v0, 0x1
    /* 75C8 8013A0FC 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 75CC 8013A100 806422AC */  sw         $v0, %lo(StEmu_Idx)($at)
  .L8013A104:
    /* 75D0 8013A104 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 75D4 8013A108 66EA0408 */  j          .L8013A998
    /* 75D8 8013A10C 70DD24AC */   sw        $a0, %lo(D_801BDD70)($at)
  .L8013A110:
    /* 75DC 8013A110 A2DB040C */  jal        CdReady
    /* 75E0 8013A114 3000A527 */   addiu     $a1, $sp, 0x30
    /* 75E4 8013A118 05000324 */  addiu      $v1, $zero, 0x5
    /* 75E8 8013A11C 1E024310 */  beq        $v0, $v1, .L8013A998
    /* 75EC 8013A120 00000000 */   nop
    /* 75F0 8013A124 3000A293 */  lbu        $v0, 0x30($sp)
    /* 75F4 8013A128 3100A393 */  lbu        $v1, 0x31($sp)
    /* 75F8 8013A12C 2200A2A7 */  sh         $v0, 0x22($sp)
    /* 75FC 8013A130 2400A3A7 */  sh         $v1, 0x24($sp)
    /* 7600 8013A134 2200A297 */  lhu        $v0, 0x22($sp)
    /* 7604 8013A138 00000000 */  nop
    /* 7608 8013A13C 04004230 */  andi       $v0, $v0, 0x4
    /* 760C 8013A140 04004010 */  beqz       $v0, .L8013A154
    /* 7610 8013A144 03000224 */   addiu     $v0, $zero, 0x3
    /* 7614 8013A148 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7618 8013A14C 66EA0408 */  j          .L8013A998
    /* 761C 8013A150 70DD22AC */   sw        $v0, %lo(D_801BDD70)($at)
  .L8013A154:
    /* 7620 8013A154 1C80023C */  lui        $v0, %hi(StRingIdx1)
    /* 7624 8013A158 8464428C */  lw         $v0, %lo(StRingIdx1)($v0)
    /* 7628 8013A15C 1C80033C */  lui        $v1, %hi(StRingAddr)
    /* 762C 8013A160 A064638C */  lw         $v1, %lo(StRingAddr)($v1)
    /* 7630 8013A164 40110200 */  sll        $v0, $v0, 5
    /* 7634 8013A168 21186200 */  addu       $v1, $v1, $v0
    /* 7638 8013A16C 1D80013C */  lui        $at, %hi(D_801C88F8)
    /* 763C 8013A170 F88823AC */  sw         $v1, %lo(D_801C88F8)($at)
    /* 7640 8013A174 00006294 */  lhu        $v0, 0x0($v1)
    /* 7644 8013A178 00000000 */  nop
    /* 7648 8013A17C 10004010 */  beqz       $v0, .L8013A1C0
    /* 764C 8013A180 00000000 */   nop
    /* 7650 8013A184 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7654 8013A188 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7658 8013A18C 00000000 */  nop
    /* 765C 8013A190 08004010 */  beqz       $v0, .L8013A1B4
    /* 7660 8013A194 04000224 */   addiu     $v0, $zero, 0x4
    /* 7664 8013A198 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7668 8013A19C 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 766C 8013A1A0 00000000 */  nop
    /* 7670 8013A1A4 01004224 */  addiu      $v0, $v0, 0x1
    /* 7674 8013A1A8 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7678 8013A1AC 806422AC */  sw         $v0, %lo(StEmu_Idx)($at)
    /* 767C 8013A1B0 04000224 */  addiu      $v0, $zero, 0x4
  .L8013A1B4:
    /* 7680 8013A1B4 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7684 8013A1B8 66EA0408 */  j          .L8013A998
    /* 7688 8013A1BC 70DD22AC */   sw        $v0, %lo(D_801BDD70)($at)
  .L8013A1C0:
    /* 768C 8013A1C0 1C80023C */  lui        $v0, %hi(D_801BDD28)
    /* 7690 8013A1C4 28DD428C */  lw         $v0, %lo(D_801BDD28)($v0)
    /* 7694 8013A1C8 00000000 */  nop
    /* 7698 8013A1CC 000040A0 */  sb         $zero, 0x0($v0)
    /* 769C 8013A1D0 1C80023C */  lui        $v0, %hi(D_801BDD34)
    /* 76A0 8013A1D4 34DD428C */  lw         $v0, %lo(D_801BDD34)($v0)
    /* 76A4 8013A1D8 00000000 */  nop
    /* 76A8 8013A1DC 000040A0 */  sb         $zero, 0x0($v0)
    /* 76AC 8013A1E0 1C80023C */  lui        $v0, %hi(D_801BDD28)
    /* 76B0 8013A1E4 28DD428C */  lw         $v0, %lo(D_801BDD28)($v0)
    /* 76B4 8013A1E8 0200043C */  lui        $a0, (0x20943 >> 16)
    /* 76B8 8013A1EC 000040A0 */  sb         $zero, 0x0($v0)
    /* 76BC 8013A1F0 1C80033C */  lui        $v1, %hi(D_801BDD34)
    /* 76C0 8013A1F4 34DD638C */  lw         $v1, %lo(D_801BDD34)($v1)
    /* 76C4 8013A1F8 80000224 */  addiu      $v0, $zero, 0x80
    /* 76C8 8013A1FC 000062A0 */  sb         $v0, 0x0($v1)
    /* 76CC 8013A200 1C80023C */  lui        $v0, %hi(D_801BDD38)
    /* 76D0 8013A204 38DD428C */  lw         $v0, %lo(D_801BDD38)($v0)
    /* 76D4 8013A208 43098434 */  ori        $a0, $a0, (0x20943 & 0xFFFF)
    /* 76D8 8013A20C 000044AC */  sw         $a0, 0x0($v0)
    /* 76DC 8013A210 1C80033C */  lui        $v1, %hi(D_801BDD3C)
    /* 76E0 8013A214 3CDD638C */  lw         $v1, %lo(D_801BDD3C)($v1)
    /* 76E4 8013A218 23130224 */  addiu      $v0, $zero, 0x1323
    /* 76E8 8013A21C 000062AC */  sw         $v0, 0x0($v1)
    /* 76EC 8013A220 1C80023C */  lui        $v0, %hi(StMode)
    /* 76F0 8013A224 D864428C */  lw         $v0, %lo(StMode)($v0)
    /* 76F4 8013A228 00000000 */  nop
    /* 76F8 8013A22C 14004014 */  bnez       $v0, .L8013A280
    /* 76FC 8013A230 21200000 */   addu      $a0, $zero, $zero
    /* 7700 8013A234 2800A527 */  addiu      $a1, $sp, 0x28
  .L8013A238:
    /* 7704 8013A238 1C80023C */  lui        $v0, %hi(D_801BDD30)
    /* 7708 8013A23C 30DD428C */  lw         $v0, %lo(D_801BDD30)($v0)
    /* 770C 8013A240 2118A400 */  addu       $v1, $a1, $a0
    /* 7710 8013A244 00004290 */  lbu        $v0, 0x0($v0)
    /* 7714 8013A248 01008424 */  addiu      $a0, $a0, 0x1
    /* 7718 8013A24C 000062A0 */  sb         $v0, 0x0($v1)
    /* 771C 8013A250 0400822C */  sltiu      $v0, $a0, 0x4
    /* 7720 8013A254 F8FF4014 */  bnez       $v0, .L8013A238
    /* 7724 8013A258 00000000 */   nop
    /* 7728 8013A25C 21200000 */  addu       $a0, $zero, $zero
    /* 772C 8013A260 1C80033C */  lui        $v1, %hi(D_801BDD30)
    /* 7730 8013A264 30DD638C */  lw         $v1, %lo(D_801BDD30)($v1)
    /* 7734 8013A268 00000000 */  nop
  .L8013A26C:
    /* 7738 8013A26C 00006290 */  lbu        $v0, 0x0($v1)
    /* 773C 8013A270 01008424 */  addiu      $a0, $a0, 0x1
    /* 7740 8013A274 0800822C */  sltiu      $v0, $a0, 0x8
    /* 7744 8013A278 FCFF4014 */  bnez       $v0, .L8013A26C
    /* 7748 8013A27C 00000000 */   nop
  .L8013A280:
    /* 774C 8013A280 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7750 8013A284 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7754 8013A288 00000000 */  nop
    /* 7758 8013A28C 0C004010 */  beqz       $v0, .L8013A2C0
    /* 775C 8013A290 0011083C */   lui       $t0, (0x11000000 >> 16)
    /* 7760 8013A294 08000624 */  addiu      $a2, $zero, 0x8
    /* 7764 8013A298 21380000 */  addu       $a3, $zero, $zero
    /* 7768 8013A29C 1C80053C */  lui        $a1, %hi(StEmu_Idx)
    /* 776C 8013A2A0 8064A58C */  lw         $a1, %lo(StEmu_Idx)($a1)
    /* 7770 8013A2A4 1D80043C */  lui        $a0, %hi(D_801C88F8)
    /* 7774 8013A2A8 F888848C */  lw         $a0, %lo(D_801C88F8)($a0)
    /* 7778 8013A2AC C02A0500 */  sll        $a1, $a1, 11
    /* 777C 8013A2B0 6AEA040C */  jal        func_8013A9A8
    /* 7780 8013A2B4 21284500 */   addu      $a1, $v0, $a1
    /* 7784 8013A2B8 B9E80408 */  j          .L8013A2E4
    /* 7788 8013A2BC 00000000 */   nop
  .L8013A2C0:
    /* 778C 8013A2C0 03000424 */  addiu      $a0, $zero, 0x3
    /* 7790 8013A2C4 21300000 */  addu       $a2, $zero, $zero
    /* 7794 8013A2C8 1D80053C */  lui        $a1, %hi(D_801C88F8)
    /* 7798 8013A2CC F888A58C */  lw         $a1, %lo(D_801C88F8)($a1)
    /* 779C 8013A2D0 08000724 */  addiu      $a3, $zero, 0x8
    /* 77A0 8013A2D4 1000A8AF */  sw         $t0, 0x10($sp)
    /* 77A4 8013A2D8 1400A0AF */  sw         $zero, 0x14($sp)
    /* 77A8 8013A2DC 75EA040C */  jal        func_8013A9D4
    /* 77AC 8013A2E0 1800A0AF */   sw        $zero, 0x18($sp)
  .L8013A2E4:
    /* 77B0 8013A2E4 1C80043C */  lui        $a0, %hi(D_801BDD58)
    /* 77B4 8013A2E8 58DD848C */  lw         $a0, %lo(D_801BDD58)($a0)
    /* 77B8 8013A2EC 00000000 */  nop
    /* 77BC 8013A2F0 0000828C */  lw         $v0, 0x0($a0)
    /* 77C0 8013A2F4 0001033C */  lui        $v1, (0x1000000 >> 16)
    /* 77C4 8013A2F8 24104300 */  and        $v0, $v0, $v1
    /* 77C8 8013A2FC 07004010 */  beqz       $v0, .L8013A31C
    /* 77CC 8013A300 21188000 */   addu      $v1, $a0, $zero
    /* 77D0 8013A304 0001043C */  lui        $a0, (0x1000000 >> 16)
  .L8013A308:
    /* 77D4 8013A308 0000628C */  lw         $v0, 0x0($v1)
    /* 77D8 8013A30C 00000000 */  nop
    /* 77DC 8013A310 24104400 */  and        $v0, $v0, $a0
    /* 77E0 8013A314 FCFF4014 */  bnez       $v0, .L8013A308
    /* 77E4 8013A318 00000000 */   nop
  .L8013A31C:
    /* 77E8 8013A31C 0200043C */  lui        $a0, (0x20843 >> 16)
    /* 77EC 8013A320 43088434 */  ori        $a0, $a0, (0x20843 & 0xFFFF)
    /* 77F0 8013A324 1D80023C */  lui        $v0, %hi(D_801C88F8)
    /* 77F4 8013A328 F888428C */  lw         $v0, %lo(D_801C88F8)($v0)
    /* 77F8 8013A32C 1C80033C */  lui        $v1, %hi(D_801BDD38)
    /* 77FC 8013A330 38DD638C */  lw         $v1, %lo(D_801BDD38)($v1)
    /* 7800 8013A334 2B00A58B */  lwl        $a1, 0x2B($sp)
    /* 7804 8013A338 2800A59B */  lwr        $a1, 0x28($sp)
    /* 7808 8013A33C 00000000 */  nop
    /* 780C 8013A340 1F0045A8 */  swl        $a1, 0x1F($v0)
    /* 7810 8013A344 1C0045B8 */  swr        $a1, 0x1C($v0)
    /* 7814 8013A348 000064AC */  sw         $a0, 0x0($v1)
    /* 7818 8013A34C 1C80033C */  lui        $v1, %hi(D_801BDD3C)
    /* 781C 8013A350 3CDD638C */  lw         $v1, %lo(D_801BDD3C)($v1)
    /* 7820 8013A354 25130224 */  addiu      $v0, $zero, 0x1325
    /* 7824 8013A358 000062AC */  sw         $v0, 0x0($v1)
    /* 7828 8013A35C 1C80033C */  lui        $v1, %hi(StSTART_FLAG)
    /* 782C 8013A360 9864638C */  lw         $v1, %lo(StSTART_FLAG)($v1)
    /* 7830 8013A364 01000224 */  addiu      $v0, $zero, 0x1
    /* 7834 8013A368 1C006214 */  bne        $v1, $v0, .L8013A3DC
    /* 7838 8013A36C 00000000 */   nop
    /* 783C 8013A370 1C80043C */  lui        $a0, %hi(StStartFrame)
    /* 7840 8013A374 7464848C */  lw         $a0, %lo(StStartFrame)($a0)
    /* 7844 8013A378 00000000 */  nop
    /* 7848 8013A37C 17008010 */  beqz       $a0, .L8013A3DC
    /* 784C 8013A380 00000000 */   nop
    /* 7850 8013A384 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 7854 8013A388 F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 7858 8013A38C 00000000 */  nop
    /* 785C 8013A390 08006294 */  lhu        $v0, 0x8($v1)
    /* 7860 8013A394 00000000 */  nop
    /* 7864 8013A398 0E008210 */  beq        $a0, $v0, .L8013A3D4
    /* 7868 8013A39C 00000000 */   nop
    /* 786C 8013A3A0 000060A4 */  sh         $zero, 0x0($v1)
    /* 7870 8013A3A4 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7874 8013A3A8 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7878 8013A3AC 00000000 */  nop
    /* 787C 8013A3B0 79014010 */  beqz       $v0, .L8013A998
    /* 7880 8013A3B4 00000000 */   nop
    /* 7884 8013A3B8 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7888 8013A3BC 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 788C 8013A3C0 00000000 */  nop
    /* 7890 8013A3C4 01004224 */  addiu      $v0, $v0, 0x1
    /* 7894 8013A3C8 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7898 8013A3CC 66EA0408 */  j          .L8013A998
    /* 789C 8013A3D0 806422AC */   sw        $v0, %lo(StEmu_Idx)($at)
  .L8013A3D4:
    /* 78A0 8013A3D4 1C80013C */  lui        $at, %hi(StSTART_FLAG)
    /* 78A4 8013A3D8 986420AC */  sw         $zero, %lo(StSTART_FLAG)($at)
  .L8013A3DC:
    /* 78A8 8013A3DC 1D80043C */  lui        $a0, %hi(D_801C88F8)
    /* 78AC 8013A3E0 F888848C */  lw         $a0, %lo(D_801C88F8)($a0)
    /* 78B0 8013A3E4 00000000 */  nop
    /* 78B4 8013A3E8 00008394 */  lhu        $v1, 0x0($a0)
    /* 78B8 8013A3EC 60010224 */  addiu      $v0, $zero, 0x160
    /* 78BC 8013A3F0 08006214 */  bne        $v1, $v0, .L8013A414
    /* 78C0 8013A3F4 00000000 */   nop
    /* 78C4 8013A3F8 02008294 */  lhu        $v0, 0x2($a0)
    /* 78C8 8013A3FC 1C80033C */  lui        $v1, %hi(CChannel)
    /* 78CC 8013A400 7864638C */  lw         $v1, %lo(CChannel)($v1)
    /* 78D0 8013A404 82120200 */  srl        $v0, $v0, 10
    /* 78D4 8013A408 1F004230 */  andi       $v0, $v0, 0x1F
    /* 78D8 8013A40C 11004310 */  beq        $v0, $v1, .L8013A454
    /* 78DC 8013A410 00000000 */   nop
  .L8013A414:
    /* 78E0 8013A414 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 78E4 8013A418 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 78E8 8013A41C 00000000 */  nop
    /* 78EC 8013A420 04004010 */  beqz       $v0, .L8013A434
    /* 78F0 8013A424 00000000 */   nop
    /* 78F4 8013A428 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 78F8 8013A42C 0EE90408 */  j          .L8013A438
    /* 78FC 8013A430 806420AC */   sw        $zero, %lo(StEmu_Idx)($at)
  .L8013A434:
    /* 7900 8013A434 00008294 */  lhu        $v0, 0x0($a0)
  .L8013A438:
    /* 7904 8013A438 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 7908 8013A43C F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 790C 8013A440 05000224 */  addiu      $v0, $zero, 0x5
    /* 7910 8013A444 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7914 8013A448 70DD22AC */  sw         $v0, %lo(D_801BDD70)($at)
    /* 7918 8013A44C 66EA0408 */  j          .L8013A998
    /* 791C 8013A450 000060A4 */   sh        $zero, 0x0($v1)
  .L8013A454:
    /* 7920 8013A454 1C80033C */  lui        $v1, %hi(Stsector_offset)
    /* 7924 8013A458 64646384 */  lh         $v1, %lo(Stsector_offset)($v1)
    /* 7928 8013A45C 04008294 */  lhu        $v0, 0x4($a0)
    /* 792C 8013A460 00000000 */  nop
    /* 7930 8013A464 0A006214 */  bne        $v1, $v0, .L8013A490
    /* 7934 8013A468 00000000 */   nop
    /* 7938 8013A46C 1C80033C */  lui        $v1, %hi(Stframe_no)
    /* 793C 8013A470 6064638C */  lw         $v1, %lo(Stframe_no)($v1)
    /* 7940 8013A474 00000000 */  nop
    /* 7944 8013A478 25006010 */  beqz       $v1, .L8013A510
    /* 7948 8013A47C 00000000 */   nop
    /* 794C 8013A480 08008294 */  lhu        $v0, 0x8($a0)
    /* 7950 8013A484 00000000 */  nop
    /* 7954 8013A488 21006210 */  beq        $v1, $v0, .L8013A510
    /* 7958 8013A48C 00000000 */   nop
  .L8013A490:
    /* 795C 8013A490 1C80043C */  lui        $a0, %hi(StRingIdx2)
    /* 7960 8013A494 8864848C */  lw         $a0, %lo(StRingIdx2)($a0)
    /* 7964 8013A498 1C80053C */  lui        $a1, %hi(StRingIdx1)
    /* 7968 8013A49C 8464A58C */  lw         $a1, %lo(StRingIdx1)($a1)
    /* 796C 8013A4A0 1C80013C */  lui        $at, %hi(Stframe_no)
    /* 7970 8013A4A4 606420AC */  sw         $zero, %lo(Stframe_no)($at)
    /* 7974 8013A4A8 1C80013C */  lui        $at, %hi(Stsector_offset)
    /* 7978 8013A4AC 646420A4 */  sh         $zero, %lo(Stsector_offset)($at)
    /* 797C 8013A4B0 DBE7040C */  jal        init_ring_status
    /* 7980 8013A4B4 2328A400 */   subu      $a1, $a1, $a0
    /* 7984 8013A4B8 1C80023C */  lui        $v0, %hi(StRingIdx2)
    /* 7988 8013A4BC 8864428C */  lw         $v0, %lo(StRingIdx2)($v0)
    /* 798C 8013A4C0 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 7990 8013A4C4 F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 7994 8013A4C8 1C80013C */  lui        $at, %hi(StRingIdx1)
    /* 7998 8013A4CC 846422AC */  sw         $v0, %lo(StRingIdx1)($at)
    /* 799C 8013A4D0 000060A4 */  sh         $zero, 0x0($v1)
    /* 79A0 8013A4D4 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 79A4 8013A4D8 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 79A8 8013A4DC 00000000 */  nop
    /* 79AC 8013A4E0 08004010 */  beqz       $v0, .L8013A504
    /* 79B0 8013A4E4 06000224 */   addiu     $v0, $zero, 0x6
    /* 79B4 8013A4E8 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 79B8 8013A4EC 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 79BC 8013A4F0 00000000 */  nop
    /* 79C0 8013A4F4 01004224 */  addiu      $v0, $v0, 0x1
    /* 79C4 8013A4F8 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 79C8 8013A4FC 806422AC */  sw         $v0, %lo(StEmu_Idx)($at)
    /* 79CC 8013A500 06000224 */  addiu      $v0, $zero, 0x6
  .L8013A504:
    /* 79D0 8013A504 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 79D4 8013A508 66EA0408 */  j          .L8013A998
    /* 79D8 8013A50C 70DD22AC */   sw        $v0, %lo(D_801BDD70)($at)
  .L8013A510:
    /* 79DC 8013A510 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 79E0 8013A514 F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 79E4 8013A518 00000000 */  nop
    /* 79E8 8013A51C 04006294 */  lhu        $v0, 0x4($v1)
    /* 79EC 8013A520 00000000 */  nop
    /* 79F0 8013A524 8D004014 */  bnez       $v0, .L8013A75C
    /* 79F4 8013A528 0A000224 */   addiu     $v0, $zero, 0xA
    /* 79F8 8013A52C 08006294 */  lhu        $v0, 0x8($v1)
    /* 79FC 8013A530 1C80033C */  lui        $v1, %hi(StEndFrame)
    /* 7A00 8013A534 9464638C */  lw         $v1, %lo(StEndFrame)($v1)
    /* 7A04 8013A538 1C80013C */  lui        $at, %hi(Stsector_offset)
    /* 7A08 8013A53C 646420A4 */  sh         $zero, %lo(Stsector_offset)($at)
    /* 7A0C 8013A540 FFFF4230 */  andi       $v0, $v0, 0xFFFF
    /* 7A10 8013A544 1C80013C */  lui        $at, %hi(Stframe_no)
    /* 7A14 8013A548 606422AC */  sw         $v0, %lo(Stframe_no)($at)
    /* 7A18 8013A54C 2B006010 */  beqz       $v1, .L8013A5FC
    /* 7A1C 8013A550 2B104300 */   sltu      $v0, $v0, $v1
    /* 7A20 8013A554 29004014 */  bnez       $v0, .L8013A5FC
    /* 7A24 8013A558 00000000 */   nop
    /* 7A28 8013A55C 1C80043C */  lui        $a0, %hi(StRingIdx2)
    /* 7A2C 8013A560 8864848C */  lw         $a0, %lo(StRingIdx2)($a0)
    /* 7A30 8013A564 1C80053C */  lui        $a1, %hi(StRingIdx1)
    /* 7A34 8013A568 8464A58C */  lw         $a1, %lo(StRingIdx1)($a1)
    /* 7A38 8013A56C 1C80013C */  lui        $at, %hi(Stframe_no)
    /* 7A3C 8013A570 606420AC */  sw         $zero, %lo(Stframe_no)($at)
    /* 7A40 8013A574 1C80013C */  lui        $at, %hi(Stsector_offset)
    /* 7A44 8013A578 646420A4 */  sh         $zero, %lo(Stsector_offset)($at)
    /* 7A48 8013A57C DBE7040C */  jal        init_ring_status
    /* 7A4C 8013A580 2328A400 */   subu      $a1, $a1, $a0
    /* 7A50 8013A584 1C80023C */  lui        $v0, %hi(StRingIdx2)
    /* 7A54 8013A588 8864428C */  lw         $v0, %lo(StRingIdx2)($v0)
    /* 7A58 8013A58C 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 7A5C 8013A590 F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 7A60 8013A594 1C80013C */  lui        $at, %hi(StRingIdx1)
    /* 7A64 8013A598 846422AC */  sw         $v0, %lo(StRingIdx1)($at)
    /* 7A68 8013A59C 000060A4 */  sh         $zero, 0x0($v1)
    /* 7A6C 8013A5A0 1D80033C */  lui        $v1, %hi(StFunc2)
    /* 7A70 8013A5A4 F488638C */  lw         $v1, %lo(StFunc2)($v1)
    /* 7A74 8013A5A8 01000224 */  addiu      $v0, $zero, 0x1
    /* 7A78 8013A5AC 1C80013C */  lui        $at, %hi(StSTART_FLAG)
    /* 7A7C 8013A5B0 03006010 */  beqz       $v1, .L8013A5C0
    /* 7A80 8013A5B4 986422AC */   sw        $v0, %lo(StSTART_FLAG)($at)
    /* 7A84 8013A5B8 09F86000 */  jalr       $v1
    /* 7A88 8013A5BC 00000000 */   nop
  .L8013A5C0:
    /* 7A8C 8013A5C0 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7A90 8013A5C4 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7A94 8013A5C8 00000000 */  nop
    /* 7A98 8013A5CC 08004010 */  beqz       $v0, .L8013A5F0
    /* 7A9C 8013A5D0 07000224 */   addiu     $v0, $zero, 0x7
    /* 7AA0 8013A5D4 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7AA4 8013A5D8 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 7AA8 8013A5DC 00000000 */  nop
    /* 7AAC 8013A5E0 01004224 */  addiu      $v0, $v0, 0x1
    /* 7AB0 8013A5E4 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7AB4 8013A5E8 806422AC */  sw         $v0, %lo(StEmu_Idx)($at)
    /* 7AB8 8013A5EC 07000224 */  addiu      $v0, $zero, 0x7
  .L8013A5F0:
    /* 7ABC 8013A5F0 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7AC0 8013A5F4 66EA0408 */  j          .L8013A998
    /* 7AC4 8013A5F8 70DD22AC */   sw        $v0, %lo(D_801BDD70)($at)
  .L8013A5FC:
    /* 7AC8 8013A5FC 1C80023C */  lui        $v0, %hi(StRingSize)
    /* 7ACC 8013A600 A464428C */  lw         $v0, %lo(StRingSize)($v0)
    /* 7AD0 8013A604 1C80033C */  lui        $v1, %hi(StRingIdx1)
    /* 7AD4 8013A608 8464638C */  lw         $v1, %lo(StRingIdx1)($v1)
    /* 7AD8 8013A60C 1D80043C */  lui        $a0, %hi(D_801C88F8)
    /* 7ADC 8013A610 F888848C */  lw         $a0, %lo(D_801C88F8)($a0)
    /* 7AE0 8013A614 23104300 */  subu       $v0, $v0, $v1
    /* 7AE4 8013A618 06008394 */  lhu        $v1, 0x6($a0)
    /* 7AE8 8013A61C FFFF4224 */  addiu      $v0, $v0, -0x1
    /* 7AEC 8013A620 2B104300 */  sltu       $v0, $v0, $v1
    /* 7AF0 8013A624 48004010 */  beqz       $v0, .L8013A748
    /* 7AF4 8013A628 00000000 */   nop
    /* 7AF8 8013A62C 1C80023C */  lui        $v0, %hi(StEndFrame)
    /* 7AFC 8013A630 9464428C */  lw         $v0, %lo(StEndFrame)($v0)
    /* 7B00 8013A634 00000000 */  nop
    /* 7B04 8013A638 19004014 */  bnez       $v0, .L8013A6A0
    /* 7B08 8013A63C 01000224 */   addiu     $v0, $zero, 0x1
    /* 7B0C 8013A640 000082A4 */  sh         $v0, 0x0($a0)
    /* 7B10 8013A644 1D80033C */  lui        $v1, %hi(StFunc2)
    /* 7B14 8013A648 F488638C */  lw         $v1, %lo(StFunc2)($v1)
    /* 7B18 8013A64C 01000224 */  addiu      $v0, $zero, 0x1
    /* 7B1C 8013A650 1C80013C */  lui        $at, %hi(StSTART_FLAG)
    /* 7B20 8013A654 03006010 */  beqz       $v1, .L8013A664
    /* 7B24 8013A658 986422AC */   sw        $v0, %lo(StSTART_FLAG)($at)
    /* 7B28 8013A65C 09F86000 */  jalr       $v1
    /* 7B2C 8013A660 00000000 */   nop
  .L8013A664:
    /* 7B30 8013A664 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7B34 8013A668 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7B38 8013A66C 00000000 */  nop
    /* 7B3C 8013A670 08004010 */  beqz       $v0, .L8013A694
    /* 7B40 8013A674 08000224 */   addiu     $v0, $zero, 0x8
    /* 7B44 8013A678 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7B48 8013A67C 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 7B4C 8013A680 00000000 */  nop
    /* 7B50 8013A684 01004224 */  addiu      $v0, $v0, 0x1
    /* 7B54 8013A688 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7B58 8013A68C 806422AC */  sw         $v0, %lo(StEmu_Idx)($at)
    /* 7B5C 8013A690 08000224 */  addiu      $v0, $zero, 0x8
  .L8013A694:
    /* 7B60 8013A694 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7B64 8013A698 66EA0408 */  j          .L8013A998
    /* 7B68 8013A69C 70DD22AC */   sw        $v0, %lo(D_801BDD70)($at)
  .L8013A6A0:
    /* 7B6C 8013A6A0 1C80023C */  lui        $v0, %hi(StRingAddr)
    /* 7B70 8013A6A4 A064428C */  lw         $v0, %lo(StRingAddr)($v0)
    /* 7B74 8013A6A8 00000000 */  nop
    /* 7B78 8013A6AC 00004284 */  lh         $v0, 0x0($v0)
    /* 7B7C 8013A6B0 00000000 */  nop
    /* 7B80 8013A6B4 11004010 */  beqz       $v0, .L8013A6FC
    /* 7B84 8013A6B8 01000224 */   addiu     $v0, $zero, 0x1
    /* 7B88 8013A6BC 000080A4 */  sh         $zero, 0x0($a0)
    /* 7B8C 8013A6C0 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7B90 8013A6C4 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7B94 8013A6C8 00000000 */  nop
    /* 7B98 8013A6CC 08004010 */  beqz       $v0, .L8013A6F0
    /* 7B9C 8013A6D0 09000224 */   addiu     $v0, $zero, 0x9
    /* 7BA0 8013A6D4 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7BA4 8013A6D8 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 7BA8 8013A6DC 00000000 */  nop
    /* 7BAC 8013A6E0 01004224 */  addiu      $v0, $v0, 0x1
    /* 7BB0 8013A6E4 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7BB4 8013A6E8 806422AC */  sw         $v0, %lo(StEmu_Idx)($at)
    /* 7BB8 8013A6EC 09000224 */  addiu      $v0, $zero, 0x9
  .L8013A6F0:
    /* 7BBC 8013A6F0 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7BC0 8013A6F4 66EA0408 */  j          .L8013A998
    /* 7BC4 8013A6F8 70DD22AC */   sw        $v0, %lo(D_801BDD70)($at)
  .L8013A6FC:
    /* 7BC8 8013A6FC 000082A4 */  sh         $v0, 0x0($a0)
    /* 7BCC 8013A700 1C80053C */  lui        $a1, %hi(StRingAddr)
    /* 7BD0 8013A704 A064A58C */  lw         $a1, %lo(StRingAddr)($a1)
    /* 7BD4 8013A708 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 7BD8 8013A70C F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 7BDC 8013A710 21200000 */  addu       $a0, $zero, $zero
    /* 7BE0 8013A714 1C80013C */  lui        $at, %hi(StRingIdx1)
    /* 7BE4 8013A718 846420AC */  sw         $zero, %lo(StRingIdx1)($at)
  .L8013A71C:
    /* 7BE8 8013A71C 0000628C */  lw         $v0, 0x0($v1)
    /* 7BEC 8013A720 04006324 */  addiu      $v1, $v1, 0x4
    /* 7BF0 8013A724 01008424 */  addiu      $a0, $a0, 0x1
    /* 7BF4 8013A728 0000A2AC */  sw         $v0, 0x0($a1)
    /* 7BF8 8013A72C 0800822C */  sltiu      $v0, $a0, 0x8
    /* 7BFC 8013A730 FAFF4014 */  bnez       $v0, .L8013A71C
    /* 7C00 8013A734 0400A524 */   addiu     $a1, $a1, 0x4
    /* 7C04 8013A738 1C80023C */  lui        $v0, %hi(StRingAddr)
    /* 7C08 8013A73C A064428C */  lw         $v0, %lo(StRingAddr)($v0)
    /* 7C0C 8013A740 1D80013C */  lui        $at, %hi(D_801C88F8)
    /* 7C10 8013A744 F88822AC */  sw         $v0, %lo(D_801C88F8)($at)
  .L8013A748:
    /* 7C14 8013A748 1C80023C */  lui        $v0, %hi(StRingIdx1)
    /* 7C18 8013A74C 8464428C */  lw         $v0, %lo(StRingIdx1)($v0)
    /* 7C1C 8013A750 1C80013C */  lui        $at, %hi(StRingIdx2)
    /* 7C20 8013A754 886422AC */  sw         $v0, %lo(StRingIdx2)($at)
    /* 7C24 8013A758 0A000224 */  addiu      $v0, $zero, 0xA
  .L8013A75C:
    /* 7C28 8013A75C 1C80013C */  lui        $at, %hi(D_801BDD70)
    /* 7C2C 8013A760 70DD22AC */  sw         $v0, %lo(D_801BDD70)($at)
    /* 7C30 8013A764 1C80023C */  lui        $v0, %hi(Stsector_offset)
    /* 7C34 8013A768 64644294 */  lhu        $v0, %lo(Stsector_offset)($v0)
    /* 7C38 8013A76C 1C80043C */  lui        $a0, %hi(StRingSize)
    /* 7C3C 8013A770 A464848C */  lw         $a0, %lo(StRingSize)($a0)
    /* 7C40 8013A774 1C80033C */  lui        $v1, %hi(StRingAddr)
    /* 7C44 8013A778 A064638C */  lw         $v1, %lo(StRingAddr)($v1)
    /* 7C48 8013A77C 1C80053C */  lui        $a1, %hi(StRingIdx1)
    /* 7C4C 8013A780 8464A58C */  lw         $a1, %lo(StRingIdx1)($a1)
    /* 7C50 8013A784 01004224 */  addiu      $v0, $v0, 0x1
    /* 7C54 8013A788 40210400 */  sll        $a0, $a0, 5
    /* 7C58 8013A78C 21186400 */  addu       $v1, $v1, $a0
    /* 7C5C 8013A790 1C80013C */  lui        $at, %hi(Stsector_offset)
    /* 7C60 8013A794 646422A4 */  sh         $v0, %lo(Stsector_offset)($at)
    /* 7C64 8013A798 80110500 */  sll        $v0, $a1, 6
    /* 7C68 8013A79C 23104500 */  subu       $v0, $v0, $a1
    /* 7C6C 8013A7A0 40110200 */  sll        $v0, $v0, 5
    /* 7C70 8013A7A4 1C80043C */  lui        $a0, %hi(StRgb24)
    /* 7C74 8013A7A8 6864848C */  lw         $a0, %lo(StRgb24)($a0)
    /* 7C78 8013A7AC 21186200 */  addu       $v1, $v1, $v0
    /* 7C7C 8013A7B0 1C80013C */  lui        $at, %hi(StRingBase)
    /* 7C80 8013A7B4 9C6423AC */  sw         $v1, %lo(StRingBase)($at)
    /* 7C84 8013A7B8 0B008010 */  beqz       $a0, .L8013A7E8
    /* 7C88 8013A7BC 0011083C */   lui       $t0, (0x11000000 >> 16)
    /* 7C8C 8013A7C0 0200033C */  lui        $v1, (0x20943 >> 16)
    /* 7C90 8013A7C4 1C80023C */  lui        $v0, %hi(D_801BDD38)
    /* 7C94 8013A7C8 38DD428C */  lw         $v0, %lo(D_801BDD38)($v0)
    /* 7C98 8013A7CC 43096334 */  ori        $v1, $v1, (0x20943 & 0xFFFF)
    /* 7C9C 8013A7D0 000043AC */  sw         $v1, 0x0($v0)
    /* 7CA0 8013A7D4 1C80033C */  lui        $v1, %hi(D_801BDD3C)
    /* 7CA4 8013A7D8 3CDD638C */  lw         $v1, %lo(D_801BDD3C)($v1)
    /* 7CA8 8013A7DC 23130224 */  addiu      $v0, $zero, 0x1323
    /* 7CAC 8013A7E0 01EA0408 */  j          .L8013A804
    /* 7CB0 8013A7E4 000062AC */   sw        $v0, 0x0($v1)
  .L8013A7E8:
    /* 7CB4 8013A7E8 0221033C */  lui        $v1, (0x21020843 >> 16)
    /* 7CB8 8013A7EC 43086334 */  ori        $v1, $v1, (0x21020843 & 0xFFFF)
    /* 7CBC 8013A7F0 4011083C */  lui        $t0, (0x11400100 >> 16)
    /* 7CC0 8013A7F4 1C80023C */  lui        $v0, %hi(D_801BDD38)
    /* 7CC4 8013A7F8 38DD428C */  lw         $v0, %lo(D_801BDD38)($v0)
    /* 7CC8 8013A7FC 00010835 */  ori        $t0, $t0, (0x11400100 & 0xFFFF)
    /* 7CCC 8013A800 000043AC */  sw         $v1, 0x0($v0)
  .L8013A804:
    /* 7CD0 8013A804 1D80023C */  lui        $v0, %hi(D_801C88F8)
    /* 7CD4 8013A808 F888428C */  lw         $v0, %lo(D_801C88F8)($v0)
    /* 7CD8 8013A80C 00000000 */  nop
    /* 7CDC 8013A810 06004394 */  lhu        $v1, 0x6($v0)
    /* 7CE0 8013A814 04004294 */  lhu        $v0, 0x4($v0)
    /* 7CE4 8013A818 FFFF6324 */  addiu      $v1, $v1, -0x1
    /* 7CE8 8013A81C 29006214 */  bne        $v1, $v0, .L8013A8C4
    /* 7CEC 8013A820 01000324 */   addiu     $v1, $zero, 0x1
    /* 7CF0 8013A824 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7CF4 8013A828 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7CF8 8013A82C 1C80013C */  lui        $at, %hi(StFinalSector)
    /* 7CFC 8013A830 7C6423AC */  sw         $v1, %lo(StFinalSector)($at)
    /* 7D00 8013A834 11004010 */  beqz       $v0, .L8013A87C
    /* 7D04 8013A838 F8010624 */   addiu     $a2, $zero, 0x1F8
    /* 7D08 8013A83C 01000724 */  addiu      $a3, $zero, 0x1
    /* 7D0C 8013A840 1C80053C */  lui        $a1, %hi(StEmu_Idx)
    /* 7D10 8013A844 8064A58C */  lw         $a1, %lo(StEmu_Idx)($a1)
    /* 7D14 8013A848 1C80043C */  lui        $a0, %hi(StRingBase)
    /* 7D18 8013A84C 9C64848C */  lw         $a0, %lo(StRingBase)($a0)
    /* 7D1C 8013A850 C02A0500 */  sll        $a1, $a1, 11
    /* 7D20 8013A854 21284500 */  addu       $a1, $v0, $a1
    /* 7D24 8013A858 6AEA040C */  jal        func_8013A9A8
    /* 7D28 8013A85C 2000A524 */   addiu     $a1, $a1, 0x20
    /* 7D2C 8013A860 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7D30 8013A864 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 7D34 8013A868 00000000 */  nop
    /* 7D38 8013A86C 01004224 */  addiu      $v0, $v0, 0x1
    /* 7D3C 8013A870 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7D40 8013A874 28EA0408 */  j          .L8013A8A0
    /* 7D44 8013A878 806422AC */   sw        $v0, %lo(StEmu_Idx)($at)
  .L8013A87C:
    /* 7D48 8013A87C 03000424 */  addiu      $a0, $zero, 0x3
    /* 7D4C 8013A880 21300000 */  addu       $a2, $zero, $zero
    /* 7D50 8013A884 1C80053C */  lui        $a1, %hi(StRingBase)
    /* 7D54 8013A888 9C64A58C */  lw         $a1, %lo(StRingBase)($a1)
    /* 7D58 8013A88C F8010724 */  addiu      $a3, $zero, 0x1F8
    /* 7D5C 8013A890 1000A8AF */  sw         $t0, 0x10($sp)
    /* 7D60 8013A894 1400A3AF */  sw         $v1, 0x14($sp)
    /* 7D64 8013A898 75EA040C */  jal        func_8013A9D4
    /* 7D68 8013A89C 1800A0AF */   sw        $zero, 0x18($sp)
  .L8013A8A0:
    /* 7D6C 8013A8A0 1C80023C */  lui        $v0, %hi(StCHANNEL)
    /* 7D70 8013A8A4 7064428C */  lw         $v0, %lo(StCHANNEL)($v0)
    /* 7D74 8013A8A8 1C80013C */  lui        $at, %hi(Stsector_offset)
    /* 7D78 8013A8AC 646420A4 */  sh         $zero, %lo(Stsector_offset)($at)
    /* 7D7C 8013A8B0 1C80013C */  lui        $at, %hi(Stframe_no)
    /* 7D80 8013A8B4 606420AC */  sw         $zero, %lo(Stframe_no)($at)
    /* 7D84 8013A8B8 1C80013C */  lui        $at, %hi(CChannel)
    /* 7D88 8013A8BC 4FEA0408 */  j          .L8013A93C
    /* 7D8C 8013A8C0 786422AC */   sw        $v0, %lo(CChannel)($at)
  .L8013A8C4:
    /* 7D90 8013A8C4 1C80023C */  lui        $v0, %hi(StEmu_Addr)
    /* 7D94 8013A8C8 9064428C */  lw         $v0, %lo(StEmu_Addr)($v0)
    /* 7D98 8013A8CC 00000000 */  nop
    /* 7D9C 8013A8D0 11004010 */  beqz       $v0, .L8013A918
    /* 7DA0 8013A8D4 F8010624 */   addiu     $a2, $zero, 0x1F8
    /* 7DA4 8013A8D8 21380000 */  addu       $a3, $zero, $zero
    /* 7DA8 8013A8DC 1C80053C */  lui        $a1, %hi(StEmu_Idx)
    /* 7DAC 8013A8E0 8064A58C */  lw         $a1, %lo(StEmu_Idx)($a1)
    /* 7DB0 8013A8E4 1C80043C */  lui        $a0, %hi(StRingBase)
    /* 7DB4 8013A8E8 9C64848C */  lw         $a0, %lo(StRingBase)($a0)
    /* 7DB8 8013A8EC C02A0500 */  sll        $a1, $a1, 11
    /* 7DBC 8013A8F0 21284500 */  addu       $a1, $v0, $a1
    /* 7DC0 8013A8F4 6AEA040C */  jal        func_8013A9A8
    /* 7DC4 8013A8F8 2000A524 */   addiu     $a1, $a1, 0x20
    /* 7DC8 8013A8FC 1C80023C */  lui        $v0, %hi(StEmu_Idx)
    /* 7DCC 8013A900 8064428C */  lw         $v0, %lo(StEmu_Idx)($v0)
    /* 7DD0 8013A904 00000000 */  nop
    /* 7DD4 8013A908 01004224 */  addiu      $v0, $v0, 0x1
    /* 7DD8 8013A90C 1C80013C */  lui        $at, %hi(StEmu_Idx)
    /* 7DDC 8013A910 4FEA0408 */  j          .L8013A93C
    /* 7DE0 8013A914 806422AC */   sw        $v0, %lo(StEmu_Idx)($at)
  .L8013A918:
    /* 7DE4 8013A918 03000424 */  addiu      $a0, $zero, 0x3
    /* 7DE8 8013A91C 21300000 */  addu       $a2, $zero, $zero
    /* 7DEC 8013A920 1C80053C */  lui        $a1, %hi(StRingBase)
    /* 7DF0 8013A924 9C64A58C */  lw         $a1, %lo(StRingBase)($a1)
    /* 7DF4 8013A928 F8010724 */  addiu      $a3, $zero, 0x1F8
    /* 7DF8 8013A92C 1000A8AF */  sw         $t0, 0x10($sp)
    /* 7DFC 8013A930 1400A0AF */  sw         $zero, 0x14($sp)
    /* 7E00 8013A934 75EA040C */  jal        func_8013A9D4
    /* 7E04 8013A938 1800A0AF */   sw        $zero, 0x18($sp)
  .L8013A93C:
    /* 7E08 8013A93C 1C80033C */  lui        $v1, %hi(D_801BDD3C)
    /* 7E0C 8013A940 3CDD638C */  lw         $v1, %lo(D_801BDD3C)($v1)
    /* 7E10 8013A944 25130224 */  addiu      $v0, $zero, 0x1325
    /* 7E14 8013A948 000062AC */  sw         $v0, 0x0($v1)
    /* 7E18 8013A94C 1D80033C */  lui        $v1, %hi(D_801C88F8)
    /* 7E1C 8013A950 F888638C */  lw         $v1, %lo(D_801C88F8)($v1)
    /* 7E20 8013A954 03000224 */  addiu      $v0, $zero, 0x3
    /* 7E24 8013A958 000062A4 */  sh         $v0, 0x0($v1)
    /* 7E28 8013A95C 1C80023C */  lui        $v0, %hi(StRingIdx1)
    /* 7E2C 8013A960 8464428C */  lw         $v0, %lo(StRingIdx1)($v0)
    /* 7E30 8013A964 1C80033C */  lui        $v1, %hi(StEmu_Addr)
    /* 7E34 8013A968 9064638C */  lw         $v1, %lo(StEmu_Addr)($v1)
    /* 7E38 8013A96C 01004224 */  addiu      $v0, $v0, 0x1
    /* 7E3C 8013A970 1C80013C */  lui        $at, %hi(StRingIdx1)
    /* 7E40 8013A974 08006010 */  beqz       $v1, .L8013A998
    /* 7E44 8013A978 846422AC */   sw        $v0, %lo(StRingIdx1)($at)
    /* 7E48 8013A97C 1C80023C */  lui        $v0, %hi(StFinalSector)
    /* 7E4C 8013A980 7C64428C */  lw         $v0, %lo(StFinalSector)($v0)
    /* 7E50 8013A984 00000000 */  nop
    /* 7E54 8013A988 03004010 */  beqz       $v0, .L8013A998
    /* 7E58 8013A98C 00000000 */   nop
    /* 7E5C 8013A990 68E7040C */  jal        data_ready_callback
    /* 7E60 8013A994 00000000 */   nop
  .L8013A998:
    /* 7E64 8013A998 3800BF8F */  lw         $ra, 0x38($sp)
    /* 7E68 8013A99C 4000BD27 */  addiu      $sp, $sp, 0x40
    /* 7E6C 8013A9A0 0800E003 */  jr         $ra
    /* 7E70 8013A9A4 00000000 */   nop
  alabel func_8013A9A8
    /* 7E74 8013A9A8 0800C010 */  beqz       $a2, .L8013A9CC
    /* 7E78 8013A9AC 21180000 */   addu      $v1, $zero, $zero
  .L8013A9B0:
    /* 7E7C 8013A9B0 0000A28C */  lw         $v0, 0x0($a1)
    /* 7E80 8013A9B4 0400A524 */  addiu      $a1, $a1, 0x4
    /* 7E84 8013A9B8 01006324 */  addiu      $v1, $v1, 0x1
    /* 7E88 8013A9BC 000082AC */  sw         $v0, 0x0($a0)
    /* 7E8C 8013A9C0 2B106600 */  sltu       $v0, $v1, $a2
    /* 7E90 8013A9C4 FAFF4014 */  bnez       $v0, .L8013A9B0
    /* 7E94 8013A9C8 04008424 */   addiu     $a0, $a0, 0x4
  .L8013A9CC:
    /* 7E98 8013A9CC 0800E003 */  jr         $ra
    /* 7E9C 8013A9D0 00000000 */   nop
  alabel func_8013A9D4
    /* 7EA0 8013A9D4 D0FFBD27 */  addiu      $sp, $sp, -0x30
    /* 7EA4 8013A9D8 1800B0AF */  sw         $s0, 0x18($sp)
    /* 7EA8 8013A9DC 21808000 */  addu       $s0, $a0, $zero
    /* 7EAC 8013A9E0 2000B2AF */  sw         $s2, 0x20($sp)
    /* 7EB0 8013A9E4 2190A000 */  addu       $s2, $a1, $zero
    /* 7EB4 8013A9E8 2400B3AF */  sw         $s3, 0x24($sp)
    /* 7EB8 8013A9EC 2198C000 */  addu       $s3, $a2, $zero
    /* 7EBC 8013A9F0 2800B4AF */  sw         $s4, 0x28($sp)
    /* 7EC0 8013A9F4 21A0E000 */  addu       $s4, $a3, $zero
    /* 7EC4 8013A9F8 21200000 */  addu       $a0, $zero, $zero
    /* 7EC8 8013A9FC 00291000 */  sll        $a1, $s0, 4
    /* 7ECC 8013AA00 0001033C */  lui        $v1, (0x1000000 >> 16)
    /* 7ED0 8013AA04 2C00BFAF */  sw         $ra, 0x2C($sp)
    /* 7ED4 8013AA08 1C00B1AF */  sw         $s1, 0x1C($sp)
    /* 7ED8 8013AA0C 801F023C */  lui        $v0, (0x1F801088 >> 16)
    /* 7EDC 8013AA10 21104500 */  addu       $v0, $v0, $a1
    /* 7EE0 8013AA14 8810428C */  lw         $v0, (0x1F801088 & 0xFFFF)($v0)
    /* 7EE4 8013AA18 4400B193 */  lbu        $s1, 0x44($sp)
    /* 7EE8 8013AA1C 24104300 */  and        $v0, $v0, $v1
    /* 7EEC 8013AA20 0A004010 */  beqz       $v0, .L8013AA4C
    /* 7EF0 8013AA24 0100063C */   lui       $a2, (0x10000 >> 16)
  .L8013AA28:
    /* 7EF4 8013AA28 12008610 */  beq        $a0, $a2, .L8013AA74
    /* 7EF8 8013AA2C 00000000 */   nop
    /* 7EFC 8013AA30 801F023C */  lui        $v0, (0x1F801088 >> 16)
    /* 7F00 8013AA34 21104500 */  addu       $v0, $v0, $a1
    /* 7F04 8013AA38 8810428C */  lw         $v0, (0x1F801088 & 0xFFFF)($v0)
    /* 7F08 8013AA3C 00000000 */  nop
    /* 7F0C 8013AA40 24104300 */  and        $v0, $v0, $v1
    /* 7F10 8013AA44 F8FF4014 */  bnez       $v0, .L8013AA28
    /* 7F14 8013AA48 01008424 */   addiu     $a0, $a0, 0x1
  .L8013AA4C:
    /* 7F18 8013AA4C 01000224 */  addiu      $v0, $zero, 0x1
  .L8013AA50:
    /* 7F1C 8013AA50 10002216 */  bne        $s1, $v0, .L8013AA94
    /* 7F20 8013AA54 00000000 */   nop
    /* 7F24 8013AA58 1C80033C */  lui        $v1, %hi(D_801BDD44)
    /* 7F28 8013AA5C 44DD638C */  lw         $v1, %lo(D_801BDD44)($v1)
    /* 7F2C 8013AA60 00000000 */  nop
    /* 7F30 8013AA64 02006490 */  lbu        $a0, 0x2($v1)
    /* 7F34 8013AA68 04100202 */  sllv       $v0, $v0, $s0
    /* 7F38 8013AA6C ABEA0408 */  j          .L8013AAAC
    /* 7F3C 8013AA70 25108200 */   or        $v0, $a0, $v0
  .L8013AA74:
    /* 7F40 8013AA74 801F013C */  lui        $at, (0x1F801088 >> 16)
    /* 7F44 8013AA78 21082500 */  addu       $at, $at, $a1
    /* 7F48 8013AA7C 8810258C */  lw         $a1, (0x1F801088 & 0xFFFF)($at)
    /* 7F4C 8013AA80 1580043C */  lui        $a0, %hi(D_8014C8C0)
    /* 7F50 8013AA84 082C050C */  jal        printf
    /* 7F54 8013AA88 C0C88424 */   addiu     $a0, $a0, %lo(D_8014C8C0)
    /* 7F58 8013AA8C 94EA0408 */  j          .L8013AA50
    /* 7F5C 8013AA90 01000224 */   addiu     $v0, $zero, 0x1
  .L8013AA94:
    /* 7F60 8013AA94 1C80033C */  lui        $v1, %hi(D_801BDD44)
    /* 7F64 8013AA98 44DD638C */  lw         $v1, %lo(D_801BDD44)($v1)
    /* 7F68 8013AA9C 04100202 */  sllv       $v0, $v0, $s0
    /* 7F6C 8013AAA0 02006490 */  lbu        $a0, 0x2($v1)
    /* 7F70 8013AAA4 27100200 */  nor        $v0, $zero, $v0
    /* 7F74 8013AAA8 24108200 */  and        $v0, $a0, $v0
  .L8013AAAC:
    /* 7F78 8013AAAC 020062A0 */  sb         $v0, 0x2($v1)
    /* 7F7C 8013AAB0 1C80023C */  lui        $v0, %hi(D_801BDD44)
    /* 7F80 8013AAB4 44DD428C */  lw         $v0, %lo(D_801BDD44)($v0)
    /* 7F84 8013AAB8 00000000 */  nop
    /* 7F88 8013AABC 0000428C */  lw         $v0, 0x0($v0)
    /* 7F8C 8013AAC0 00000000 */  nop
    /* 7F90 8013AAC4 1000A2AF */  sw         $v0, 0x10($sp)
    /* 7F94 8013AAC8 80301000 */  sll        $a2, $s0, 2
    /* 7F98 8013AACC 0300C624 */  addiu      $a2, $a2, 0x3
    /* 7F9C 8013AAD0 01000324 */  addiu      $v1, $zero, 0x1
    /* 7FA0 8013AAD4 0418C300 */  sllv       $v1, $v1, $a2
    /* 7FA4 8013AAD8 801F053C */  lui        $a1, (0x1F801080 >> 16)
    /* 7FA8 8013AADC 8010A534 */  ori        $a1, $a1, (0x1F801080 & 0xFFFF)
    /* 7FAC 8013AAE0 00111000 */  sll        $v0, $s0, 4
    /* 7FB0 8013AAE4 21284500 */  addu       $a1, $v0, $a1
    /* 7FB4 8013AAE8 1C80043C */  lui        $a0, %hi(D_801BDD40)
    /* 7FB8 8013AAEC 40DD848C */  lw         $a0, %lo(D_801BDD40)($a0)
    /* 7FBC 8013AAF0 00141300 */  sll        $v0, $s3, 16
    /* 7FC0 8013AAF4 0000868C */  lw         $a2, 0x0($a0)
    /* 7FC4 8013AAF8 25105400 */  or         $v0, $v0, $s4
    /* 7FC8 8013AAFC 2530C300 */  or         $a2, $a2, $v1
    /* 7FCC 8013AB00 000086AC */  sw         $a2, 0x0($a0)
    /* 7FD0 8013AB04 0000B2AC */  sw         $s2, 0x0($a1)
    /* 7FD4 8013AB08 0400A524 */  addiu      $a1, $a1, 0x4
    /* 7FD8 8013AB0C 0000A2AC */  sw         $v0, 0x0($a1)
    /* 7FDC 8013AB10 1C80033C */  lui        $v1, %hi(D_801BDD28)
    /* 7FE0 8013AB14 28DD638C */  lw         $v1, %lo(D_801BDD28)($v1)
    /* 7FE4 8013AB18 00000000 */  nop
    /* 7FE8 8013AB1C 00006290 */  lbu        $v0, 0x0($v1)
    /* 7FEC 8013AB20 00000000 */  nop
    /* 7FF0 8013AB24 40004230 */  andi       $v0, $v0, 0x40
    /* 7FF4 8013AB28 06004014 */  bnez       $v0, .L8013AB44
    /* 7FF8 8013AB2C 0400A524 */   addiu     $a1, $a1, 0x4
  .L8013AB30:
    /* 7FFC 8013AB30 00006290 */  lbu        $v0, 0x0($v1)
    /* 8000 8013AB34 00000000 */  nop
    /* 8004 8013AB38 40004230 */  andi       $v0, $v0, 0x40
    /* 8008 8013AB3C FCFF4010 */  beqz       $v0, .L8013AB30
    /* 800C 8013AB40 00000000 */   nop
  .L8013AB44:
    /* 8010 8013AB44 4000A28F */  lw         $v0, 0x40($sp)
    /* 8014 8013AB48 00000000 */  nop
    /* 8018 8013AB4C 0000A2AC */  sw         $v0, 0x0($a1)
    /* 801C 8013AB50 0000A28C */  lw         $v0, 0x0($a1)
    /* 8020 8013AB54 00000000 */  nop
    /* 8024 8013AB58 1000A2AF */  sw         $v0, 0x10($sp)
    /* 8028 8013AB5C 2C00BF8F */  lw         $ra, 0x2C($sp)
    /* 802C 8013AB60 2800B48F */  lw         $s4, 0x28($sp)
    /* 8030 8013AB64 2400B38F */  lw         $s3, 0x24($sp)
    /* 8034 8013AB68 2000B28F */  lw         $s2, 0x20($sp)
    /* 8038 8013AB6C 1C00B18F */  lw         $s1, 0x1C($sp)
    /* 803C 8013AB70 1800B08F */  lw         $s0, 0x18($sp)
    /* 8040 8013AB74 0800E003 */  jr         $ra
    /* 8044 8013AB78 3000BD27 */   addiu     $sp, $sp, 0x30
endlabel StCdInterrupt
