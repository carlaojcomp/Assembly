.intel_syntax noprefix
.section .data
format:
    .asciz "Hello, %d!\n"
name:
    .byte 2

.section .text
.global main
.extern printf

main:
    push rbp
    mov rbp, rsp

    mov rdi, offset format   # endereço da string format
    mov rsi,  name   # endereço da string para %s
    xor rax, rax             # para printf variádico, rax = 0
    call printf

    mov eax, 0               # retorno 0
    pop rbp
    ret
