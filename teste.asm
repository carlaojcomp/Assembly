.intel_syntax noprefix

.section .data
msg:
    .ascii "Resultado: "

.section .bss
    .lcomm res, 4       # reserva 4 bytes (equivalente a resb 4)

.section .data
newline:
    .byte 0xA

.section .text
.globl _start

_start:
    mov eax, 5
    add eax, 7

    mov BYTE PTR [rel res], al

    mov rax, 1
    mov rdi, 1
    lea rsi, [rel msg]
    mov rdx, 11
    syscall

    mov rax, 1
    mov rdi, 1
    lea rsi, [rel res]
    mov rdx, 1
    syscall

    mov rax, 1
    mov rdi, 1
    lea rsi, [rel newline]
    mov rdx, 1
    syscall

    mov rax, 60
    xor rdi, rdi
    syscall
