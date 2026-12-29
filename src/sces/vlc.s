/* The VLC decoder (hand-written; the game has the same code, src/langimg/
 * vlc.s, where VlcInit is VlcTableLoad): the movie frames' MDEC bitstreams
 * decoded into the MDEC's run-level codes, in place of libpress's DecDCTvlc
 * (docs/source_files.md: an object of its own, after system.cpp, its data
 * after system.cpp's).
 *
 * VlcInit(void) unpacks gVlcTable (108 run, level byte pairs) into the
 * scratchpad, two halfwords a pair: the code for +level, then for -level
 * (run << 10 | level & 0x3FF). The AC codes' lookups read them there.
 *
 * VlcDecode(u_long *bs, u_long *buf): bs a bitstream (its header: the
 * codes' count, the quantizer and the version; versions 2 and 3), buf where
 * the codes go, the count's word first. With bs 0, it goes on with the
 * stream it stopped in. It stops after gVlcLimit codes (returns 1, its state
 * saved in gVlcState), or at the stream's end, buf filled with EOBs to the
 * count (returns 0).
 *
 * The rest are its parts, entered by branches and jumps with their own
 * registers, not calls from C: VlcDecodeEmit stores a code ($t0), drops its
 * bits ($t1) from the 64-bit window $v0:$v1 (refilled from $a2, then the
 * stream, $a0) and decodes the next AC code by its leading bits (the GTE's
 * leading-zero count for the long ones), to the block's EOB, where it
 * returns to $ra with the next 30 bits in $t0. VlcDecodeTail decodes a
 * version 3 luminance DC (predicted from the last, $t9), then the
 * macroblocks: the two chrominance DCs ($t7, $t8), the four luminance
 * blocks, to the end code. */

.include "macro.inc"

.set noat
.set noreorder

.set SCRATCHPAD, 0x1F800000

.section .text, "ax"

glabel VlcInit
    lui     $a0, SCRATCHPAD >> 16
    lui     $a1, %hi(gVlcTable)
    addiu   $a1, $a1, %lo(gVlcTable)
    ori     $t0, $zero, 0xD6
.Lvlc_unpack:
    lbu     $t1, 0x0($a1)
    lbu     $t2, 0x1($a1)
    sll     $t1, $t1, 10
    neg     $t3, $t2
    andi    $t3, $t3, 0x3FF
    or      $t2, $t1, $t2
    sh      $t2, 0x0($a0)
    or      $t3, $t1, $t3
    sh      $t3, 0x2($a0)
    addi    $a1, $a1, 0x2
    addi    $a0, $a0, 0x4
    bgez    $t0, .Lvlc_unpack
     addi   $t0, $t0, -0x2
    jr      $ra
     nop
endlabel VlcInit

glabel VlcDecode
    addi    $sp, $sp, -0x4
    sw      $ra, 0x0($sp)
    lui     $t6, %hi(gVlcLimit)
    addiu   $t6, $t6, %lo(gVlcLimit)
    lw      $t4, 0x0($t6)
    lui     $a3, SCRATCHPAD >> 16
    bnez    $a0, .Lvlc_begin
     sll    $t4, $t4, 1
    lui     $t6, %hi(gVlcState)
    addiu   $t6, $t6, %lo(gVlcState)
    lw      $v0, 0x0($t6)
    lw      $v1, 0x4($t6)
    lw      $t0, 0x8($t6)
    lw      $a0, 0xC($t6)
    lw      $a1, 0x10($t6)
    lw      $a2, 0x14($t6)
    lw      $t2, 0x18($t6)
    lw      $t3, 0x1C($t6)
    lw      $t5, 0x20($t6)
    lw      $t7, 0x24($t6)
    lw      $t8, 0x28($t6)
    lw      $t9, 0x2C($t6)
    lw      $ra, 0x30($t6)
    add     $t4, $t4, $a1
    bnez    $ra, .Lvlc_v2_block
     nop
    bgez    $zero, .Lvlc_mb_next
     nop
.Lvlc_begin:
    add     $t4, $t4, $a1
    lw      $t0, 0x0($a0)
    lw      $t3, 0x4($a0)
    lw      $v0, 0x8($a0)
    lw      $v1, 0xC($a0)
    lw      $a2, 0x10($a0)
    or      $t2, $zero, $zero
    or      $t7, $zero, $zero
    or      $t8, $zero, $zero
    or      $t9, $zero, $zero
    sll     $at, $v0, 16
    srl     $v0, $v0, 16
    or      $v0, $v0, $at
    sll     $at, $v1, 16
    srl     $v1, $v1, 16
    or      $v1, $v1, $at
    sw      $t0, 0x0($a1)
    addi    $a1, $a1, 0x4
    addi    $a0, $a0, 0x14
    andi    $t0, $t0, 0xFFFF
    sll     $t0, $t0, 2
    add     $t5, $a1, $t0
    srl     $at, $t3, 16
    xori    $at, $at, 0x3
    andi    $t3, $t3, 0x3F
    beqz    $at, .Lvlc_mb
     sll    $t3, $t3, 10
    srl     $t0, $v0, 22
    or      $t0, $t0, $t3
    jal     VlcDecodeEmit
     ori    $t1, $zero, 0xA
    srl     $t0, $t0, 22
    xori    $at, $t0, 0x1FF
    beqz    $at, .Lvlc_end
     subu   $at, $a1, $t4
    bgez    $at, .Lvlc_pause_v2
     or     $t0, $t0, $t3
.Lvlc_v2_block:
    bgez    $zero, VlcDecodeEmit
     ori    $t1, $zero, 0xC
.Lvlc_ac:
    bgez    $v0, .Lvlc_ac_0
     sll    $at, $v0, 1
    bltz    $at, .Lvlc_ac_11
     sll    $at, $v0, 2
    ori     $t0, $zero, 0xFE00
    sh      $t0, 0x0($a1)
    addi    $a1, $a1, 0x2
    jr      $ra
     sll    $t0, $v0, 2
.Lvlc_ac_11:
    ori     $t1, $zero, 0x3
    bgez    $at, VlcDecodeEmit
     ori    $t0, $zero, 0x1
    ori     $t0, $zero, 0x3FF
endlabel VlcDecode

glabel VlcDecodeEmit
    sh      $t0, 0x0($a1)
    addi    $a1, $a1, 0x2
    sllv    $v0, $v0, $t1
    neg     $at, $t1
    srlv    $at, $v1, $at
    or      $v0, $v0, $at
    add     $t2, $t2, $t1
    addi    $at, $t2, -0x20
    bltz    $at, .Lvlc_ac
     sllv   $v1, $v1, $t1
    addi    $t2, $t2, -0x20
    neg     $at, $t2
    sll     $t0, $a2, 16
    srl     $a2, $a2, 16
    or      $a2, $a2, $t0
    bnez    $at, .Lvlc_refill
     srlv   $at, $a2, $at
    or      $at, $zero, $zero
.Lvlc_refill:
    sllv    $v1, $a2, $t2
    lw      $a2, 0x0($a0)
    or      $v0, $v0, $at
    bgez    $zero, .Lvlc_ac
     addi   $a0, $a0, 0x4
.Lvlc_ac_0:
    bgez    $at, .Lvlc_ac_00
     sll    $at, $v0, 2
    bgez    $at, .Lvlc_ac_010
     sll    $at, $v0, 3
    ori     $t1, $zero, 0x4
    bgez    $at, VlcDecodeEmit
     ori    $t0, $zero, 0x401
    bgez    $zero, VlcDecodeEmit
     ori    $t0, $zero, 0x7FF
.Lvlc_ac_010:
    ori     $t1, $zero, 0x5
    bltz    $at, .Lvlc_ac_0101
     sll    $at, $v0, 4
    bgez    $at, VlcDecodeEmit
     ori    $t0, $zero, 0x2
    bgez    $zero, VlcDecodeEmit
     ori    $t0, $zero, 0x3FE
.Lvlc_ac_0101:
    bgez    $at, VlcDecodeEmit
     ori    $t0, $zero, 0x801
    bgez    $zero, VlcDecodeEmit
     ori    $t0, $zero, 0xBFF
.Lvlc_ac_00:
    bgez    $at, .Lvlc_ac_000
     sll    $at, $v0, 3
    srl     $at, $at, 30
    beqz    $at, .Lvlc_ac_00100
     srl    $at, $v0, 25
    andi    $at, $at, 0xE
    add     $at, $at, $a3
    lh      $t0, 0x19C($at)
    bgez    $zero, VlcDecodeEmit
     ori    $t1, $zero, 0x6
.Lvlc_ac_00100:
    srl     $at, $v0, 22
    andi    $at, $at, 0x1E
    add     $at, $at, $a3
    lh      $t0, 0x180($at)
    bgez    $zero, VlcDecodeEmit
     ori    $t1, $zero, 0x9
.Lvlc_ac_000:
    mtc2    $v0, $30
    srl     $at, $v0, 26
    addi    $at, $at, -0x1
    beqz    $at, .Lvlc_ac_escape
     mfc2   $t1, $31
    bltz    $at, .Lvlc_ac_000000
     sllv   $at, $v0, $t1
    srl     $at, $at, 27
    andi    $at, $at, 0xE
    addi    $t0, $t1, -0x3
    sll     $t0, $t0, 4
    add     $at, $at, $t0
    add     $at, $at, $a3
    lh      $t0, 0x0($at)
    bgez    $zero, VlcDecodeEmit
     addi   $t1, $t1, 0x4
.Lvlc_ac_000000:
    addi    $t0, $t1, -0x6
    blez    $t0, .Lvlc_ac_0000001
     sll    $t0, $t0, 6
    srl     $at, $at, 25
    andi    $at, $at, 0x3E
    add     $at, $at, $t0
    add     $at, $at, $a3
    lh      $t0, 0x0($at)
    bgez    $zero, VlcDecodeEmit
     addi   $t1, $t1, 0x6
.Lvlc_ac_0000001:
    srl     $at, $at, 26
    andi    $at, $at, 0x1E
    add     $at, $at, $a3
    lh      $t0, 0x20($at)
    bgez    $zero, VlcDecodeEmit
     addi   $t1, $zero, 0xB
.Lvlc_ac_escape:
    srl     $t0, $v0, 10
    andi    $t0, $t0, 0xFFFF
    bgez    $zero, VlcDecodeEmit
     addi   $t1, $zero, 0x16
endlabel VlcDecodeEmit

glabel VlcDecodeTail
    bltz    $t0, .Lvlc_dcy_1
     sll    $at, $t0, 1
    bgez    $at, .Lvlc_dcy_00
     sll    $at, $at, 1
    ori     $t1, $zero, 0x6
    srl     $t0, $at, 30
    bltz    $at, .Lvlc_dcy_emit
     add    $t9, $t9, $t0
    bgez    $zero, .Lvlc_dcy_emit
     addi   $t9, $t9, -0x3
.Lvlc_dcy_00:
    ori     $t1, $zero, 0x5
    bltz    $at, .Lvlc_dcy_emit
     addi   $t9, $t9, 0x1
    bgez    $zero, .Lvlc_dcy_emit
     addi   $t9, $t9, -0x2
.Lvlc_dcy_1:
    mtc2    $t0, $30
    bltz    $at, .Lvlc_dcy_11
     sll    $t6, $at, 1
    bgez    $t6, .Lvlc_dcy_emit
     ori    $t1, $zero, 0x5
    ori     $t1, $zero, 0x8
    sll     $at, $t0, 3
    srl     $t0, $at, 29
    bltz    $at, .Lvlc_dcy_emit
     add    $t9, $t9, $t0
    bgez    $zero, .Lvlc_dcy_emit
     addi   $t9, $t9, -0x7
.Lvlc_dcy_11:
    mfc2    $t1, $31
    addi    $t6, $zero, -0x2
    sllv    $at, $at, $t1
    sub     $t1, $t6, $t1
    bltz    $at, .Lvlc_dcy_sized
     srlv   $t0, $at, $t1
    srlv    $at, $t6, $t1
    sub     $t0, $t0, $at
.Lvlc_dcy_sized:
    neg     $t1, $t1
    add     $t1, $t1, $t1
    addi    $t1, $t1, 0x1
    add     $t9, $t9, $t0
.Lvlc_dcy_emit:
    sll     $t0, $t9, 2
    andi    $t0, $t0, 0x3FF
    j       VlcDecodeEmit
     or     $t0, $t0, $t3
.Lvlc_mb:
    mtc2    $v0, $30
    bltz    $v0, .Lvlc_dccr_1
     sll    $at, $v0, 1
    bgez    $at, .Lvlc_dccr_emit
     ori    $t1, $zero, 0x2
    sll     $at, $at, 1
    ori     $t1, $zero, 0x3
    bltz    $at, .Lvlc_dccr_emit
     addi   $t7, $t7, 0x1
    bgez    $zero, .Lvlc_dccr_emit
     addi   $t7, $t7, -0x2
.Lvlc_dccr_1:
    mfc2    $t1, $31
    addi    $t6, $zero, -0x1
    sllv    $at, $at, $t1
    sub     $t1, $t6, $t1
    bltz    $at, .Lvlc_dccr_sized
     srlv   $t0, $at, $t1
    srlv    $at, $t6, $t1
    sub     $t0, $t0, $at
.Lvlc_dccr_sized:
    neg     $t1, $t1
    add     $t1, $t1, $t1
    add     $t7, $t7, $t0
.Lvlc_dccr_emit:
    sll     $t0, $t7, 2
    andi    $t0, $t0, 0x3FF
    jal     VlcDecodeEmit
     or     $t0, $t0, $t3
    mtc2    $t0, $30
    bltz    $t0, .Lvlc_dccb_1
     sll    $at, $t0, 1
    bgez    $at, .Lvlc_dccb_emit
     ori    $t1, $zero, 0x4
    sll     $at, $at, 1
    ori     $t1, $zero, 0x5
    bltz    $at, .Lvlc_dccb_emit
     addi   $t8, $t8, 0x1
    bgez    $zero, .Lvlc_dccb_emit
     addi   $t8, $t8, -0x2
.Lvlc_dccb_1:
    mfc2    $t1, $31
    addi    $t6, $zero, -0x1
    sllv    $at, $at, $t1
    sub     $t1, $t6, $t1
    bltz    $at, .Lvlc_dccb_sized
     srlv   $t0, $at, $t1
    srlv    $at, $t6, $t1
    sub     $t0, $t0, $at
.Lvlc_dccb_sized:
    neg     $t1, $t1
    add     $t1, $t1, $t1
    addi    $t1, $t1, 0x2
    add     $t8, $t8, $t0
.Lvlc_dccb_emit:
    sll     $t0, $t8, 2
    andi    $t0, $t0, 0x3FF
    jal     VlcDecodeEmit
     or     $t0, $t0, $t3
    jal     VlcDecodeTail
     nop
    jal     VlcDecodeTail
     nop
    jal     VlcDecodeTail
     nop
    jal     VlcDecodeTail
     nop
    subu    $at, $a1, $t4
    bgez    $at, .Lvlc_pause_v3
     srl    $t0, $t0, 22
.Lvlc_mb_next:
    xori    $t0, $t0, 0x3FF
    sll     $v0, $v0, 2
    srl     $at, $v1, 30
    or      $v0, $v0, $at
    sll     $v1, $v1, 2
    bnez    $t0, .Lvlc_mb
     addi   $t2, $t2, 0x2
.Lvlc_end:
    ori     $t0, $zero, 0xFE00
    lw      $ra, 0x0($sp)
    addi    $sp, $sp, 0x4
.Lvlc_pad:
    subu    $at, $a1, $t5
    bgez    $at, .Lvlc_done
     nop
    sh      $t0, 0x0($a1)
    bgez    $zero, .Lvlc_pad
     addi   $a1, $a1, 0x2
.Lvlc_done:
    jr      $ra
     or     $v0, $zero, $zero
.Lvlc_pause_v2:
    bgez    $zero, .Lvlc_save
     or     $at, $zero, $ra
.Lvlc_pause_v3:
    or      $at, $zero, $zero
.Lvlc_save:
    lw      $ra, 0x0($sp)
    addi    $sp, $sp, 0x4
    lui     $t6, %hi(gVlcState)
    addiu   $t6, $t6, %lo(gVlcState)
    sw      $v0, 0x0($t6)
    sw      $v1, 0x4($t6)
    sw      $t0, 0x8($t6)
    sw      $a0, 0xC($t6)
    sw      $a1, 0x10($t6)
    sw      $a2, 0x14($t6)
    sw      $t2, 0x18($t6)
    sw      $t3, 0x1C($t6)
    sw      $t5, 0x20($t6)
    sw      $t7, 0x24($t6)
    sw      $t8, 0x28($t6)
    sw      $t9, 0x2C($t6)
    sw      $at, 0x30($t6)
    jr      $ra
     ori    $v0, $zero, 0x1
endlabel VlcDecodeTail

.section .data, "wa"

/* The run, level pairs VlcInit unpacks, in the order the AC codes'
 * lookups index them. */
dlabel gVlcTable
    .byte 0x07, 0x01, 0x06, 0x01, 0x01, 0x02, 0x05, 0x01, 0x02, 0x02, 0x09, 0x01, 0x00, 0x04, 0x08, 0x01
    .byte 0x10, 0x01, 0x05, 0x02, 0x00, 0x07, 0x02, 0x03, 0x01, 0x04, 0x0F, 0x01, 0x0E, 0x01, 0x04, 0x02
    .byte 0x00, 0x0B, 0x08, 0x02, 0x04, 0x03, 0x00, 0x0A, 0x02, 0x04, 0x07, 0x02, 0x15, 0x01, 0x14, 0x01
    .byte 0x00, 0x09, 0x13, 0x01, 0x12, 0x01, 0x01, 0x05, 0x03, 0x03, 0x00, 0x08, 0x06, 0x02, 0x11, 0x01
    .byte 0x0A, 0x02, 0x09, 0x02, 0x05, 0x03, 0x03, 0x04, 0x02, 0x05, 0x01, 0x07, 0x01, 0x06, 0x00, 0x0F
    .byte 0x00, 0x0E, 0x00, 0x0D, 0x00, 0x0C, 0x1A, 0x01, 0x19, 0x01, 0x18, 0x01, 0x17, 0x01, 0x16, 0x01
    .byte 0x00, 0x1F, 0x00, 0x1E, 0x00, 0x1D, 0x00, 0x1C, 0x00, 0x1B, 0x00, 0x1A, 0x00, 0x19, 0x00, 0x18
    .byte 0x00, 0x17, 0x00, 0x16, 0x00, 0x15, 0x00, 0x14, 0x00, 0x13, 0x00, 0x12, 0x00, 0x11, 0x00, 0x10
    .byte 0x00, 0x28, 0x00, 0x27, 0x00, 0x26, 0x00, 0x25, 0x00, 0x24, 0x00, 0x23, 0x00, 0x22, 0x00, 0x21
    .byte 0x00, 0x20, 0x01, 0x0E, 0x01, 0x0D, 0x01, 0x0C, 0x01, 0x0B, 0x01, 0x0A, 0x01, 0x09, 0x01, 0x08
    .byte 0x01, 0x12, 0x01, 0x11, 0x01, 0x10, 0x01, 0x0F, 0x06, 0x03, 0x10, 0x02, 0x0F, 0x02, 0x0E, 0x02
    .byte 0x0D, 0x02, 0x0C, 0x02, 0x0B, 0x02, 0x1F, 0x01, 0x1E, 0x01, 0x1D, 0x01, 0x1C, 0x01, 0x1B, 0x01
    .byte 0x0D, 0x01, 0x00, 0x06, 0x0C, 0x01, 0x0B, 0x01, 0x03, 0x02, 0x01, 0x03, 0x00, 0x05, 0x0A, 0x01
    .byte 0x00, 0x03, 0x04, 0x01, 0x03, 0x01, 0x00, 0x00
enddlabel gVlcTable

/* The most codes VlcDecode writes in one call. */
dlabel gVlcLimit
    .word 0x00FFFFFF
enddlabel gVlcLimit

/* Its registers while it's stopped: the window, the code, the stream, buf,
 * the next word, the bits used, the quantizer, the end, the three DCs and
 * where to go on (0: the macroblocks); then a word nothing reads. */
dlabel gVlcState
    .space 0x38
enddlabel gVlcState
