section .data
    format db "Hello, %s!", 10, 0     ; String formatada com newline e terminador nulo
    name db "Assembly", 0             ; String para passar como argumento %s

section .text
    global main
    extern printf

main:
    ; Prologue padrão (não obrigatório, mas boa prática)
    push rbp
    mov rbp, rsp

    ; Argumentos para printf
    ; Convenção System V AMD64 (Linux/macOS):
    ; 1º arg -> rdi, 2º arg -> rsi, 3º arg -> rdx ...

    mov rdi, format     ; ponteiro para string de formato
    mov rsi, name       ; ponteiro para string "Assembly"
    xor rax, rax        ; para chamadas variádicas, rax deve ser zero

    call printf

    ; Epilogue
    mov eax, 0          ; retorno 0
    pop rbp
    ret
