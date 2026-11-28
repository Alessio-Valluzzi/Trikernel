
global _start
extern kernel_main
extern gdt_init

section .text

_start:
    cli

    mov rsp, stack_top
    and rsp, -16

    call gdt_init
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 65536
stack_top:
