.syntax unified
.text
.global f2
f2:
    ldr r1, =.data   @ R_ARM_ABS32 → STT_SECTION
    bx lr

.data
.word 0x22222222
