nonmatching func_80049C14, 0xB60

glabel func_80049C14
    /* 38424 80049C14 70FCBD27 */  addiu      $sp, $sp, -0x390
    /* 38428 80049C18 9003A4AF */  sw         $a0, 0x390($sp)
    /* 3842C 80049C1C 0D80043C */  lui        $a0, %hi(gGameTrack)
    /* 38430 80049C20 385F848C */  lw         $a0, %lo(gGameTrack)($a0)
    /* 38434 80049C24 0D80053C */  lui        $a1, %hi(gGameMode)
    /* 38438 80049C28 405FA58C */  lw         $a1, %lo(gGameMode)($a1)
    /* 3843C 80049C2C 9003A88F */  lw         $t0, 0x390($sp)
    /* 38440 80049C30 8C03BFAF */  sw         $ra, 0x38C($sp)
    /* 38444 80049C34 8803BEAF */  sw         $fp, 0x388($sp)
    /* 38448 80049C38 8403B7AF */  sw         $s7, 0x384($sp)
    /* 3844C 80049C3C 8003B6AF */  sw         $s6, 0x380($sp)
    /* 38450 80049C40 7C03B5AF */  sw         $s5, 0x37C($sp)
    /* 38454 80049C44 7803B4AF */  sw         $s4, 0x378($sp)
    /* 38458 80049C48 7403B3AF */  sw         $s3, 0x374($sp)
    /* 3845C 80049C4C 7003B2AF */  sw         $s2, 0x370($sp)
    /* 38460 80049C50 6C03B1AF */  sw         $s1, 0x36C($sp)
    /* 38464 80049C54 6803B0AF */  sw         $s0, 0x368($sp)
    /* 38468 80049C58 0400038D */  lw         $v1, 0x4($t0)
    /* 3846C 80049C5C 0D80063C */  lui        $a2, %hi(D_800D5F3C)
    /* 38470 80049C60 3C5FC68C */  lw         $a2, %lo(D_800D5F3C)($a2)
    /* 38474 80049C64 0000718C */  lw         $s1, 0x0($v1)
    /* 38478 80049C68 0400638C */  lw         $v1, 0x4($v1)
    /* 3847C 80049C6C 7726010C */  jal        func_800499DC
    /* 38480 80049C70 4403A3AF */   sw        $v1, 0x344($sp)
    /* 38484 80049C74 A458020C */  jal        VrmLoad
    /* 38488 80049C78 21204000 */   addu      $a0, $v0, $zero
    /* 3848C 80049C7C 3980000C */  jal        func_800200E4
    /* 38490 80049C80 00000000 */   nop
    /* 38494 80049C84 8271010C */  jal        func_8005C608
    /* 38498 80049C88 00000000 */   nop
    /* 3849C 80049C8C 0D80043C */  lui        $a0, %hi(gGameTrack)
    /* 384A0 80049C90 385F848C */  lw         $a0, %lo(gGameTrack)($a0)
    /* 384A4 80049C94 0D80053C */  lui        $a1, %hi(gGameMode)
    /* 384A8 80049C98 405FA58C */  lw         $a1, %lo(gGameMode)($a1)
    /* 384AC 80049C9C 0D80063C */  lui        $a2, %hi(D_800D5F3C)
    /* 384B0 80049CA0 3C5FC68C */  lw         $a2, %lo(D_800D5F3C)($a2)
    /* 384B4 80049CA4 E726010C */  jal        func_80049B9C
    /* 384B8 80049CA8 4003A0AF */   sw        $zero, 0x340($sp)
    /* 384BC 80049CAC 709C020C */  jal        __builtin_new
    /* 384C0 80049CB0 4C000424 */   addiu     $a0, $zero, 0x4C
    /* 384C4 80049CB4 39DD010C */  jal        __11CanimVertex
    /* 384C8 80049CB8 21204000 */   addu      $a0, $v0, $zero
    /* 384CC 80049CBC 9C000424 */  addiu      $a0, $zero, 0x9C
    /* 384D0 80049CC0 709C020C */  jal        __builtin_new
    /* 384D4 80049CC4 21F04000 */   addu      $fp, $v0, $zero
    /* 384D8 80049CC8 21A04000 */  addu       $s4, $v0, $zero
    /* 384DC 80049CCC 4DD1010C */  jal        CanimBaseInit
    /* 384E0 80049CD0 21208002 */   addu      $a0, $s4, $zero
    /* 384E4 80049CD4 48000424 */  addiu      $a0, $zero, 0x48
    /* 384E8 80049CD8 0D80023C */  lui        $v0, %hi(_vt.9CanimMove)
    /* 384EC 80049CDC B4874224 */  addiu      $v0, $v0, %lo(_vt.9CanimMove)
    /* 384F0 80049CE0 4803B4AF */  sw         $s4, 0x348($sp)
    /* 384F4 80049CE4 340082AE */  sw         $v0, 0x34($s4)
    /* 384F8 80049CE8 709C020C */  jal        __builtin_new
    /* 384FC 80049CEC 940080A2 */   sb        $zero, 0x94($s4)
    /* 38500 80049CF0 6DD9010C */  jal        __9CanimSide
    /* 38504 80049CF4 21204000 */   addu      $a0, $v0, $zero
    /* 38508 80049CF8 A0000424 */  addiu      $a0, $zero, 0xA0
    /* 3850C 80049CFC 709C020C */  jal        __builtin_new
    /* 38510 80049D00 21B04000 */   addu      $s6, $v0, $zero
    /* 38514 80049D04 1AD9010C */  jal        __15CanimMoveCamera
    /* 38518 80049D08 21204000 */   addu      $a0, $v0, $zero
    /* 3851C 80049D0C 54000424 */  addiu      $a0, $zero, 0x54
    /* 38520 80049D10 709C020C */  jal        __builtin_new
    /* 38524 80049D14 4C03A2AF */   sw        $v0, 0x34C($sp)
    /* 38528 80049D18 0058000C */  jal        __6Cobjet
    /* 3852C 80049D1C 21204000 */   addu      $a0, $v0, $zero
    /* 38530 80049D20 64000424 */  addiu      $a0, $zero, 0x64
    /* 38534 80049D24 709C020C */  jal        __builtin_new
    /* 38538 80049D28 5003A2AF */   sw        $v0, 0x350($sp)
    /* 3853C 80049D2C 21A84000 */  addu       $s5, $v0, $zero
    /* 38540 80049D30 0058000C */  jal        __6Cobjet
    /* 38544 80049D34 2120A002 */   addu      $a0, $s5, $zero
    /* 38548 80049D38 60000424 */  addiu      $a0, $zero, 0x60
    /* 3854C 80049D3C 0C80033C */  lui        $v1, %hi(_vt.9CobjetHud)
    /* 38550 80049D40 E8646324 */  addiu      $v1, $v1, %lo(_vt.9CobjetHud)
    /* 38554 80049D44 5403B5AF */  sw         $s5, 0x354($sp)
    /* 38558 80049D48 709C020C */  jal        __builtin_new
    /* 3855C 80049D4C 5000A3AE */   sw        $v1, 0x50($s5)
    /* 38560 80049D50 3D60000C */  jal        __18CobjetCameraMotion
    /* 38564 80049D54 21204000 */   addu      $a0, $v0, $zero
    /* 38568 80049D58 D4050424 */  addiu      $a0, $zero, 0x5D4
    /* 3856C 80049D5C 709C020C */  jal        __builtin_new
    /* 38570 80049D60 5803A2AF */   sw        $v0, 0x358($sp)
    /* 38574 80049D64 1990000C */  jal        __16CobjetMotoHumain
    /* 38578 80049D68 21204000 */   addu      $a0, $v0, $zero
    /* 3857C 80049D6C 5C000424 */  addiu      $a0, $zero, 0x5C
    /* 38580 80049D70 709C020C */  jal        __builtin_new
    /* 38584 80049D74 5C03A2AF */   sw        $v0, 0x35C($sp)
    /* 38588 80049D78 21984000 */  addu       $s3, $v0, $zero
    /* 3858C 80049D7C 0058000C */  jal        __6Cobjet
    /* 38590 80049D80 21206002 */   addu      $a0, $s3, $zero
    /* 38594 80049D84 14000424 */  addiu      $a0, $zero, 0x14
    /* 38598 80049D88 0C80023C */  lui        $v0, %hi(_vt.12CobjetVFonts)
    /* 3859C 80049D8C D8644224 */  addiu      $v0, $v0, %lo(_vt.12CobjetVFonts)
    /* 385A0 80049D90 6003B3AF */  sw         $s3, 0x360($sp)
    /* 385A4 80049D94 500062AE */  sw         $v0, 0x50($s3)
    /* 385A8 80049D98 540060AE */  sw         $zero, 0x54($s3)
    /* 385AC 80049D9C 709C020C */  jal        __builtin_new
    /* 385B0 80049DA0 580060AE */   sw        $zero, 0x58($s3)
    /* 385B4 80049DA4 21904000 */  addu       $s2, $v0, $zero
    /* 385B8 80049DA8 AB57000C */  jal        __5CName
    /* 385BC 80049DAC 21204002 */   addu      $a0, $s2, $zero
    /* 385C0 80049DB0 58000424 */  addiu      $a0, $zero, 0x58
    /* 385C4 80049DB4 0C80023C */  lui        $v0, %hi(_vt.14Cobjet2dVFonts)
    /* 385C8 80049DB8 F8644224 */  addiu      $v0, $v0, %lo(_vt.14Cobjet2dVFonts)
    /* 385CC 80049DBC 6403B2AF */  sw         $s2, 0x364($sp)
    /* 385D0 80049DC0 080042AE */  sw         $v0, 0x8($s2)
    /* 385D4 80049DC4 0C0040AE */  sw         $zero, 0xC($s2)
    /* 385D8 80049DC8 709C020C */  jal        __builtin_new
    /* 385DC 80049DCC 100040AE */   sw        $zero, 0x10($s2)
    /* 385E0 80049DD0 4C60000C */  jal        __17CobjetLightMotion
    /* 385E4 80049DD4 21204000 */   addu      $a0, $v0, $zero
    /* 385E8 80049DD8 B001B027 */  addiu      $s0, $sp, 0x1B0
    /* 385EC 80049DDC 21200002 */  addu       $a0, $s0, $zero
    /* 385F0 80049DE0 21280000 */  addu       $a1, $zero, $zero
    /* 385F4 80049DE4 24000624 */  addiu      $a2, $zero, 0x24
    /* 385F8 80049DE8 56D8020C */  jal        memset
    /* 385FC 80049DEC 21B84000 */   addu      $s7, $v0, $zero
    /* 38600 80049DF0 BC01A427 */  addiu      $a0, $sp, 0x1BC
    /* 38604 80049DF4 21280000 */  addu       $a1, $zero, $zero
    /* 38608 80049DF8 0C80023C */  lui        $v0, %hi(D_800C5F50)
    /* 3860C 80049DFC 505F4824 */  addiu      $t0, $v0, %lo(D_800C5F50)
    /* 38610 80049E00 03000989 */  lwl        $t1, 0x3($t0)
    /* 38614 80049E04 00000999 */  lwr        $t1, 0x0($t0)
    /* 38618 80049E08 07000A89 */  lwl        $t2, 0x7($t0)
    /* 3861C 80049E0C 04000A99 */  lwr        $t2, 0x4($t0)
    /* 38620 80049E10 0B000B89 */  lwl        $t3, 0xB($t0)
    /* 38624 80049E14 08000B99 */  lwr        $t3, 0x8($t0)
    /* 38628 80049E18 B301A9AB */  swl        $t1, 0x1B3($sp)
    /* 3862C 80049E1C B001A9BB */  swr        $t1, 0x1B0($sp)
    /* 38630 80049E20 B701AAAB */  swl        $t2, 0x1B7($sp)
    /* 38634 80049E24 B401AABB */  swr        $t2, 0x1B4($sp)
    /* 38638 80049E28 BB01ABAB */  swl        $t3, 0x1BB($sp)
    /* 3863C 80049E2C B801ABBB */  swr        $t3, 0x1B8($sp)
    /* 38640 80049E30 56D8020C */  jal        memset
    /* 38644 80049E34 14000624 */   addiu     $a2, $zero, 0x14
    /* 38648 80049E38 D401A427 */  addiu      $a0, $sp, 0x1D4
    /* 3864C 80049E3C 21280000 */  addu       $a1, $zero, $zero
    /* 38650 80049E40 3400C38F */  lw         $v1, 0x34($fp)
    /* 38654 80049E44 24000624 */  addiu      $a2, $zero, 0x24
    /* 38658 80049E48 56D8020C */  jal        memset
    /* 3865C 80049E4C D001A3AF */   sw        $v1, 0x1D0($sp)
    /* 38660 80049E50 DE01A427 */  addiu      $a0, $sp, 0x1DE
    /* 38664 80049E54 21280000 */  addu       $a1, $zero, $zero
    /* 38668 80049E58 0C80023C */  lui        $v0, %hi(D_800C5F5C)
    /* 3866C 80049E5C 5C5F4824 */  addiu      $t0, $v0, %lo(D_800C5F5C)
    /* 38670 80049E60 03000989 */  lwl        $t1, 0x3($t0)
    /* 38674 80049E64 00000999 */  lwr        $t1, 0x0($t0)
    /* 38678 80049E68 07000A89 */  lwl        $t2, 0x7($t0)
    /* 3867C 80049E6C 04000A99 */  lwr        $t2, 0x4($t0)
    /* 38680 80049E70 08000B81 */  lb         $t3, 0x8($t0)
    /* 38684 80049E74 D701A9AB */  swl        $t1, 0x1D7($sp)
    /* 38688 80049E78 D401A9BB */  swr        $t1, 0x1D4($sp)
    /* 3868C 80049E7C DB01AAAB */  swl        $t2, 0x1DB($sp)
    /* 38690 80049E80 D801AABB */  swr        $t2, 0x1D8($sp)
    /* 38694 80049E84 DC01ABA3 */  sb         $t3, 0x1DC($sp)
    /* 38698 80049E88 09000981 */  lb         $t1, 0x9($t0)
    /* 3869C 80049E8C 00000000 */  nop
    /* 386A0 80049E90 DD01A9A3 */  sb         $t1, 0x1DD($sp)
    /* 386A4 80049E94 56D8020C */  jal        memset
    /* 386A8 80049E98 16000624 */   addiu     $a2, $zero, 0x16
    /* 386AC 80049E9C F801A427 */  addiu      $a0, $sp, 0x1F8
    /* 386B0 80049EA0 21280000 */  addu       $a1, $zero, $zero
    /* 386B4 80049EA4 3400C38E */  lw         $v1, 0x34($s6)
    /* 386B8 80049EA8 24000624 */  addiu      $a2, $zero, 0x24
    /* 386BC 80049EAC 56D8020C */  jal        memset
    /* 386C0 80049EB0 F401A3AF */   sw        $v1, 0x1F4($sp)
    /* 386C4 80049EB4 0202A427 */  addiu      $a0, $sp, 0x202
    /* 386C8 80049EB8 21280000 */  addu       $a1, $zero, $zero
    /* 386CC 80049EBC 0C80023C */  lui        $v0, %hi(D_800C5F68)
    /* 386D0 80049EC0 685F4824 */  addiu      $t0, $v0, %lo(D_800C5F68)
    /* 386D4 80049EC4 03000989 */  lwl        $t1, 0x3($t0)
    /* 386D8 80049EC8 00000999 */  lwr        $t1, 0x0($t0)
    /* 386DC 80049ECC 07000A89 */  lwl        $t2, 0x7($t0)
    /* 386E0 80049ED0 04000A99 */  lwr        $t2, 0x4($t0)
    /* 386E4 80049ED4 08000B81 */  lb         $t3, 0x8($t0)
    /* 386E8 80049ED8 FB01A9AB */  swl        $t1, 0x1FB($sp)
    /* 386EC 80049EDC F801A9BB */  swr        $t1, 0x1F8($sp)
    /* 386F0 80049EE0 FF01AAAB */  swl        $t2, 0x1FF($sp)
    /* 386F4 80049EE4 FC01AABB */  swr        $t2, 0x1FC($sp)
    /* 386F8 80049EE8 0002ABA3 */  sb         $t3, 0x200($sp)
    /* 386FC 80049EEC 09000981 */  lb         $t1, 0x9($t0)
    /* 38700 80049EF0 00000000 */  nop
    /* 38704 80049EF4 0102A9A3 */  sb         $t1, 0x201($sp)
    /* 38708 80049EF8 56D8020C */  jal        memset
    /* 3870C 80049EFC 16000624 */   addiu     $a2, $zero, 0x16
    /* 38710 80049F00 1C02A427 */  addiu      $a0, $sp, 0x21C
    /* 38714 80049F04 21280000 */  addu       $a1, $zero, $zero
    /* 38718 80049F08 3400838E */  lw         $v1, 0x34($s4)
    /* 3871C 80049F0C 24000624 */  addiu      $a2, $zero, 0x24
    /* 38720 80049F10 56D8020C */  jal        memset
    /* 38724 80049F14 1802A3AF */   sw        $v1, 0x218($sp)
    /* 38728 80049F18 2C02A427 */  addiu      $a0, $sp, 0x22C
    /* 3872C 80049F1C 21280000 */  addu       $a1, $zero, $zero
    /* 38730 80049F20 0C80023C */  lui        $v0, %hi(D_800C5F74)
    /* 38734 80049F24 745F4824 */  addiu      $t0, $v0, %lo(D_800C5F74)
    /* 38738 80049F28 03000989 */  lwl        $t1, 0x3($t0)
    /* 3873C 80049F2C 00000999 */  lwr        $t1, 0x0($t0)
    /* 38740 80049F30 07000A89 */  lwl        $t2, 0x7($t0)
    /* 38744 80049F34 04000A99 */  lwr        $t2, 0x4($t0)
    /* 38748 80049F38 0B000B89 */  lwl        $t3, 0xB($t0)
    /* 3874C 80049F3C 08000B99 */  lwr        $t3, 0x8($t0)
    /* 38750 80049F40 1F02A9AB */  swl        $t1, 0x21F($sp)
    /* 38754 80049F44 1C02A9BB */  swr        $t1, 0x21C($sp)
    /* 38758 80049F48 2302AAAB */  swl        $t2, 0x223($sp)
    /* 3875C 80049F4C 2002AABB */  swr        $t2, 0x220($sp)
    /* 38760 80049F50 2702ABAB */  swl        $t3, 0x227($sp)
    /* 38764 80049F54 2402ABBB */  swr        $t3, 0x224($sp)
    /* 38768 80049F58 0F000989 */  lwl        $t1, 0xF($t0)
    /* 3876C 80049F5C 0C000999 */  lwr        $t1, 0xC($t0)
    /* 38770 80049F60 00000000 */  nop
    /* 38774 80049F64 2B02A9AB */  swl        $t1, 0x22B($sp)
    /* 38778 80049F68 2802A9BB */  swr        $t1, 0x228($sp)
    /* 3877C 80049F6C 56D8020C */  jal        memset
    /* 38780 80049F70 10000624 */   addiu     $a2, $zero, 0x10
    /* 38784 80049F74 4002A427 */  addiu      $a0, $sp, 0x240
    /* 38788 80049F78 4C03A98F */  lw         $t1, 0x34C($sp)
    /* 3878C 80049F7C 21280000 */  addu       $a1, $zero, $zero
    /* 38790 80049F80 3400238D */  lw         $v1, 0x34($t1)
    /* 38794 80049F84 24000624 */  addiu      $a2, $zero, 0x24
    /* 38798 80049F88 56D8020C */  jal        memset
    /* 3879C 80049F8C 3C02A3AF */   sw        $v1, 0x23C($sp)
    /* 387A0 80049F90 4702A427 */  addiu      $a0, $sp, 0x247
    /* 387A4 80049F94 21280000 */  addu       $a1, $zero, $zero
    /* 387A8 80049F98 0C80023C */  lui        $v0, %hi(D_800C5F84)
    /* 387AC 80049F9C 845F4924 */  addiu      $t1, $v0, %lo(D_800C5F84)
    /* 387B0 80049FA0 03002A89 */  lwl        $t2, 0x3($t1)
    /* 387B4 80049FA4 00002A99 */  lwr        $t2, 0x0($t1)
    /* 387B8 80049FA8 04002B81 */  lb         $t3, 0x4($t1)
    /* 387BC 80049FAC 05002881 */  lb         $t0, 0x5($t1)
    /* 387C0 80049FB0 4302AAAB */  swl        $t2, 0x243($sp)
    /* 387C4 80049FB4 4002AABB */  swr        $t2, 0x240($sp)
    /* 387C8 80049FB8 4402ABA3 */  sb         $t3, 0x244($sp)
    /* 387CC 80049FBC 4502A8A3 */  sb         $t0, 0x245($sp)
    /* 387D0 80049FC0 06002A81 */  lb         $t2, 0x6($t1)
    /* 387D4 80049FC4 00000000 */  nop
    /* 387D8 80049FC8 4602AAA3 */  sb         $t2, 0x246($sp)
    /* 387DC 80049FCC 56D8020C */  jal        memset
    /* 387E0 80049FD0 19000624 */   addiu     $a2, $zero, 0x19
    /* 387E4 80049FD4 6402A427 */  addiu      $a0, $sp, 0x264
    /* 387E8 80049FD8 5003AA8F */  lw         $t2, 0x350($sp)
    /* 387EC 80049FDC 21280000 */  addu       $a1, $zero, $zero
    /* 387F0 80049FE0 5000438D */  lw         $v1, 0x50($t2)
    /* 387F4 80049FE4 24000624 */  addiu      $a2, $zero, 0x24
    /* 387F8 80049FE8 56D8020C */  jal        memset
    /* 387FC 80049FEC 6002A3AF */   sw        $v1, 0x260($sp)
    /* 38800 80049FF0 6E02A427 */  addiu      $a0, $sp, 0x26E
    /* 38804 80049FF4 21280000 */  addu       $a1, $zero, $zero
    /* 38808 80049FF8 0C80023C */  lui        $v0, %hi(D_800C5F8C)
    /* 3880C 80049FFC 8C5F4A24 */  addiu      $t2, $v0, %lo(D_800C5F8C)
    /* 38810 8004A000 03004B89 */  lwl        $t3, 0x3($t2)
    /* 38814 8004A004 00004B99 */  lwr        $t3, 0x0($t2)
    /* 38818 8004A008 07004889 */  lwl        $t0, 0x7($t2)
    /* 3881C 8004A00C 04004899 */  lwr        $t0, 0x4($t2)
    /* 38820 8004A010 08004981 */  lb         $t1, 0x8($t2)
    /* 38824 8004A014 6702ABAB */  swl        $t3, 0x267($sp)
    /* 38828 8004A018 6402ABBB */  swr        $t3, 0x264($sp)
    /* 3882C 8004A01C 6B02A8AB */  swl        $t0, 0x26B($sp)
    /* 38830 8004A020 6802A8BB */  swr        $t0, 0x268($sp)
    /* 38834 8004A024 6C02A9A3 */  sb         $t1, 0x26C($sp)
    /* 38838 8004A028 09004B81 */  lb         $t3, 0x9($t2)
    /* 3883C 8004A02C 00000000 */  nop
    /* 38840 8004A030 6D02ABA3 */  sb         $t3, 0x26D($sp)
    /* 38844 8004A034 56D8020C */  jal        memset
    /* 38848 8004A038 16000624 */   addiu     $a2, $zero, 0x16
    /* 3884C 8004A03C 8802A427 */  addiu      $a0, $sp, 0x288
    /* 38850 8004A040 21280000 */  addu       $a1, $zero, $zero
    /* 38854 8004A044 5000A38E */  lw         $v1, 0x50($s5)
    /* 38858 8004A048 24000624 */  addiu      $a2, $zero, 0x24
    /* 3885C 8004A04C 56D8020C */  jal        memset
    /* 38860 8004A050 8402A3AF */   sw        $v1, 0x284($sp)
    /* 38864 8004A054 9B02A427 */  addiu      $a0, $sp, 0x29B
    /* 38868 8004A058 21280000 */  addu       $a1, $zero, $zero
    /* 3886C 8004A05C 0C80023C */  lui        $v0, %hi(D_800C5F98)
    /* 38870 8004A060 985F4A24 */  addiu      $t2, $v0, %lo(D_800C5F98)
    /* 38874 8004A064 03004B89 */  lwl        $t3, 0x3($t2)
    /* 38878 8004A068 00004B99 */  lwr        $t3, 0x0($t2)
    /* 3887C 8004A06C 07004889 */  lwl        $t0, 0x7($t2)
    /* 38880 8004A070 04004899 */  lwr        $t0, 0x4($t2)
    /* 38884 8004A074 0B004989 */  lwl        $t1, 0xB($t2)
    /* 38888 8004A078 08004999 */  lwr        $t1, 0x8($t2)
    /* 3888C 8004A07C 8B02ABAB */  swl        $t3, 0x28B($sp)
    /* 38890 8004A080 8802ABBB */  swr        $t3, 0x288($sp)
    /* 38894 8004A084 8F02A8AB */  swl        $t0, 0x28F($sp)
    /* 38898 8004A088 8C02A8BB */  swr        $t0, 0x28C($sp)
    /* 3889C 8004A08C 9302A9AB */  swl        $t1, 0x293($sp)
    /* 388A0 8004A090 9002A9BB */  swr        $t1, 0x290($sp)
    /* 388A4 8004A094 0F004B89 */  lwl        $t3, 0xF($t2)
    /* 388A8 8004A098 0C004B99 */  lwr        $t3, 0xC($t2)
    /* 388AC 8004A09C 10004881 */  lb         $t0, 0x10($t2)
    /* 388B0 8004A0A0 11004981 */  lb         $t1, 0x11($t2)
    /* 388B4 8004A0A4 9702ABAB */  swl        $t3, 0x297($sp)
    /* 388B8 8004A0A8 9402ABBB */  swr        $t3, 0x294($sp)
    /* 388BC 8004A0AC 9802A8A3 */  sb         $t0, 0x298($sp)
    /* 388C0 8004A0B0 9902A9A3 */  sb         $t1, 0x299($sp)
    /* 388C4 8004A0B4 12004B81 */  lb         $t3, 0x12($t2)
    /* 388C8 8004A0B8 00000000 */  nop
    /* 388CC 8004A0BC 9A02ABA3 */  sb         $t3, 0x29A($sp)
    /* 388D0 8004A0C0 56D8020C */  jal        memset
    /* 388D4 8004A0C4 0D000624 */   addiu     $a2, $zero, 0xD
    /* 388D8 8004A0C8 AC02A427 */  addiu      $a0, $sp, 0x2AC
    /* 388DC 8004A0CC 5803AB8F */  lw         $t3, 0x358($sp)
    /* 388E0 8004A0D0 21280000 */  addu       $a1, $zero, $zero
    /* 388E4 8004A0D4 5000638D */  lw         $v1, 0x50($t3)
    /* 388E8 8004A0D8 24000624 */  addiu      $a2, $zero, 0x24
    /* 388EC 8004A0DC 56D8020C */  jal        memset
    /* 388F0 8004A0E0 A802A3AF */   sw        $v1, 0x2A8($sp)
    /* 388F4 8004A0E4 BD02A427 */  addiu      $a0, $sp, 0x2BD
    /* 388F8 8004A0E8 21280000 */  addu       $a1, $zero, $zero
    /* 388FC 8004A0EC 0C80023C */  lui        $v0, %hi(D_800C5FAC)
    /* 38900 8004A0F0 AC5F4B24 */  addiu      $t3, $v0, %lo(D_800C5FAC)
    /* 38904 8004A0F4 03006889 */  lwl        $t0, 0x3($t3)
    /* 38908 8004A0F8 00006899 */  lwr        $t0, 0x0($t3)
    /* 3890C 8004A0FC 07006989 */  lwl        $t1, 0x7($t3)
    /* 38910 8004A100 04006999 */  lwr        $t1, 0x4($t3)
    /* 38914 8004A104 0B006A89 */  lwl        $t2, 0xB($t3)
    /* 38918 8004A108 08006A99 */  lwr        $t2, 0x8($t3)
    /* 3891C 8004A10C AF02A8AB */  swl        $t0, 0x2AF($sp)
    /* 38920 8004A110 AC02A8BB */  swr        $t0, 0x2AC($sp)
    /* 38924 8004A114 B302A9AB */  swl        $t1, 0x2B3($sp)
    /* 38928 8004A118 B002A9BB */  swr        $t1, 0x2B0($sp)
    /* 3892C 8004A11C B702AAAB */  swl        $t2, 0x2B7($sp)
    /* 38930 8004A120 B402AABB */  swr        $t2, 0x2B4($sp)
    /* 38934 8004A124 0F006889 */  lwl        $t0, 0xF($t3)
    /* 38938 8004A128 0C006899 */  lwr        $t0, 0xC($t3)
    /* 3893C 8004A12C 10006981 */  lb         $t1, 0x10($t3)
    /* 38940 8004A130 BB02A8AB */  swl        $t0, 0x2BB($sp)
    /* 38944 8004A134 B802A8BB */  swr        $t0, 0x2B8($sp)
    /* 38948 8004A138 BC02A9A3 */  sb         $t1, 0x2BC($sp)
    /* 3894C 8004A13C 56D8020C */  jal        memset
    /* 38950 8004A140 0F000624 */   addiu     $a2, $zero, 0xF
    /* 38954 8004A144 D002A427 */  addiu      $a0, $sp, 0x2D0
    /* 38958 8004A148 5C03A88F */  lw         $t0, 0x35C($sp)
    /* 3895C 8004A14C 21280000 */  addu       $a1, $zero, $zero
    /* 38960 8004A150 5000038D */  lw         $v1, 0x50($t0)
    /* 38964 8004A154 24000624 */  addiu      $a2, $zero, 0x24
    /* 38968 8004A158 56D8020C */  jal        memset
    /* 3896C 8004A15C CC02A3AF */   sw        $v1, 0x2CC($sp)
    /* 38970 8004A160 DD02A427 */  addiu      $a0, $sp, 0x2DD
    /* 38974 8004A164 21280000 */  addu       $a1, $zero, $zero
    /* 38978 8004A168 0C80023C */  lui        $v0, %hi(D_800C5FC0)
    /* 3897C 8004A16C C05F4824 */  addiu      $t0, $v0, %lo(D_800C5FC0)
    /* 38980 8004A170 03000989 */  lwl        $t1, 0x3($t0)
    /* 38984 8004A174 00000999 */  lwr        $t1, 0x0($t0)
    /* 38988 8004A178 07000A89 */  lwl        $t2, 0x7($t0)
    /* 3898C 8004A17C 04000A99 */  lwr        $t2, 0x4($t0)
    /* 38990 8004A180 0B000B89 */  lwl        $t3, 0xB($t0)
    /* 38994 8004A184 08000B99 */  lwr        $t3, 0x8($t0)
    /* 38998 8004A188 D302A9AB */  swl        $t1, 0x2D3($sp)
    /* 3899C 8004A18C D002A9BB */  swr        $t1, 0x2D0($sp)
    /* 389A0 8004A190 D702AAAB */  swl        $t2, 0x2D7($sp)
    /* 389A4 8004A194 D402AABB */  swr        $t2, 0x2D4($sp)
    /* 389A8 8004A198 DB02ABAB */  swl        $t3, 0x2DB($sp)
    /* 389AC 8004A19C D802ABBB */  swr        $t3, 0x2D8($sp)
    /* 389B0 8004A1A0 0C000981 */  lb         $t1, 0xC($t0)
    /* 389B4 8004A1A4 00000000 */  nop
    /* 389B8 8004A1A8 DC02A9A3 */  sb         $t1, 0x2DC($sp)
    /* 389BC 8004A1AC 56D8020C */  jal        memset
    /* 389C0 8004A1B0 13000624 */   addiu     $a2, $zero, 0x13
    /* 389C4 8004A1B4 F402A427 */  addiu      $a0, $sp, 0x2F4
    /* 389C8 8004A1B8 21280000 */  addu       $a1, $zero, $zero
    /* 389CC 8004A1BC 5000638E */  lw         $v1, 0x50($s3)
    /* 389D0 8004A1C0 24000624 */  addiu      $a2, $zero, 0x24
    /* 389D4 8004A1C4 56D8020C */  jal        memset
    /* 389D8 8004A1C8 F002A3AF */   sw        $v1, 0x2F0($sp)
    /* 389DC 8004A1CC 0303A427 */  addiu      $a0, $sp, 0x303
    /* 389E0 8004A1D0 21280000 */  addu       $a1, $zero, $zero
    /* 389E4 8004A1D4 0C80023C */  lui        $v0, %hi(D_800C5FD0)
    /* 389E8 8004A1D8 D05F4824 */  addiu      $t0, $v0, %lo(D_800C5FD0)
    /* 389EC 8004A1DC 03000989 */  lwl        $t1, 0x3($t0)
    /* 389F0 8004A1E0 00000999 */  lwr        $t1, 0x0($t0)
    /* 389F4 8004A1E4 07000A89 */  lwl        $t2, 0x7($t0)
    /* 389F8 8004A1E8 04000A99 */  lwr        $t2, 0x4($t0)
    /* 389FC 8004A1EC 0B000B89 */  lwl        $t3, 0xB($t0)
    /* 38A00 8004A1F0 08000B99 */  lwr        $t3, 0x8($t0)
    /* 38A04 8004A1F4 F702A9AB */  swl        $t1, 0x2F7($sp)
    /* 38A08 8004A1F8 F402A9BB */  swr        $t1, 0x2F4($sp)
    /* 38A0C 8004A1FC FB02AAAB */  swl        $t2, 0x2FB($sp)
    /* 38A10 8004A200 F802AABB */  swr        $t2, 0x2F8($sp)
    /* 38A14 8004A204 FF02ABAB */  swl        $t3, 0x2FF($sp)
    /* 38A18 8004A208 FC02ABBB */  swr        $t3, 0x2FC($sp)
    /* 38A1C 8004A20C 0C000981 */  lb         $t1, 0xC($t0)
    /* 38A20 8004A210 0D000A81 */  lb         $t2, 0xD($t0)
    /* 38A24 8004A214 0E000B81 */  lb         $t3, 0xE($t0)
    /* 38A28 8004A218 0003A9A3 */  sb         $t1, 0x300($sp)
    /* 38A2C 8004A21C 0103AAA3 */  sb         $t2, 0x301($sp)
    /* 38A30 8004A220 0203ABA3 */  sb         $t3, 0x302($sp)
    /* 38A34 8004A224 56D8020C */  jal        memset
    /* 38A38 8004A228 11000624 */   addiu     $a2, $zero, 0x11
    /* 38A3C 8004A22C 1803A427 */  addiu      $a0, $sp, 0x318
    /* 38A40 8004A230 21280000 */  addu       $a1, $zero, $zero
    /* 38A44 8004A234 0800438E */  lw         $v1, 0x8($s2)
    /* 38A48 8004A238 24000624 */  addiu      $a2, $zero, 0x24
    /* 38A4C 8004A23C 56D8020C */  jal        memset
    /* 38A50 8004A240 1403A3AF */   sw        $v1, 0x314($sp)
    /* 38A54 8004A244 2A03A427 */  addiu      $a0, $sp, 0x32A
    /* 38A58 8004A248 21280000 */  addu       $a1, $zero, $zero
    /* 38A5C 8004A24C 0C80023C */  lui        $v0, %hi(D_800C5FE0)
    /* 38A60 8004A250 E05F4824 */  addiu      $t0, $v0, %lo(D_800C5FE0)
    /* 38A64 8004A254 03000989 */  lwl        $t1, 0x3($t0)
    /* 38A68 8004A258 00000999 */  lwr        $t1, 0x0($t0)
    /* 38A6C 8004A25C 07000A89 */  lwl        $t2, 0x7($t0)
    /* 38A70 8004A260 04000A99 */  lwr        $t2, 0x4($t0)
    /* 38A74 8004A264 0B000B89 */  lwl        $t3, 0xB($t0)
    /* 38A78 8004A268 08000B99 */  lwr        $t3, 0x8($t0)
    /* 38A7C 8004A26C 1B03A9AB */  swl        $t1, 0x31B($sp)
    /* 38A80 8004A270 1803A9BB */  swr        $t1, 0x318($sp)
    /* 38A84 8004A274 1F03AAAB */  swl        $t2, 0x31F($sp)
    /* 38A88 8004A278 1C03AABB */  swr        $t2, 0x31C($sp)
    /* 38A8C 8004A27C 2303ABAB */  swl        $t3, 0x323($sp)
    /* 38A90 8004A280 2003ABBB */  swr        $t3, 0x320($sp)
    /* 38A94 8004A284 0F000989 */  lwl        $t1, 0xF($t0)
    /* 38A98 8004A288 0C000999 */  lwr        $t1, 0xC($t0)
    /* 38A9C 8004A28C 10000A81 */  lb         $t2, 0x10($t0)
    /* 38AA0 8004A290 11000B81 */  lb         $t3, 0x11($t0)
    /* 38AA4 8004A294 2703A9AB */  swl        $t1, 0x327($sp)
    /* 38AA8 8004A298 2403A9BB */  swr        $t1, 0x324($sp)
    /* 38AAC 8004A29C 2803AAA3 */  sb         $t2, 0x328($sp)
    /* 38AB0 8004A2A0 2903ABA3 */  sb         $t3, 0x329($sp)
    /* 38AB4 8004A2A4 56D8020C */  jal        memset
    /* 38AB8 8004A2A8 0E000624 */   addiu     $a2, $zero, 0xE
    /* 38ABC 8004A2AC 2000A327 */  addiu      $v1, $sp, 0x20
    /* 38AC0 8004A2B0 5000E28E */  lw         $v0, 0x50($s7)
    /* 38AC4 8004A2B4 3003A427 */  addiu      $a0, $sp, 0x330
    /* 38AC8 8004A2B8 3803A2AF */  sw         $v0, 0x338($sp)
  .L8004A2BC:
    /* 38ACC 8004A2BC 0000098E */  lw         $t1, 0x0($s0)
    /* 38AD0 8004A2C0 04000A8E */  lw         $t2, 0x4($s0)
    /* 38AD4 8004A2C4 08000B8E */  lw         $t3, 0x8($s0)
    /* 38AD8 8004A2C8 0C00088E */  lw         $t0, 0xC($s0)
    /* 38ADC 8004A2CC 000069AC */  sw         $t1, 0x0($v1)
    /* 38AE0 8004A2D0 04006AAC */  sw         $t2, 0x4($v1)
    /* 38AE4 8004A2D4 08006BAC */  sw         $t3, 0x8($v1)
    /* 38AE8 8004A2D8 0C0068AC */  sw         $t0, 0xC($v1)
    /* 38AEC 8004A2DC 10001026 */  addiu      $s0, $s0, 0x10
    /* 38AF0 8004A2E0 F6FF0416 */  bne        $s0, $a0, .L8004A2BC
    /* 38AF4 8004A2E4 10006324 */   addiu     $v1, $v1, 0x10
    /* 38AF8 8004A2E8 0000098E */  lw         $t1, 0x0($s0)
    /* 38AFC 8004A2EC 04000A8E */  lw         $t2, 0x4($s0)
    /* 38B00 8004A2F0 08000B8E */  lw         $t3, 0x8($s0)
    /* 38B04 8004A2F4 000069AC */  sw         $t1, 0x0($v1)
    /* 38B08 8004A2F8 04006AAC */  sw         $t2, 0x4($v1)
    /* 38B0C 8004A2FC 0800C013 */  beqz       $fp, .L8004A320
    /* 38B10 8004A300 08006BAC */   sw        $t3, 0x8($v1)
    /* 38B14 8004A304 3400C28F */  lw         $v0, 0x34($fp)
    /* 38B18 8004A308 03000524 */  addiu      $a1, $zero, 0x3
    /* 38B1C 8004A30C 08004484 */  lh         $a0, 0x8($v0)
    /* 38B20 8004A310 0C00438C */  lw         $v1, 0xC($v0)
    /* 38B24 8004A314 00000000 */  nop
    /* 38B28 8004A318 09F86000 */  jalr       $v1
    /* 38B2C 8004A31C 2120C403 */   addu      $a0, $fp, $a0
  .L8004A320:
    /* 38B30 8004A320 0800C012 */  beqz       $s6, .L8004A344
    /* 38B34 8004A324 03000524 */   addiu     $a1, $zero, 0x3
    /* 38B38 8004A328 3400C28E */  lw         $v0, 0x34($s6)
    /* 38B3C 8004A32C 00000000 */  nop
    /* 38B40 8004A330 08004484 */  lh         $a0, 0x8($v0)
    /* 38B44 8004A334 0C00438C */  lw         $v1, 0xC($v0)
    /* 38B48 8004A338 00000000 */  nop
    /* 38B4C 8004A33C 09F86000 */  jalr       $v1
    /* 38B50 8004A340 2120C402 */   addu      $a0, $s6, $a0
  .L8004A344:
    /* 38B54 8004A344 4803A98F */  lw         $t1, 0x348($sp)
    /* 38B58 8004A348 00000000 */  nop
    /* 38B5C 8004A34C 08002011 */  beqz       $t1, .L8004A370
    /* 38B60 8004A350 03000524 */   addiu     $a1, $zero, 0x3
    /* 38B64 8004A354 3400828E */  lw         $v0, 0x34($s4)
    /* 38B68 8004A358 00000000 */  nop
    /* 38B6C 8004A35C 08004484 */  lh         $a0, 0x8($v0)
    /* 38B70 8004A360 0C00438C */  lw         $v1, 0xC($v0)
    /* 38B74 8004A364 00000000 */  nop
    /* 38B78 8004A368 09F86000 */  jalr       $v1
    /* 38B7C 8004A36C 21208402 */   addu      $a0, $s4, $a0
  .L8004A370:
    /* 38B80 8004A370 4C03AA8F */  lw         $t2, 0x34C($sp)
    /* 38B84 8004A374 00000000 */  nop
    /* 38B88 8004A378 08004011 */  beqz       $t2, .L8004A39C
    /* 38B8C 8004A37C 03000524 */   addiu     $a1, $zero, 0x3
    /* 38B90 8004A380 3400428D */  lw         $v0, 0x34($t2)
    /* 38B94 8004A384 00000000 */  nop
    /* 38B98 8004A388 08004484 */  lh         $a0, 0x8($v0)
    /* 38B9C 8004A38C 0C00438C */  lw         $v1, 0xC($v0)
    /* 38BA0 8004A390 00000000 */  nop
    /* 38BA4 8004A394 09F86000 */  jalr       $v1
    /* 38BA8 8004A398 21204401 */   addu      $a0, $t2, $a0
  .L8004A39C:
    /* 38BAC 8004A39C 5003AB8F */  lw         $t3, 0x350($sp)
    /* 38BB0 8004A3A0 00000000 */  nop
    /* 38BB4 8004A3A4 08006011 */  beqz       $t3, .L8004A3C8
    /* 38BB8 8004A3A8 03000524 */   addiu     $a1, $zero, 0x3
    /* 38BBC 8004A3AC 5000628D */  lw         $v0, 0x50($t3)
    /* 38BC0 8004A3B0 00000000 */  nop
    /* 38BC4 8004A3B4 08004484 */  lh         $a0, 0x8($v0)
    /* 38BC8 8004A3B8 0C00438C */  lw         $v1, 0xC($v0)
    /* 38BCC 8004A3BC 00000000 */  nop
    /* 38BD0 8004A3C0 09F86000 */  jalr       $v1
    /* 38BD4 8004A3C4 21206401 */   addu      $a0, $t3, $a0
  .L8004A3C8:
    /* 38BD8 8004A3C8 5403A88F */  lw         $t0, 0x354($sp)
    /* 38BDC 8004A3CC 00000000 */  nop
    /* 38BE0 8004A3D0 08000011 */  beqz       $t0, .L8004A3F4
    /* 38BE4 8004A3D4 03000524 */   addiu     $a1, $zero, 0x3
    /* 38BE8 8004A3D8 5000A28E */  lw         $v0, 0x50($s5)
    /* 38BEC 8004A3DC 00000000 */  nop
    /* 38BF0 8004A3E0 08004484 */  lh         $a0, 0x8($v0)
    /* 38BF4 8004A3E4 0C00438C */  lw         $v1, 0xC($v0)
    /* 38BF8 8004A3E8 00000000 */  nop
    /* 38BFC 8004A3EC 09F86000 */  jalr       $v1
    /* 38C00 8004A3F0 2120A402 */   addu      $a0, $s5, $a0
  .L8004A3F4:
    /* 38C04 8004A3F4 5803A98F */  lw         $t1, 0x358($sp)
    /* 38C08 8004A3F8 00000000 */  nop
    /* 38C0C 8004A3FC 08002011 */  beqz       $t1, .L8004A420
    /* 38C10 8004A400 03000524 */   addiu     $a1, $zero, 0x3
    /* 38C14 8004A404 5000228D */  lw         $v0, 0x50($t1)
    /* 38C18 8004A408 00000000 */  nop
    /* 38C1C 8004A40C 08004484 */  lh         $a0, 0x8($v0)
    /* 38C20 8004A410 0C00438C */  lw         $v1, 0xC($v0)
    /* 38C24 8004A414 00000000 */  nop
    /* 38C28 8004A418 09F86000 */  jalr       $v1
    /* 38C2C 8004A41C 21202401 */   addu      $a0, $t1, $a0
  .L8004A420:
    /* 38C30 8004A420 5C03AA8F */  lw         $t2, 0x35C($sp)
    /* 38C34 8004A424 00000000 */  nop
    /* 38C38 8004A428 08004011 */  beqz       $t2, .L8004A44C
    /* 38C3C 8004A42C 03000524 */   addiu     $a1, $zero, 0x3
    /* 38C40 8004A430 5000428D */  lw         $v0, 0x50($t2)
    /* 38C44 8004A434 00000000 */  nop
    /* 38C48 8004A438 08004484 */  lh         $a0, 0x8($v0)
    /* 38C4C 8004A43C 0C00438C */  lw         $v1, 0xC($v0)
    /* 38C50 8004A440 00000000 */  nop
    /* 38C54 8004A444 09F86000 */  jalr       $v1
    /* 38C58 8004A448 21204401 */   addu      $a0, $t2, $a0
  .L8004A44C:
    /* 38C5C 8004A44C 6003AB8F */  lw         $t3, 0x360($sp)
    /* 38C60 8004A450 00000000 */  nop
    /* 38C64 8004A454 08006011 */  beqz       $t3, .L8004A478
    /* 38C68 8004A458 03000524 */   addiu     $a1, $zero, 0x3
    /* 38C6C 8004A45C 5000628E */  lw         $v0, 0x50($s3)
    /* 38C70 8004A460 00000000 */  nop
    /* 38C74 8004A464 08004484 */  lh         $a0, 0x8($v0)
    /* 38C78 8004A468 0C00438C */  lw         $v1, 0xC($v0)
    /* 38C7C 8004A46C 00000000 */  nop
    /* 38C80 8004A470 09F86000 */  jalr       $v1
    /* 38C84 8004A474 21206402 */   addu      $a0, $s3, $a0
  .L8004A478:
    /* 38C88 8004A478 6403A88F */  lw         $t0, 0x364($sp)
    /* 38C8C 8004A47C 00000000 */  nop
    /* 38C90 8004A480 08000011 */  beqz       $t0, .L8004A4A4
    /* 38C94 8004A484 03000524 */   addiu     $a1, $zero, 0x3
    /* 38C98 8004A488 0800428E */  lw         $v0, 0x8($s2)
    /* 38C9C 8004A48C 00000000 */  nop
    /* 38CA0 8004A490 08004484 */  lh         $a0, 0x8($v0)
    /* 38CA4 8004A494 0C00438C */  lw         $v1, 0xC($v0)
    /* 38CA8 8004A498 00000000 */  nop
    /* 38CAC 8004A49C 09F86000 */  jalr       $v1
    /* 38CB0 8004A4A0 21204402 */   addu      $a0, $s2, $a0
  .L8004A4A4:
    /* 38CB4 8004A4A4 0800E012 */  beqz       $s7, .L8004A4C8
    /* 38CB8 8004A4A8 03000524 */   addiu     $a1, $zero, 0x3
    /* 38CBC 8004A4AC 5000E28E */  lw         $v0, 0x50($s7)
    /* 38CC0 8004A4B0 00000000 */  nop
    /* 38CC4 8004A4B4 08004484 */  lh         $a0, 0x8($v0)
    /* 38CC8 8004A4B8 0C00438C */  lw         $v1, 0xC($v0)
    /* 38CCC 8004A4BC 00000000 */  nop
    /* 38CD0 8004A4C0 09F86000 */  jalr       $v1
    /* 38CD4 8004A4C4 2120E402 */   addu      $a0, $s7, $a0
  .L8004A4C8:
    /* 38CD8 8004A4C8 74002226 */  addiu      $v0, $s1, 0x74
    /* 38CDC 8004A4CC 78002326 */  addiu      $v1, $s1, 0x78
    /* 38CE0 8004A4D0 B001A2AF */  sw         $v0, 0x1B0($sp)
    /* 38CE4 8004A4D4 70002226 */  addiu      $v0, $s1, 0x70
    /* 38CE8 8004A4D8 B401A3AF */  sw         $v1, 0x1B4($sp)
    /* 38CEC 8004A4DC 7C002326 */  addiu      $v1, $s1, 0x7C
    /* 38CF0 8004A4E0 B801A2AF */  sw         $v0, 0x1B8($sp)
    /* 38CF4 8004A4E4 80002226 */  addiu      $v0, $s1, 0x80
    /* 38CF8 8004A4E8 BC01A3AF */  sw         $v1, 0x1BC($sp)
    /* 38CFC 8004A4EC 6C0C2326 */  addiu      $v1, $s1, 0xC6C
    /* 38D00 8004A4F0 C001A2AF */  sw         $v0, 0x1C0($sp)
    /* 38D04 8004A4F4 700C2226 */  addiu      $v0, $s1, 0xC70
    /* 38D08 8004A4F8 C401A3AF */  sw         $v1, 0x1C4($sp)
    /* 38D0C 8004A4FC 6C002326 */  addiu      $v1, $s1, 0x6C
    /* 38D10 8004A500 C801A2AF */  sw         $v0, 0x1C8($sp)
    /* 38D14 8004A504 E0032226 */  addiu      $v0, $s1, 0x3E0
    /* 38D18 8004A508 CC01A3AF */  sw         $v1, 0x1CC($sp)
    /* 38D1C 8004A50C E4032326 */  addiu      $v1, $s1, 0x3E4
    /* 38D20 8004A510 D001A2AF */  sw         $v0, 0x1D0($sp)
    /* 38D24 8004A514 E8032226 */  addiu      $v0, $s1, 0x3E8
    /* 38D28 8004A518 D401A3AF */  sw         $v1, 0x1D4($sp)
    /* 38D2C 8004A51C 0C80033C */  lui        $v1, %hi(D_800C5E0C)
    /* 38D30 8004A520 0C5E6324 */  addiu      $v1, $v1, %lo(D_800C5E0C)
    /* 38D34 8004A524 D801A2AF */  sw         $v0, 0x1D8($sp)
    /* 38D38 8004A528 0C80023C */  lui        $v0, %hi(gSkidMarks)
    /* 38D3C 8004A52C 105E4224 */  addiu      $v0, $v0, %lo(gSkidMarks)
    /* 38D40 8004A530 DC01A3AF */  sw         $v1, 0x1DC($sp)
    /* 38D44 8004A534 0C80033C */  lui        $v1, %hi(gSceneSounds)
    /* 38D48 8004A538 287F6324 */  addiu      $v1, $v1, %lo(gSceneSounds)
    /* 38D4C 8004A53C E001A2AF */  sw         $v0, 0x1E0($sp)
    /* 38D50 8004A540 0D80023C */  lui        $v0, %hi(D_800C9F30)
    /* 38D54 8004A544 309F4224 */  addiu      $v0, $v0, %lo(D_800C9F30)
    /* 38D58 8004A548 E401A3AF */  sw         $v1, 0x1E4($sp)
    /* 38D5C 8004A54C 78032326 */  addiu      $v1, $s1, 0x378
    /* 38D60 8004A550 E801A2AF */  sw         $v0, 0x1E8($sp)
    /* 38D64 8004A554 58042226 */  addiu      $v0, $s1, 0x458
    /* 38D68 8004A558 EC01A3AF */  sw         $v1, 0x1EC($sp)
    /* 38D6C 8004A55C 5C042326 */  addiu      $v1, $s1, 0x45C
    /* 38D70 8004A560 F001A2AF */  sw         $v0, 0x1F0($sp)
    /* 38D74 8004A564 84002226 */  addiu      $v0, $s1, 0x84
    /* 38D78 8004A568 F401A3AF */  sw         $v1, 0x1F4($sp)
    /* 38D7C 8004A56C 0D80033C */  lui        $v1, %hi(gRacePanel)
    /* 38D80 8004A570 F4896324 */  addiu      $v1, $v1, %lo(gRacePanel)
    /* 38D84 8004A574 F801A2AF */  sw         $v0, 0x1F8($sp)
    /* 38D88 8004A578 0D80023C */  lui        $v0, %hi(D_800C89F8)
    /* 38D8C 8004A57C F8894224 */  addiu      $v0, $v0, %lo(D_800C89F8)
    /* 38D90 8004A580 FC01A3AF */  sw         $v1, 0x1FC($sp)
    /* 38D94 8004A584 0D80033C */  lui        $v1, %hi(D_800CBDB8)
    /* 38D98 8004A588 B8BD6324 */  addiu      $v1, $v1, %lo(D_800CBDB8)
    /* 38D9C 8004A58C 0002A2AF */  sw         $v0, 0x200($sp)
    /* 38DA0 8004A590 0D80023C */  lui        $v0, %hi(D_800CBD50)
    /* 38DA4 8004A594 50BD4224 */  addiu      $v0, $v0, %lo(D_800CBD50)
    /* 38DA8 8004A598 0402A3AF */  sw         $v1, 0x204($sp)
    /* 38DAC 8004A59C 0D80033C */  lui        $v1, %hi(D_800C89FC)
    /* 38DB0 8004A5A0 FC896324 */  addiu      $v1, $v1, %lo(D_800C89FC)
    /* 38DB4 8004A5A4 0802A2AF */  sw         $v0, 0x208($sp)
    /* 38DB8 8004A5A8 0D80023C */  lui        $v0, %hi(D_800C8A00)
    /* 38DBC 8004A5AC 008A4224 */  addiu      $v0, $v0, %lo(D_800C8A00)
    /* 38DC0 8004A5B0 0C02A3AF */  sw         $v1, 0x20C($sp)
    /* 38DC4 8004A5B4 640C2326 */  addiu      $v1, $s1, 0xC64
    /* 38DC8 8004A5B8 1002A2AF */  sw         $v0, 0x210($sp)
    /* 38DCC 8004A5BC 98042226 */  addiu      $v0, $s1, 0x498
    /* 38DD0 8004A5C0 1402A3AF */  sw         $v1, 0x214($sp)
    /* 38DD4 8004A5C4 600C2326 */  addiu      $v1, $s1, 0xC60
    /* 38DD8 8004A5C8 1802A2AF */  sw         $v0, 0x218($sp)
    /* 38DDC 8004A5CC EC032226 */  addiu      $v0, $s1, 0x3EC
    /* 38DE0 8004A5D0 1C02A3AF */  sw         $v1, 0x21C($sp)
    /* 38DE4 8004A5D4 7C032326 */  addiu      $v1, $s1, 0x37C
    /* 38DE8 8004A5D8 2002A2AF */  sw         $v0, 0x220($sp)
    /* 38DEC 8004A5DC F4032226 */  addiu      $v0, $s1, 0x3F4
    /* 38DF0 8004A5E0 2402A3AF */  sw         $v1, 0x224($sp)
    /* 38DF4 8004A5E4 90032326 */  addiu      $v1, $s1, 0x390
    /* 38DF8 8004A5E8 2802A2AF */  sw         $v0, 0x228($sp)
    /* 38DFC 8004A5EC 88032226 */  addiu      $v0, $s1, 0x388
    /* 38E00 8004A5F0 2C02A3AF */  sw         $v1, 0x22C($sp)
    /* 38E04 8004A5F4 8C032326 */  addiu      $v1, $s1, 0x38C
    /* 38E08 8004A5F8 3002A2AF */  sw         $v0, 0x230($sp)
    /* 38E0C 8004A5FC 98032226 */  addiu      $v0, $s1, 0x398
    /* 38E10 8004A600 3402A3AF */  sw         $v1, 0x234($sp)
    /* 38E14 8004A604 60042326 */  addiu      $v1, $s1, 0x460
    /* 38E18 8004A608 3802A2AF */  sw         $v0, 0x238($sp)
    /* 38E1C 8004A60C 64042226 */  addiu      $v0, $s1, 0x464
    /* 38E20 8004A610 3C02A3AF */  sw         $v1, 0x23C($sp)
    /* 38E24 8004A614 94042326 */  addiu      $v1, $s1, 0x494
    /* 38E28 8004A618 4002A2AF */  sw         $v0, 0x240($sp)
    /* 38E2C 8004A61C 84042226 */  addiu      $v0, $s1, 0x484
    /* 38E30 8004A620 8002B027 */  addiu      $s0, $sp, 0x280
    /* 38E34 8004A624 21200002 */  addu       $a0, $s0, $zero
    /* 38E38 8004A628 21280000 */  addu       $a1, $zero, $zero
    /* 38E3C 8004A62C 08000624 */  addiu      $a2, $zero, 0x8
    /* 38E40 8004A630 4403A98F */  lw         $t1, 0x344($sp)
    /* 38E44 8004A634 B001B227 */  addiu      $s2, $sp, 0x1B0
    /* 38E48 8004A638 4402A3AF */  sw         $v1, 0x244($sp)
    /* 38E4C 8004A63C 4802A2AF */  sw         $v0, 0x248($sp)
    /* 38E50 8004A640 78002325 */  addiu      $v1, $t1, 0x78
    /* 38E54 8004A644 7C002225 */  addiu      $v0, $t1, 0x7C
    /* 38E58 8004A648 4C02A3AF */  sw         $v1, 0x24C($sp)
    /* 38E5C 8004A64C A0002325 */  addiu      $v1, $t1, 0xA0
    /* 38E60 8004A650 5002A2AF */  sw         $v0, 0x250($sp)
    /* 38E64 8004A654 70002225 */  addiu      $v0, $t1, 0x70
    /* 38E68 8004A658 5402A3AF */  sw         $v1, 0x254($sp)
    /* 38E6C 8004A65C 44012325 */  addiu      $v1, $t1, 0x144
    /* 38E70 8004A660 5802A2AF */  sw         $v0, 0x258($sp)
    /* 38E74 8004A664 B0002226 */  addiu      $v0, $s1, 0xB0
    /* 38E78 8004A668 5C02A3AF */  sw         $v1, 0x25C($sp)
    /* 38E7C 8004A66C B4002326 */  addiu      $v1, $s1, 0xB4
    /* 38E80 8004A670 6002A2AF */  sw         $v0, 0x260($sp)
    /* 38E84 8004A674 FC022226 */  addiu      $v0, $s1, 0x2FC
    /* 38E88 8004A678 6402A3AF */  sw         $v1, 0x264($sp)
    /* 38E8C 8004A67C 0C80033C */  lui        $v1, %hi(D_800C5F28)
    /* 38E90 8004A680 285F6324 */  addiu      $v1, $v1, %lo(D_800C5F28)
    /* 38E94 8004A684 6802A2AF */  sw         $v0, 0x268($sp)
    /* 38E98 8004A688 0D80023C */  lui        $v0, %hi(D_800CAB68)
    /* 38E9C 8004A68C 68AB4224 */  addiu      $v0, $v0, %lo(D_800CAB68)
    /* 38EA0 8004A690 6C02A3AF */  sw         $v1, 0x26C($sp)
    /* 38EA4 8004A694 B8032326 */  addiu      $v1, $s1, 0x3B8
    /* 38EA8 8004A698 7002A2AF */  sw         $v0, 0x270($sp)
    /* 38EAC 8004A69C AC002226 */  addiu      $v0, $s1, 0xAC
    /* 38EB0 8004A6A0 7402A3AF */  sw         $v1, 0x274($sp)
    /* 38EB4 8004A6A4 56D8020C */  jal        memset
    /* 38EB8 8004A6A8 7802A2AF */   sw        $v0, 0x278($sp)
    /* 38EBC 8004A6AC 7C042326 */  addiu      $v1, $s1, 0x47C
    /* 38EC0 8004A6B0 0D80023C */  lui        $v0, %hi(gTimerNow)
    /* 38EC4 8004A6B4 2461428C */  lw         $v0, %lo(gTimerNow)($v0)
    /* 38EC8 8004A6B8 80042426 */  addiu      $a0, $s1, 0x480
    /* 38ECC 8004A6BC 8002A3AF */  sw         $v1, 0x280($sp)
    /* 38ED0 8004A6C0 0040033C */  lui        $v1, (0x40000000 >> 16)
    /* 38ED4 8004A6C4 24104300 */  and        $v0, $v0, $v1
    /* 38ED8 8004A6C8 0B004014 */  bnez       $v0, .L8004A6F8
    /* 38EDC 8004A6CC 8402A4AF */   sw        $a0, 0x284($sp)
    /* 38EE0 8004A6D0 8802A427 */  addiu      $a0, $sp, 0x288
    /* 38EE4 8004A6D4 21280000 */  addu       $a1, $zero, $zero
    /* 38EE8 8004A6D8 21300000 */  addu       $a2, $zero, $zero
    /* 38EEC 8004A6DC 21380000 */  addu       $a3, $zero, $zero
    /* 38EF0 8004A6E0 00020324 */  addiu      $v1, $zero, 0x200
    /* 38EF4 8004A6E4 8802A0A7 */  sh         $zero, 0x288($sp)
    /* 38EF8 8004A6E8 8A02A0A7 */  sh         $zero, 0x28A($sp)
    /* 38EFC 8004A6EC 8C02A3A7 */  sh         $v1, 0x28C($sp)
    /* 38F00 8004A6F0 08B0020C */  jal        ClearImage
    /* 38F04 8004A6F4 8E02A3A7 */   sh        $v1, 0x28E($sp)
  .L8004A6F8:
    /* 38F08 8004A6F8 0D80043C */  lui        $a0, %hi(D_800CB1C0)
    /* 38F0C 8004A6FC C0B18424 */  addiu      $a0, $a0, %lo(D_800CB1C0)
    /* 38F10 8004A700 21284002 */  addu       $a1, $s2, $zero
    /* 38F14 8004A704 33000624 */  addiu      $a2, $zero, 0x33
    /* 38F18 8004A708 2000A727 */  addiu      $a3, $sp, 0x20
    /* 38F1C 8004A70C 0B000224 */  addiu      $v0, $zero, 0xB
    /* 38F20 8004A710 01000324 */  addiu      $v1, $zero, 0x1
    /* 38F24 8004A714 1000A2AF */  sw         $v0, 0x10($sp)
    /* 38F28 8004A718 1400B0AF */  sw         $s0, 0x14($sp)
    /* 38F2C 8004A71C 4C95020C */  jal        SdfLoad
    /* 38F30 8004A720 1800A3AF */   sw        $v1, 0x18($sp)
    /* 38F34 8004A724 9003AA8F */  lw         $t2, 0x390($sp)
    /* 38F38 8004A728 03004010 */  beqz       $v0, .L8004A738
    /* 38F3C 8004A72C 000042AD */   sw        $v0, 0x0($t2)
    /* 38F40 8004A730 01000B24 */  addiu      $t3, $zero, 0x1
    /* 38F44 8004A734 4003ABAF */  sw         $t3, 0x340($sp)
  .L8004A738:
    /* 38F48 8004A738 D586020C */  jal        func_800A1B54
    /* 38F4C 8004A73C 00000000 */   nop
    /* 38F50 8004A740 4003A28F */  lw         $v0, 0x340($sp)
    /* 38F54 8004A744 8C03BF8F */  lw         $ra, 0x38C($sp)
    /* 38F58 8004A748 8803BE8F */  lw         $fp, 0x388($sp)
    /* 38F5C 8004A74C 8403B78F */  lw         $s7, 0x384($sp)
    /* 38F60 8004A750 8003B68F */  lw         $s6, 0x380($sp)
    /* 38F64 8004A754 7C03B58F */  lw         $s5, 0x37C($sp)
    /* 38F68 8004A758 7803B48F */  lw         $s4, 0x378($sp)
    /* 38F6C 8004A75C 7403B38F */  lw         $s3, 0x374($sp)
    /* 38F70 8004A760 7003B28F */  lw         $s2, 0x370($sp)
    /* 38F74 8004A764 6C03B18F */  lw         $s1, 0x36C($sp)
    /* 38F78 8004A768 6803B08F */  lw         $s0, 0x368($sp)
    /* 38F7C 8004A76C 0800E003 */  jr         $ra
    /* 38F80 8004A770 9003BD27 */   addiu     $sp, $sp, 0x390
endlabel func_80049C14
