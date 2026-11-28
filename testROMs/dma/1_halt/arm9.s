.arm

.global main
.type main, %function

.equ DMA0SAD,  0x040000B0
.equ DMA0DAD,  0x040000B4
.equ DMA0CNT,  0x040000B8

.equ SOURCE,   0x02001000
.equ DEST,     0x02001010

main:
    mov sp, #0x02300000
    @ Initialize only the last source word
    ldr r0, =SOURCE
    ldr r1, =0x12345678
    str r1, [r0, #1020]

    @ Configure DMA
    ldr r0, =DMA0SAD
    ldr r1, =SOURCE
    str r1, [r0]

    ldr r0, =DMA0DAD
    ldr r1, =DEST
    str r1, [r0]

    @ Enable immediate 32-bit DMA, 256 words
    ldr r0, =DMA0CNT
    ldr r1, =0x84000100
    str r1, [r0]

    @ Read the last word (offset 1020)
    ldr r0, =DEST
    ldr r2, [r0, #1020]

    @ Verify last word
    ldr r3, =0x12345678
    cmp r2, r3
    bne test_failed

    mov r0, #1
    b test_endTest

test_failed:
    mov r0, #2 
    b test_endTest

.include "common.s"
