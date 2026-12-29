/* Two of the renderer's vertex routines (hand-written; their own object
 * between render's and render_world's, docs/source_files.md). A vertex
 * (RenderVertex, render.h) is 0x14 bytes: its view-space position (halfwords
 * x, y at 0x0 and z at 0x4), its depth (0x6), its colour (0x8), its screen
 * position (0xC), its texture's UVs (0x10, whose bytes 1 and 3 are its
 * flags).
 *
 * void RenderVertex::MidVertex(RenderVertex *b, RenderVertex *m) (this in
 * $a0, b in $a1, m in $a2): the vertex halfway between this and b, written
 * to m: its position the halves of the two sums, projected by RTPS (the
 * screen position at 0xC, the depth at 0x6), its UVs and colour averaged
 * (each channel's low bit masked off first, 0xFEFEFE), and its two flags set
 * from the GTE's FLAG (bits 13-18 for 0x11, 15-18 for 0x13): 2 when any is
 * set, else 0.
 *
 * void RenderVertex::ProjectVertex(SVECTOR *p) (this in $a0, p in $a1): this
 * vertex projected from its own position (V0 from its first two words): the
 * screen position at 0xC, the depth at 0x6 and the flags as MidVertex's,
 * while p's position (its first word and vz) is copied to the next vertex's
 * 0x0 and 0x4.
 *
 * No stack; only the temporaries. Hand-written, not GCC 2.91.66's: both end
 * on `jr $ra` with an empty delay slot after a plain store, and MidVertex's
 * second flag jumps to that `jr $ra` instead of returning itself. GCC fills
 * a frameless function's return slot with such a store and turns a jump to
 * the return into a return (the C of each, matched up to there, ends that
 * way with every flag, and with 2.8.1 and 2.95.2); no function of the game's
 * C has either ending. */

.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel MidVertex__12RenderVertexP12RenderVertexT1
    addu    $t3, $a2, $zero
    lh      $v1, 0x0($a0)
    lh      $v0, 0x0($a1)
    lh      $a2, 0x2($a0)
    lh      $a3, 0x2($a1)
    lh      $t0, 0x4($a0)
    addu    $v1, $v1, $v0
    sra     $v1, $v1, 1
    addu    $a2, $a2, $a3
    sra     $a2, $a2, 1
    sll     $a2, $a2, 16
    andi    $v1, $v1, 0xFFFF
    lh      $v0, 0x4($a1)
    addu    $a2, $a2, $v1
    addu    $t0, $t0, $v0
    sra     $t0, $t0, 1
    mtc2    $a2, $0
    mtc2    $t0, $1
    nop
    nop
    rtps
    lui     $a3, 0xFE
    lw      $v1, 0x10($a0)
    lw      $t1, 0x10($a1)
    lw      $v0, 0x8($a0)
    lw      $t2, 0x8($a1)
    ori     $a3, $a3, 0xFEFE
    sw      $a2, 0x0($t3)
    sh      $t0, 0x4($t3)
    addu    $v1, $v1, $t1
    srl     $v1, $v1, 1
    addu    $v0, $v0, $t2
    and     $v0, $v0, $a3
    srl     $v0, $v0, 1
    sw      $v1, 0x10($t3)
    sw      $v0, 0x8($t3)
    cfc2    $v1, $31
    nop
    srl     $a0, $v1, 13
    swc2    $14, 0xC($t3)
    mfc2    $v0, $19
    andi    $v1, $a0, 0x3F
    blez    $v1, .Lmid_near_clear
     sh     $v0, 0x6($t3)
    addiu   $v0, $zero, 0x2
    j       .Lmid_far
     sb     $v0, 0x11($t3)
.Lmid_near_clear:
    sb      $zero, 0x11($t3)
.Lmid_far:
    andi    $v0, $a0, 0x3C
    blez    $v0, .Lmid_far_clear
     addiu  $v0, $zero, 0x2
    j       .Lmid_done
     sb     $v0, 0x13($t3)
.Lmid_far_clear:
    sb      $zero, 0x13($t3)
.Lmid_done:
    jr      $ra
     nop
endlabel MidVertex__12RenderVertexP12RenderVertexT1

glabel ProjectVertex__12RenderVertexP7SVECTOR
    lwc2    $0, 0x0($a0)
    lwc2    $1, 0x4($a0)
    nop
    nop
    rtps
    lw      $v0, 0x0($a1)
    lhu     $a2, 0x4($a1)
    sw      $v0, 0x14($a0)
    sh      $a2, 0x18($a0)
    cfc2    $v1, $31
    swc2    $14, 0xC($a0)
    sra     $v1, $v1, 13
    mfc2    $a1, $19
    andi    $v0, $v1, 0x3F
    sltu    $v0, $zero, $v0
    sll     $v0, $v0, 1
    andi    $v1, $v1, 0x3C
    sltu    $v1, $zero, $v1
    sll     $v1, $v1, 1
    sh      $a1, 0x6($a0)
    sb      $v0, 0x11($a0)
    sb      $v1, 0x13($a0)
    jr      $ra
     nop
endlabel ProjectVertex__12RenderVertexP7SVECTOR

.set reorder
.set at
