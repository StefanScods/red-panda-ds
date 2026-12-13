.arm

.global main
.type main, %function

@ =========================================================
@ Hardware registers
@ =========================================================

.equ TM0CNT_L,      0x04000100
.equ TM0CNT_H,      0x04000102

.equ IME,           0x04000208
.equ IE,            0x04000210
.equ IF,            0x04000214

.equ TIMER0_IRQ,    (1 << 3)

@ =========================================================
@ ARM9 DTCM
@ =========================================================

.equ DTCM_BASE,     0x027C0000
.equ DTCM_CONFIG,   (DTCM_BASE | 0x0A)      @ 16 KB region

.equ IRQ_FLAG,      (DTCM_BASE + 0x0000)    @ set by the IRQ handler
.equ IRQ_STACK,     (DTCM_BASE + 0x3F80)    @ top of IRQ stack
.equ IRQ_HANDLER,   (DTCM_BASE + 0x3FFC)    @ handler pointer read by BIOS


main:
    @ -----------------------------------------------------
    @ Disable interrupts while configuring
    @ -----------------------------------------------------

    ldr r0, =IME
    mov r1, #0
    str r1, [r0]

    mrs r0, cpsr
    orr r0, r0, #0x80
    msr cpsr_c, r0

    @ -----------------------------------------------------
    @ Initialize stacks
    @ -----------------------------------------------------

    ldr sp, =0x02300000         @ current mode

    mrs r0, cpsr
    msr cpsr_c, #0xD2           @ IRQ mode, IRQ/FIQ masked
    ldr sp, =IRQ_STACK
    msr cpsr_c, r0              @ back to previous mode

    @ -----------------------------------------------------
    @ Configure and enable DTCM
    @ -----------------------------------------------------

    ldr r0, =DTCM_CONFIG
    mcr p15, 0, r0, c9, c1, 0

    mrc p15, 0, r0, c1, c0, 0
    orr r0, r0, #(1 << 16)      @ DTCM enable
    bic r0, r0, #(1 << 17)      @ DTCM not in load mode
    mcr p15, 0, r0, c1, c0, 0

    @ -----------------------------------------------------
    @ Clear the flag and install the IRQ handler
    @ -----------------------------------------------------

    ldr r0, =IRQ_FLAG
    mov r1, #0
    str r1, [r0]

    ldr r0, =IRQ_HANDLER
    ldr r1, =irq_handler
    str r1, [r0]

    @ -----------------------------------------------------
    @ Configure Timer 0
    @ -----------------------------------------------------

    @ Disable Timer 0.
    ldr r0, =TM0CNT_H
    mov r1, #0
    strh r1, [r0]

    @ Enable only the Timer 0 IRQ.
    ldr r0, =IE
    mov r1, #TIMER0_IRQ
    str r1, [r0]

    @ Clear any pending Timer 0 IRQ.
    ldr r0, =IF
    str r1, [r0]

    @ Set reload value (overflows after 256 ticks).
    ldr r0, =TM0CNT_L
    ldr r1, =0xFF00
    strh r1, [r0]

    @ Start Timer 0 with its IRQ enabled.
    ldr r0, =TM0CNT_H
    mov r1, #0xC0
    strh r1, [r0]

    @ -----------------------------------------------------
    @ Enable interrupts
    @ -----------------------------------------------------

    ldr r0, =IME
    mov r1, #1
    str r1, [r0]

    mrs r0, cpsr
    bic r0, r0, #0x80
    msr cpsr_c, r0

    @ -----------------------------------------------------
    @ Wait for the handler to set the flag
    @ -----------------------------------------------------

    ldr r0, =IRQ_FLAG
wait_loop:
    ldr r1, [r0]
    cmp r1, #1
    bne wait_loop

    @ Test passed.
    mov r0, #1
    b test_endTest


@ =========================================================
@ Timer 0 IRQ handler (called by the BIOS)
@ =========================================================

irq_handler:
    @ Acknowledge Timer 0 interrupt.
    ldr r0, =IF
    mov r1, #TIMER0_IRQ
    str r1, [r0]

    @ Disable Timer 0 so it only interrupts once.
    ldr r0, =TM0CNT_H
    mov r1, #0
    strh r1, [r0]

    @ Signal the main loop.
    ldr r0, =IRQ_FLAG
    mov r1, #1
    str r1, [r0]

    @ Return to the BIOS, which restores registers and CPSR.
    bx lr

.pool

.include "common.s"
