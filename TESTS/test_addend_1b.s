    .section .text
    .global bar
bar:
    nop

    .section .data
my_other_data = . @ символ типа SECTION
    .word 0xabcdef01

    .section .text
    bl bar          @ R_ARM_CALL
    ldr r1, =my_other_data @ R_ARM_ABS32
