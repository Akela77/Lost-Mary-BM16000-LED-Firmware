.syntax unified
.cpu cortex-m0plus
.thumb
.section .ramcode,"ax",%progbits
.balign 4
.global ws2812_frame
.type ws2812_frame,%function
.thumb_func
ws2812_frame:
    push {r4,r5,lr}
    movs r3, #32
    lsls r4, r3, #16
1:
    ldrb r5, [r1]
    adds r1, #1
    lsls r5, #24
    .rept 8
    lsls r5, #1
    bcs 2f
    str r3, [r0]
    .rept 8
    nop
    .endr
    str r4, [r0]
    .rept 12
    nop
    .endr
    b 3f
2:
    str r3, [r0]
    .rept 17
    nop
    .endr
    str r4, [r0]
    .rept 7
    nop
    .endr
3:
    .endr
    cmp r1, r2
    beq 4f
    b 1b
4:
    pop {r4,r5,pc}
.size ws2812_frame,.-ws2812_frame
