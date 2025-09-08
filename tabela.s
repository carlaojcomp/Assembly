.intel_syntax noprefix
.section .data
#ascii_table:
 #   .asciz "@%#WM&8o*+=-:.  "
ascii_table:
    .asciz ".              @"
format_char:
    .asciz "%c"
numero:
    .byte 0xF

.section .text
.global main
.extern printf

tabelar:
    push rbp
    mov rbp, rsp
    #mov byte ptr [numero], 0x0 Mover uma constante para a região numero
    movzx rax, byte ptr [rip + numero]   # índice em eax
    lea rbx, [rip + ascii_table]         # endereço base tabela
    mov al, byte ptr [rbx + rax]         # carregar caractere na tabela em al

    movzx esi, al                        # segundo argumento para printf (%c)
    lea rdi, [rip + format_char]        # primeiro argumento: formato

    xor eax, eax                        # para variádico
    call printf

    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

main:
     push rbp
     mov rbp, rsp
     call tabelar
     mov rsp, rbp
     pop rbp
     ret
