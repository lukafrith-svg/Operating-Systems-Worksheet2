global loader

extern sum_of_three
extern multiply
extern maximum
extern kmain


MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER
STACK_SIZE   equ 4096

section .bss
align 16

kernel_stack:
    resb STACK_SIZE

section .text
align 4

    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    ; Initialise the stack pointer
    mov esp, kernel_stack + STACK_SIZE

    ; Test sum_of_three(10, 20, 30)
    push 30
    push 20
    push 10
    call sum_of_three
    add esp, 12

    ; Test multiply(5, 8)
    push 8
    push 5
    call multiply
    add esp, 8

    ; Test maximum(25, 50)
    push 50
    push 25
    call maximum
    add esp, 8
    call kmain
.loop:
    jmp .loop