/* ClipPolygonPlane (hand-written; assembled in chunk_65.cpp's place for it,
 * between Backdrop::Matrix and Backdrop::DrawFace, by a top-level asm there).
 *
 * int ClipPolygonPlane(Clip64 *a, Clip64 *b, int n): the polygon of n
 * points a clipped against a plane into b; returns b's count. A point is 20
 * bytes: its view-space position (three words), its colour (a word, at 0xC),
 * its texture's u and v (bytes, at 0x10) and its distance to the plane (a
 * halfword, at 0x12; negative: on the side kept). a[n] is written (a[0]'s
 * copy, closing the polygon). Each point kept is copied; where an edge
 * crosses the plane a point is made on it with the GTE: t = d0 * 4096 /
 * (d0 - d1), rounded to 1/64 (up for a negative d0), the position by INTPL,
 * the colour and the UVs by DPCS towards the edge's other end (given as the
 * far colour). No stack; only the temporaries. */

.set noat
.set noreorder

.section .text, "ax"

    .align 2
glabel ClipPolygonPlane
    addu    $t3, $a0, $zero
    addu    $t2, $a1, $zero
    addu    $t8, $a2, $zero
    addu    $t6, $zero, $zero
    addiu   $t9, $zero, -0x40
    addiu   $t7, $t3, 0x10
    addiu   $t5, $t2, 0x10
    addiu   $t1, $t3, 0x24
    addiu   $t4, $t2, 0xC
    sll     $v0, $t8, 2
    addu    $v0, $v0, $t8
    sll     $v0, $v0, 2
    lw      $v1, 0x0($t3)
    lw      $a0, 0x4($t3)
    lw      $a1, 0x8($t3)
    lw      $a2, 0xC($t3)
    lw      $a3, 0x10($t3)
    addu    $v0, $v0, $t3
    sw      $v1, 0x0($v0)
    sw      $a0, 0x4($v0)
    sw      $a1, 0x8($v0)
    sw      $a2, 0xC($v0)
    sw      $a3, 0x10($v0)
.Lclip_point:
    lh      $a3, -0x12($t1)
    lh      $t0, 0x2($t1)
    bgez    $a3, .Lclip_cross
     xor    $v0, $a3, $t0
    lw      $v0, 0x0($t3)
    lw      $v1, -0x20($t1)
    lw      $a0, -0x1C($t1)
    lw      $a1, -0x18($t1)
    lw      $a2, 0x0($t7)
    addiu   $t6, $t6, 0x1
    sw      $v0, 0x0($t2)
    sw      $v1, -0x8($t4)
    sw      $a0, -0x4($t4)
    sw      $a1, 0x0($t4)
    addiu   $t4, $t4, 0x14
    sw      $a2, 0x0($t5)
    addiu   $t5, $t5, 0x14
    addiu   $t2, $t2, 0x14
    xor     $v0, $a3, $t0
.Lclip_cross:
    bgez    $v0, .Lclip_next
     subu   $t0, $a3, $t0
    sll     $a3, $a3, 12
    div     $zero, $a3, $t0
    lw      $v0, -0x10($t1)
    lw      $v1, -0xC($t1)
    lw      $a0, -0x8($t1)
    lwc2    $9, 0x0($t3)
    lwc2    $10, 0x4($t3)
    lwc2    $11, 0x8($t3)
    ctc2    $v0, $21
    ctc2    $v1, $22
    ctc2    $a0, $23
    mflo    $v0
    bgez    $a3, .Lclip_rounded
     nop
    addiu   $v0, $v0, 0x3F
.Lclip_rounded:
    and     $v0, $v0, $t9
    mtc2    $v0, $8
    lw      $a1, -0x18($t1)
    lw      $v0, -0x4($t1)
    intpl
    srl     $v1, $v0, 4
    andi    $v1, $v1, 0xFF0
    sll     $a0, $v0, 4
    andi    $a0, $a0, 0xFF0
    srl     $v0, $v0, 12
    andi    $v0, $v0, 0xFF0
    swc2    $9, 0x0($t2)
    swc2    $10, 0x4($t2)
    swc2    $11, 0x8($t2)
    mtc2    $a1, $6
    ctc2    $a0, $21
    ctc2    $v1, $22
    ctc2    $v0, $23
    lhu     $v0, 0x0($t1)
    lw      $a0, 0x0($t7)
    dpcs
    srl     $v1, $v0, 4
    sll     $v0, $v0, 4
    andi    $v0, $v0, 0xFF0
    andi    $v1, $v1, 0xFF0
    swc2    $22, 0xC($t2)
    mtc2    $a0, $6
    ctc2    $v0, $21
    ctc2    $v1, $22
    ctc2    $v0, $23
    nop
    addiu   $t6, $t6, 0x1
    dpcs
    swc2    $22, 0x10($t2)
    addiu   $t4, $t4, 0x14
    addiu   $t5, $t5, 0x14
    addiu   $t2, $t2, 0x14
.Lclip_next:
    addiu   $t1, $t1, 0x14
    addiu   $t7, $t7, 0x14
    addiu   $t8, $t8, -0x1
    bnez    $t8, .Lclip_point
     addiu  $t3, $t3, 0x14
    jr      $ra
     addu   $v0, $t6, $zero
endlabel ClipPolygonPlane

.set reorder
.set at
