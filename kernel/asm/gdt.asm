bits 64

global gdt_load

gdt_load:
    lgdt [rdi]

    ; Reload CS
    push 0x08
    lea rax, [rel .reload_cs]
    push rax
    retfq

.reload_cs:
    ; Reload data segment registers
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax

    ret