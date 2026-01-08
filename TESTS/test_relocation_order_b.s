.syntax unified
.text
.global b
b:
    ldr r1, =.data
    bx lr

.data
.word 0
