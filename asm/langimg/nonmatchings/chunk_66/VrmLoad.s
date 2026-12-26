nonmatching VrmLoad, 0x12C

glabel VrmLoad
    /* 84AA0 80096290 D8FFBD27 */  addiu      $sp, $sp, -0x28
    /* 84AA4 80096294 21280000 */  addu       $a1, $zero, $zero
    /* 84AA8 80096298 1000A627 */  addiu      $a2, $sp, 0x10
    /* 84AAC 8009629C 2000BFAF */  sw         $ra, 0x20($sp)
    /* 84AB0 800962A0 1C00B1AF */  sw         $s1, 0x1C($sp)
    /* 84AB4 800962A4 AB81020C */  jal        LoadFile
    /* 84AB8 800962A8 1800B0AF */   sw        $s0, 0x18($sp)
    /* 84ABC 800962AC 21804000 */  addu       $s0, $v0, $zero
    /* 84AC0 800962B0 21200000 */  addu       $a0, $zero, $zero
    /* 84AC4 800962B4 08000326 */  addiu      $v1, $s0, 0x8
    /* 84AC8 800962B8 A44690AF */  sw         $s0, %gp_rel(gVrm)($gp)
    /* 84ACC 800962BC 0000058E */  lw         $a1, 0x0($s0)
    /* 84AD0 800962C0 1000A78F */  lw         $a3, 0x10($sp)
    /* 84AD4 800962C4 40100500 */  sll        $v0, $a1, 1
    /* 84AD8 800962C8 21104500 */  addu       $v0, $v0, $a1
    /* 84ADC 800962CC 987785AF */  sw         $a1, %gp_rel(gVrmChunkCount)($gp)
    /* 84AE0 800962D0 0400068E */  lw         $a2, 0x4($s0)
    /* 84AE4 800962D4 80100200 */  sll        $v0, $v0, 2
    /* 84AE8 800962D8 907783AF */  sw         $v1, %gp_rel(gVrmChunks)($gp)
    /* 84AEC 800962DC 21186200 */  addu       $v1, $v1, $v0
    /* 84AF0 800962E0 947783AF */  sw         $v1, %gp_rel(gVrmData)($gp)
    /* 84AF4 800962E4 2118E000 */  addu       $v1, $a3, $zero
    /* 84AF8 800962E8 2128C200 */  addu       $a1, $a2, $v0
    /* 84AFC 800962EC 0800A824 */  addiu      $t0, $a1, 0x8
    /* 84B00 800962F0 21880802 */  addu       $s1, $s0, $t0
    /* 84B04 800962F4 1000A824 */  addiu      $t0, $a1, 0x10
    /* 84B08 800962F8 10004224 */  addiu      $v0, $v0, 0x10
    /* 84B0C 800962FC 2130C200 */  addu       $a2, $a2, $v0
    /* 84B10 80096300 2338E600 */  subu       $a3, $a3, $a2
    /* 84B14 80096304 23186700 */  subu       $v1, $v1, $a3
    /* 84B18 80096308 21800802 */  addu       $s0, $s0, $t0
    /* 84B1C 8009630C A7AF020C */  jal        DrawSync
    /* 84B20 80096310 1000A3AF */   sw        $v1, 0x10($sp)
    /* 84B24 80096314 21202002 */  addu       $a0, $s1, $zero
    /* 84B28 80096318 2CB0020C */  jal        func_800AC0B0
    /* 84B2C 8009631C 21280002 */   addu      $a1, $s0, $zero
    /* 84B30 80096320 A7AF020C */  jal        DrawSync
    /* 84B34 80096324 21200000 */   addu      $a0, $zero, $zero
    /* 84B38 80096328 A446848F */  lw         $a0, %gp_rel(gVrm)($gp)
    /* 84B3C 8009632C 1000A58F */  lw         $a1, 0x10($sp)
    /* 84B40 80096330 CCD5020C */  jal        func_800B5730
    /* 84B44 80096334 00000000 */   nop
    /* 84B48 80096338 9877848F */  lw         $a0, %gp_rel(gVrmChunkCount)($gp)
    /* 84B4C 8009633C A44682AF */  sw         $v0, %gp_rel(gVrm)($gp)
    /* 84B50 80096340 18008018 */  blez       $a0, .L800963A4
    /* 84B54 80096344 21300000 */   addu      $a2, $zero, $zero
    /* 84B58 80096348 414C073C */  lui        $a3, (0x4C41504C >> 16)
    /* 84B5C 8009634C 4C50E734 */  ori        $a3, $a3, (0x4C41504C & 0xFFFF)
    /* 84B60 80096350 21280000 */  addu       $a1, $zero, $zero
  .L80096354:
    /* 84B64 80096354 9077828F */  lw         $v0, %gp_rel(gVrmChunks)($gp)
    /* 84B68 80096358 00000000 */  nop
    /* 84B6C 8009635C 2110A200 */  addu       $v0, $a1, $v0
    /* 84B70 80096360 0400438C */  lw         $v1, 0x4($v0)
    /* 84B74 80096364 00000000 */  nop
    /* 84B78 80096368 0A006714 */  bne        $v1, $a3, .L80096394
    /* 84B7C 8009636C 00000000 */   nop
    /* 84B80 80096370 9477848F */  lw         $a0, %gp_rel(gVrmData)($gp)
    /* 84B84 80096374 0000438C */  lw         $v1, 0x0($v0)
    /* 84B88 80096378 00000000 */  nop
    /* 84B8C 8009637C 21188300 */  addu       $v1, $a0, $v1
    /* 84B90 80096380 0800628C */  lw         $v0, 0x8($v1)
    /* 84B94 80096384 00000000 */  nop
    /* 84B98 80096388 21208200 */  addu       $a0, $a0, $v0
    /* 84B9C 8009638C 080064AC */  sw         $a0, 0x8($v1)
    /* 84BA0 80096390 9877848F */  lw         $a0, %gp_rel(gVrmChunkCount)($gp)
  .L80096394:
    /* 84BA4 80096394 0100C624 */  addiu      $a2, $a2, 0x1
    /* 84BA8 80096398 2A10C400 */  slt        $v0, $a2, $a0
    /* 84BAC 8009639C EDFF4014 */  bnez       $v0, .L80096354
    /* 84BB0 800963A0 0C00A524 */   addiu     $a1, $a1, 0xC
  .L800963A4:
    /* 84BB4 800963A4 2000BF8F */  lw         $ra, 0x20($sp)
    /* 84BB8 800963A8 1C00B18F */  lw         $s1, 0x1C($sp)
    /* 84BBC 800963AC 1800B08F */  lw         $s0, 0x18($sp)
    /* 84BC0 800963B0 01000224 */  addiu      $v0, $zero, 0x1
    /* 84BC4 800963B4 0800E003 */  jr         $ra
    /* 84BC8 800963B8 2800BD27 */   addiu     $sp, $sp, 0x28
endlabel VrmLoad
