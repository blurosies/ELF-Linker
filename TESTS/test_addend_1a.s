    .section .text
    .global foo
foo:
    nop

    .section .data
my_data = .      @ символ типа SECTION
    .word 0x12345678

    .section .text
    bl foo          @ R_ARM_CALL
    ldr r0, =my_data @ R_ARM_ABS32
