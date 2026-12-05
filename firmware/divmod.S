.syntax unified
.cpu cortex-m0plus
.thumb
.text
.global __aeabi_uidivmod
.type __aeabi_uidivmod,%function
.thumb_func
__aeabi_uidivmod:
    push {r4,r5,r6,lr}
    mov r4,r0
    mov r5,r1
    bl __aeabi_uidiv
    mov r1,r0
    muls r1,r5,r1
    subs r1,r4,r1
    pop {r4,r5,r6,pc}
.size __aeabi_uidivmod,.-__aeabi_uidivmod
