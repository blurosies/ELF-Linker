.syntax unified
.section .rodata
.word 0xdeadbeef

.text
.global f2
f2:
    ldr r0, =.rodata   @ STT_SECTION
    bx lr
