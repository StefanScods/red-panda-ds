.arm

.global main
.type main, %function

.equ DMA0SAD,  0x040000B0
.equ DMA0DAD,  0x040000B4
.equ DMA0CNT,  0x040000B8

.equ WRAMCNT,  0x04000247

.equ SOURCE,   0x02001000
.equ DEST,     0x03000000

main:
    mov sp, #0x02300000

    @ Give ARM9 all 32KB of Shared WRAM.
    ldr r0, =WRAMCNT
    mov r1, #0
    strb r1, [r0]

    @ Initialize last source word (32KB - 4).
    ldr r0, =SOURCE
    ldr r1, =0x12345678
    ldr r4, =32764
    str r1, [r0, r4]

    @ Configure DMA source.
    ldr r0, =DMA0SAD
    ldr r1, =SOURCE
    str r1, [r0]

    @ Configure DMA destination (Shared WRAM).
    ldr r0, =DMA0DAD
    ldr r5, =DEST
    str r5, [r0]

    @ Enable immediate 32-bit DMA, 8192 words.
    ldr r0, =DMA0CNT
    ldr r1, =0x84002000
    str r1, [r0]

    @ Immediately access Shared WRAM while DMA is active.
    ldr r2, [r5, r4]

    @ Verify result.
    ldr r3, =0x12345678
    cmp r2, r3
    bne test_failed

    mov r0, #1
    b test_endTest

test_failed:
    mov r0, #2
    b test_endTest

.include "common.s"
