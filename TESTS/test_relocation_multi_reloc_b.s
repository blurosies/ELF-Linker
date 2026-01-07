.syntax unified
.text
.global f2
f2:
    ldr r3, =.data
    bx lr

.data
.word 2
