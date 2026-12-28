/* Two hand-written helpers, after the VLC decoder.
 *
 * int MulDiv64(int a, int b, int c) (vecmath.h): a * b / c, the product on
 * 64 bits. The signs of a and c are taken off and put back on the quotient
 * (b's stays in the product). With q and r 0xFFFFFFFF's quotient and
 * remainder by c, the result is lo / c + hi * q + the high word of
 * r * (hi * q): close to (hi:lo) / c, without a 64-bit division.
 *
 * void SpadStackCall(void *f, ...) (spadstack.h): f called with the three
 * arguments after it, on a stack in the scratchpad (from 0x1F8003B0); $ra and
 * $sp saved in gSpadStackSave and put back after. Not reentrant. */

.include "macro.inc"

.set noat
.set noreorder

.set SPAD_STACK, 0x1F8003B0

.section .text, "ax"

glabel MulDiv64
    srl     $t0, $a0, 31
    beqz    $t0, .Lmuldiv_a
     srl    $t1, $a2, 31
    neg     $a0, $a0
.Lmuldiv_a:
    beqz    $t1, .Lmuldiv_c
     nop
    neg     $a2, $a2
.Lmuldiv_c:
    nop
    nop
    mult    $a0, $a1
    mflo    $a1
    j       .Lmuldiv_high
     mfhi   $a0
.Lmuldiv_high:
    addi    $at, $zero, -0x1
    divu    $zero, $at, $a2
    mfhi    $at
    mflo    $t8
    addu    $t7, $a0, $zero
    nop
    nop
    multu   $t8, $t7
    mflo    $t8
    nop
    nop
    multu   $at, $t8
    mfhi    $at
    nop
    nop
    divu    $zero, $a1, $a2
    add     $t8, $t8, $at
    xor     $t0, $t0, $t1
    mflo    $v0
    beqz    $t0, .Lmuldiv_done
     add    $v0, $v0, $t8
    neg     $v0, $v0
.Lmuldiv_done:
    jr      $ra
     nop
endlabel MulDiv64

glabel SpadStackCall
    addu    $v0, $a0, $zero
    addu    $a0, $a1, $zero
    addu    $a1, $a2, $zero
    addu    $a2, $a3, $zero
    lui     $v1, %hi(gSpadStackSave)
    addiu   $v1, $v1, %lo(gSpadStackSave)
    sw      $ra, 0x0($v1)
    sw      $sp, 0x4($v1)
    lui     $v1, SPAD_STACK >> 16
    ori     $v1, $v1, SPAD_STACK & 0xFFFF
    addu    $sp, $v1, $zero
    jalr    $v0
     nop
    lui     $v1, %hi(gSpadStackSave)
    addiu   $v1, $v1, %lo(gSpadStackSave)
    lw      $ra, 0x0($v1)
    lw      $sp, 0x4($v1)
    nop
    jr      $ra
     nop
endlabel SpadStackCall

.section .data, "wa"

/* SpadStackCall's $ra and $sp (spadstack.h's C saves $sp in the first word).
 * The words it starts with aren't read: 2 and the address of MulDiv64's
 * .Lmuldiv_high. */
dlabel gSpadStackSave
    .word 2, .Lmuldiv_high
enddlabel gSpadStackSave
