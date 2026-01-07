.syntax unified
.text
.global f1
f1:
    ldr r0, =.data
    ldr r1, =.data
    ldr r2, =.data
    bx lr

.data
.word 1

