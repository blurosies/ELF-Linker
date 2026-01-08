.syntax unified
.text
.global f1
f1:
    ldr r0, =.data   @ R_ARM_ABS32 → STT_SECTION
    bx lr

.data
.word 0x11111111
