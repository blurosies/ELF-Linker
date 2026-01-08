.syntax unified
.text
.global f1
f1:
    bl target        @ R_ARM_CALL (STT_SECTION)
    b  target        @ R_ARM_JUMP24 (STT_SECTION)
    ldr r0, =.data   @ R_ARM_ABS32 (STT_SECTION)
    bx lr

.data
.word 0
