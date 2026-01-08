.syntax unified
.text
.global a
a:
    ldr r0, =.data
    bx lr

.data
.word 0
