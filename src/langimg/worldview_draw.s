/* The world views' strip drawers (hand-written; docs/source_files.md: in the
 * views' file, between chunk_60b's and chunk_61's objects here).
 *
 * WorldView::DrawGT3, DrawGT4, DrawFT3 and DrawFT4 (WorldPiece *p; GCC 2's
 * names, DrawGT3__9WorldViewP10WorldPiece, ...: this in $a0, p in $a1) draw
 * a strip's list of faces, p the first,
 * through the GTE, from the vertices WorldView::Project left in the scratchpad
 * (8 bytes each: the screen position, then the depth). A face's node:
 *
 *   0x0   its texture's UVs, a halfword each 4 bytes (a quad's last two in
 *         one word at 0x8)
 *   0x4   the next node (0: the last)
 *   0x8   flags: 0-3 the shade the UVs were last set for, 0x10 drawn from
 *         both sides, 0x20 shaded by depth; 16-31 added to the depth
 *   0xC   its vertices' indices, a byte each
 *   0x10  its packet (POLY_GT3, POLY_GT4, POLY_FT3 or POLY_FT4)
 *
 * Each face facing away (unless drawn from both sides) is skipped; the rest
 * get their screen positions and go in the ordering table (gOt) at their
 * average depth plus their bias, at most its last entry. A shaded face whose
 * shade (the depth / 512) changed gets its UVs again, each byte's high
 * nibble shifted down by the shade (the texture's darker copies). */

.include "macro.inc"

.set noat
.set noreorder

.set SCRATCHPAD, 0x1F800000

.section .text, "ax"

glabel DrawGT3__9WorldViewP10WorldPiece
    addu    $t2, $a1, $zero
    lui     $t5, SCRATCHPAD >> 16
    ori     $t7, $zero, 0xF0F0
    lui     $v0, %hi(gOtBuffer)
    lw      $v0, %lo(gOtBuffer)($v0)
    lui     $v1, %hi(gOt)
    lw      $v1, %lo(gOt)($v1)
    lw      $a0, 0x4($v0)
    addiu   $t6, $v1, 0x4
    addiu   $t4, $a0, -0x2
.Lgt3_face:
    lw      $v0, 0xC($t2)
    nop
    sll     $a0, $v0, 3
    andi    $a0, $a0, 0x3FC
    addu    $a0, $t5, $a0
    srl     $v1, $v0, 5
    andi    $v1, $v1, 0x3FC
    addu    $v1, $t5, $v1
    srl     $v0, $v0, 13
    andi    $v0, $v0, 0x3FC
    addu    $v0, $t5, $v0
    lwc2    $17, 0x4($a0)
    lwc2    $18, 0x4($v1)
    lwc2    $19, 0x4($v0)
    lw      $a0, 0x0($a0)
    lw      $v1, 0x0($v1)
    avsz3
    lw      $a2, 0x0($v0)
    mtc2    $a0, $12
    mtc2    $v1, $13
    mtc2    $a2, $14
    lw      $t3, 0x4($t2)
    mfc2    $a3, $7
    nclip
    lw      $t1, 0x8($t2)
    nop
    andi    $v0, $t1, 0x10
    bnez    $v0, .Lgt3_draw
     sra    $v0, $t1, 16
    mfc2    $v0, $24
    nop
    bltz    $v0, .Lgt3_next
     sra    $v0, $t1, 16
.Lgt3_draw:
    addu    $a1, $a3, $v0
    addiu   $t0, $t2, 0x10
    slt     $v0, $t4, $a1
    sw      $a0, 0x8($t0)
    sw      $v1, 0x14($t0)
    beqz    $v0, .Lgt3_link
     sw     $a2, 0x20($t0)
    addu    $a1, $t4, $zero
.Lgt3_link:
    sll     $v0, $a1, 2
    addu    $v0, $t6, $v0
    lwl     $a1, 0x2($v0)
    sll     $a0, $t0, 8
    swl     $a1, 0x2($t0)
    swl     $a0, 0x2($v0)
    andi    $v1, $t1, 0x20
    beqz    $v1, .Lgt3_next
     sra    $a3, $a3, 9
    andi    $v0, $t1, 0xF
    beq     $v0, $a3, .Lgt3_next
     nop
    addi    $a2, $zero, -0x10
    and     $v0, $t1, $a2
    or      $t1, $v0, $a3
    srav    $a0, $t7, $a3
    lw      $v1, 0x0($t2)
    ori     $a2, $a0, 0xF0F
    lhu     $v0, 0x0($v1)
    lhu     $a1, 0x4($v1)
    lhu     $a0, 0x8($v1)
    srlv    $v0, $v0, $a3
    srlv    $a1, $a1, $a3
    srlv    $a0, $a0, $a3
    and     $v0, $v0, $a2
    and     $a1, $a1, $a2
    and     $a0, $a0, $a2
    sh      $v0, 0xC($t0)
    sh      $a1, 0x18($t0)
    sh      $a0, 0x24($t0)
    sw      $t1, 0x8($t2)
.Lgt3_next:
    addu    $t2, $t3, $zero
    bnez    $t2, .Lgt3_face
     nop
    jr      $ra
     nop
endlabel DrawGT3__9WorldViewP10WorldPiece

glabel DrawGT4__9WorldViewP10WorldPiece
    addu    $t3, $a1, $zero
    lui     $t5, SCRATCHPAD >> 16
    ori     $t8, $zero, 0xF0F0
    lui     $v0, %hi(gOtBuffer)
    lw      $v0, %lo(gOtBuffer)($v0)
    lui     $v1, %hi(gOt)
    lw      $v1, %lo(gOt)($v1)
    lw      $a0, 0x4($v0)
    addiu   $t7, $v1, 0x4
    addiu   $t6, $a0, -0x2
.Lgt4_face:
    lw      $v0, 0xC($t3)
    nop
    sll     $a1, $v0, 3
    andi    $a1, $a1, 0x3FC
    addu    $a1, $t5, $a1
    srl     $a0, $v0, 5
    andi    $a0, $a0, 0x3FC
    addu    $a0, $t5, $a0
    srl     $v1, $v0, 13
    andi    $v1, $v1, 0x3FC
    addu    $v1, $t5, $v1
    srl     $v0, $v0, 21
    andi    $v0, $v0, 0x3FC
    addu    $v0, $t5, $v0
    lwc2    $16, 0x4($a1)
    lwc2    $17, 0x4($a0)
    lwc2    $18, 0x4($v1)
    lwc2    $19, 0x4($v0)
    lw      $a1, 0x0($a1)
    lw      $a0, 0x0($a0)
    avsz4
    lw      $v1, 0x0($v1)
    lw      $a3, 0x0($v0)
    mtc2    $a1, $12
    mtc2    $a0, $13
    mtc2    $a3, $14
    mfc2    $t0, $7
    nop
    nclip
    addiu   $t1, $t3, 0x10
    lw      $t2, 0x8($t3)
    mfc2    $v0, $24
    mtc2    $v1, $12
    nop
    nop
    nclip
    lw      $t4, 0x4($t3)
    bgez    $v0, .Lgt4_draw
     sra    $v0, $t2, 16
    andi    $v0, $t2, 0x10
    bnez    $v0, .Lgt4_draw
     sra    $v0, $t2, 16
    mfc2    $v0, $24
    nop
    bgtz    $v0, .Lgt4_next
     sra    $v0, $t2, 16
.Lgt4_draw:
    addu    $a2, $t0, $v0
    slt     $v0, $t6, $a2
    sw      $a1, 0x8($t1)
    sw      $a0, 0x14($t1)
    sw      $v1, 0x2C($t1)
    beqz    $v0, .Lgt4_link
     sw     $a3, 0x20($t1)
    addu    $a2, $t6, $zero
.Lgt4_link:
    sll     $v0, $a2, 2
    addu    $v0, $t7, $v0
    lwl     $a1, 0x2($v0)
    sll     $a0, $t1, 8
    swl     $a1, 0x2($t1)
    swl     $a0, 0x2($v0)
    andi    $v1, $t2, 0x20
    beqz    $v1, .Lgt4_next
     sra    $a3, $t0, 9
    andi    $v0, $t2, 0xF
    beq     $v0, $a3, .Lgt4_next
     nop
    addi    $t0, $zero, -0x10
    and     $v0, $t2, $t0
    or      $t2, $v0, $a3
    srav    $a0, $t8, $a3
    lw      $v1, 0x0($t3)
    ori     $t0, $a0, 0xF0F
    lhu     $a1, 0x0($v1)
    lhu     $a2, 0x4($v1)
    lw      $a0, 0x8($v1)
    srlv    $a1, $a1, $a3
    srlv    $a2, $a2, $a3
    srlv    $a0, $a0, $a3
    and     $a1, $a1, $t0
    and     $a2, $a2, $t0
    srl     $v0, $a0, 16
    and     $a3, $v0, $t0
    and     $a0, $a0, $t0
    sh      $a1, 0xC($t1)
    sh      $a2, 0x18($t1)
    sh      $a3, 0x24($t1)
    sh      $a0, 0x30($t1)
    sw      $t2, 0x8($t3)
.Lgt4_next:
    addu    $t3, $t4, $zero
    bnez    $t3, .Lgt4_face
     nop
    jr      $ra
     nop
endlabel DrawGT4__9WorldViewP10WorldPiece

glabel DrawFT3__9WorldViewP10WorldPiece
    addu    $t2, $a1, $zero
    lui     $t5, SCRATCHPAD >> 16
    ori     $t7, $zero, 0xF0F0
    lui     $v0, %hi(gOtBuffer)
    lw      $v0, %lo(gOtBuffer)($v0)
    lui     $v1, %hi(gOt)
    lw      $v1, %lo(gOt)($v1)
    lw      $a0, 0x4($v0)
    addiu   $t6, $v1, 0x4
    addiu   $t4, $a0, -0x2
.Lft3_face:
    lw      $v0, 0xC($t2)
    nop
    sll     $a0, $v0, 3
    andi    $a0, $a0, 0x3FC
    addu    $a0, $t5, $a0
    srl     $v1, $v0, 5
    andi    $v1, $v1, 0x3FC
    addu    $v1, $t5, $v1
    srl     $v0, $v0, 13
    andi    $v0, $v0, 0x3FC
    addu    $v0, $t5, $v0
    lwc2    $17, 0x4($a0)
    lwc2    $18, 0x4($v1)
    lwc2    $19, 0x4($v0)
    lw      $a0, 0x0($a0)
    lw      $v1, 0x0($v1)
    avsz3
    lw      $a2, 0x0($v0)
    mtc2    $a0, $12
    mtc2    $v1, $13
    mtc2    $a2, $14
    lw      $t3, 0x4($t2)
    mfc2    $a3, $7
    nclip
    lw      $t1, 0x8($t2)
    nop
    andi    $v0, $t1, 0x10
    bnez    $v0, .Lft3_draw
     sra    $v0, $t1, 16
    mfc2    $v0, $24
    nop
    bltz    $v0, .Lft3_next
     sra    $v0, $t1, 16
.Lft3_draw:
    addu    $a1, $a3, $v0
    addiu   $t0, $t2, 0x10
    slt     $v0, $t4, $a1
    sw      $a0, 0x8($t0)
    sw      $v1, 0x10($t0)
    beqz    $v0, .Lft3_link
     sw     $a2, 0x18($t0)
    addu    $a1, $t4, $zero
.Lft3_link:
    sll     $v0, $a1, 2
    addu    $v0, $t6, $v0
    lwl     $a1, 0x2($v0)
    sll     $a0, $t0, 8
    swl     $a1, 0x2($t0)
    swl     $a0, 0x2($v0)
    andi    $v1, $t1, 0x20
    beqz    $v1, .Lft3_next
     sra    $a3, $a3, 9
    andi    $v0, $t1, 0xF
    beq     $v0, $a3, .Lft3_next
     nop
    addi    $a2, $zero, -0x10
    and     $v0, $t1, $a2
    or      $t1, $v0, $a3
    srav    $a0, $t7, $a3
    lw      $v1, 0x0($t2)
    ori     $a2, $a0, 0xF0F
    lhu     $v0, 0x0($v1)
    lhu     $a1, 0x4($v1)
    lhu     $a0, 0x8($v1)
    srlv    $v0, $v0, $a3
    srlv    $a1, $a1, $a3
    srlv    $a0, $a0, $a3
    and     $v0, $v0, $a2
    and     $a1, $a1, $a2
    and     $a0, $a0, $a2
    sh      $v0, 0xC($t0)
    sh      $a1, 0x14($t0)
    sh      $a0, 0x1C($t0)
    sw      $t1, 0x8($t2)
.Lft3_next:
    addu    $t2, $t3, $zero
    bnez    $t2, .Lft3_face
     nop
    jr      $ra
     nop
endlabel DrawFT3__9WorldViewP10WorldPiece

glabel DrawFT4__9WorldViewP10WorldPiece
    addu    $t3, $a1, $zero
    lui     $t5, SCRATCHPAD >> 16
    ori     $t8, $zero, 0xF0F0
    lui     $v0, %hi(gOtBuffer)
    lw      $v0, %lo(gOtBuffer)($v0)
    lui     $v1, %hi(gOt)
    lw      $v1, %lo(gOt)($v1)
    lw      $a0, 0x4($v0)
    addiu   $t7, $v1, 0x4
    addiu   $t6, $a0, -0x2
.Lft4_face:
    lw      $v0, 0xC($t3)
    nop
    sll     $a1, $v0, 3
    andi    $a1, $a1, 0x3FC
    addu    $a1, $t5, $a1
    srl     $a0, $v0, 5
    andi    $a0, $a0, 0x3FC
    addu    $a0, $t5, $a0
    srl     $v1, $v0, 13
    andi    $v1, $v1, 0x3FC
    addu    $v1, $t5, $v1
    srl     $v0, $v0, 21
    andi    $v0, $v0, 0x3FC
    addu    $v0, $t5, $v0
    lwc2    $16, 0x4($a1)
    lwc2    $17, 0x4($a0)
    lwc2    $18, 0x4($v1)
    lwc2    $19, 0x4($v0)
    lw      $a1, 0x0($a1)
    lw      $a0, 0x0($a0)
    avsz4
    lw      $v1, 0x0($v1)
    lw      $a3, 0x0($v0)
    mtc2    $a1, $12
    mtc2    $a0, $13
    mtc2    $a3, $14
    mfc2    $t0, $7
    nop
    nclip
    addiu   $t1, $t3, 0x10
    lw      $t2, 0x8($t3)
    mfc2    $a2, $24
    mtc2    $v1, $12
    nop
    nop
    nclip
    lw      $t4, 0x4($t3)
    andi    $v0, $t2, 0x10
    bnez    $v0, .Lft4_draw
     sra    $v0, $t2, 16
    bgez    $a2, .Lft4_depth
     addu   $a2, $t0, $v0
    mfc2    $v0, $24
    nop
    bgtz    $v0, .Lft4_next
     sra    $v0, $t2, 16
.Lft4_draw:
    addu    $a2, $t0, $v0
.Lft4_depth:
    slt     $v0, $t6, $a2
    sw      $a1, 0x8($t1)
    sw      $a0, 0x10($t1)
    sw      $v1, 0x20($t1)
    beqz    $v0, .Lft4_link
     sw     $a3, 0x18($t1)
    addu    $a2, $t6, $zero
.Lft4_link:
    sll     $v0, $a2, 2
    addu    $v0, $t7, $v0
    lwl     $a1, 0x2($v0)
    sll     $a0, $t1, 8
    swl     $a1, 0x2($t1)
    swl     $a0, 0x2($v0)
    andi    $v1, $t2, 0x20
    beqz    $v1, .Lft4_next
     sra    $a3, $t0, 9
    andi    $v0, $t2, 0xF
    beq     $v0, $a3, .Lft4_next
     nop
    addi    $t0, $zero, -0x10
    and     $v0, $t2, $t0
    or      $t2, $v0, $a3
    srav    $a0, $t8, $a3
    lw      $v1, 0x0($t3)
    ori     $t0, $a0, 0xF0F
    lhu     $a1, 0x0($v1)
    lhu     $a2, 0x4($v1)
    lw      $a0, 0x8($v1)
    srlv    $a1, $a1, $a3
    srlv    $a2, $a2, $a3
    srlv    $a0, $a0, $a3
    and     $a1, $a1, $t0
    and     $a2, $a2, $t0
    srl     $v0, $a0, 16
    and     $a3, $v0, $t0
    and     $a0, $a0, $t0
    sh      $a1, 0xC($t1)
    sh      $a2, 0x14($t1)
    sh      $a3, 0x1C($t1)
    sh      $a0, 0x24($t1)
    sw      $t2, 0x8($t3)
.Lft4_next:
    addu    $t3, $t4, $zero
    bnez    $t3, .Lft4_face
     nop
    jr      $ra
     nop
endlabel DrawFT4__9WorldViewP10WorldPiece
