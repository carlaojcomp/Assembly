.intel_syntax noprefix
.section .data
modo_leitura: .asciz "r"
formato_int: .asciz "%hhu"
formato_long: .asciz "%llu"
formato_hex: .asciz "%hhx"
formato_char: .asciz "%c"
formato_d: .asciz "%d"
contador: .asciz "[%llu]"
newline: .asciz "\n"
nome: .asciz "image2ascii.output"
escrever: .asciz "w"

.section .bss
vetor: .quad 0
tamanho: .quad 0
quantidade: .quad 0
imagem: .quad 0
colunas: .quad 0
linhas: .quad 0
arquivo: .quad 0
escritor: .quad 0



.section .text
.global main
.extern fopen, fscanf, malloc, fprintf, free, fclose

main:
    push rbp
    mov rbp, rsp
    sub rsp,16
    # Obter argv[1]
    mov rbx, rsi
    mov rdi, [rbx + 8]
    lea rsi, [rip + modo_leitura]
    call fopen
    add rsp,16
    test rax, rax
    je .erro
    mov r12, rax  # r12 = FILE*
    mov [rip + arquivo], r12
    xor r12, r12
    mov rdi, [rbx + 16]    # primeiro argumento: nome do arquivo
    lea rsi, [rip + escrever]  # segundo argumento: modo "w"
    xor rax, rax                 # limpar rax para chamada variádica (fopen não variádica, mas boa prática)
    call fopen
    test rax, rax
    je .erro
    mov [rip + escritor], rax
    mov rax, 0



# -------------------------
# LER 16 BYTES NO VETOR
# -------------------------
    sub rsp,16
    mov rdi, 16
    call malloc
    mov [rip + vetor], rax # guarda o ponteiro em vetor
    add rsp, 16               # restaura pilha
    lea rbx, [rip + vetor]    # endereço da variável vetor
    mov rbx, [rbx]            # rbx = ponteiro para vetor alocado
    xor r14, r14              # índice = 0


.le_vetor:
     cmp r14, 16             # lê 16 valores (ou quantos quiser)
     jge .le_quantidade
     sub rsp, 16
     mov rdi, [rip + arquivo]         # FILE* no rdi
     lea rsi, [rip + formato_int]  # formato: "%hhu"
     lea rdx, [rbx + r14]
     call fscanf
     cmp eax,1
     jne .erro
     add rsp, 16
     inc r14
     jmp .le_vetor

# -------------------------
# LER IMAGENS (não usado)
# -------------------------
.le_quantidade:
    sub rsp, 16
    mov rdi, [rip + arquivo]
    lea rsi , [rip + formato_long]
    lea rdx, [rip + quantidade]
    call fscanf
    add rsp, 16
    xor r12,r12
    jmp .leitura

.leitura:
    sub rsp, 16
    cmp r12, QWORD PTR [rip + quantidade]
    jge .sair

    # Carregar ponteiro para stdout em rdi (1º argumento)
    lea rdi, [rip + escritor]
    mov rdi, [rdi]

    # Carregar ponteiro para formato "[%llu]" em rsi (2º argumento)
    lea rsi, [rip + contador]

    # Colocar o valor a imprimir em rdx (3º argumento)
    mov rdx, r12

    xor rax, rax       # zero rax para chamadas variádicas
    call fprintf
    add rsp, 16
    # Imprimir a quebra de linha
    sub rsp, 16
    lea rdi, [rip + escritor]
    mov rdi, [rdi]
    lea rsi, [rip + newline]
    xor rdx, rdx
    xor rax, rax
    call fprintf
    add rsp, 16
    inc r12
    jmp .le_tamanho



.le_tamanho:
    sub rsp, 16
    mov rdi, [rip + arquivo]
    lea rsi, [rip + formato_long]
    lea rdx, [rip + tamanho]
    call fscanf
    add rsp, 16


    sub rsp,16
    mov rdi, QWORD PTR [rip + tamanho]
    call malloc
    mov [rip + imagem], rax # guarda o ponteiro em vetor
    add rsp,16
    lea rbx, [rip + imagem]  # carrega endereço do ponteiro do vetor
    mov rbx, [rbx]          # rbx = ponteiro alocado pelo malloc
    xor r14, r14          # r14 = 0, índice do vetor


.le_imagem:
    cmp r14, QWORD PTR [rip + tamanho]
    jge .le_linhas
    sub rsp, 16
    mov rdi, [rip + arquivo]
    lea rsi, [rip + formato_hex]
    lea rdx, [rbx + r14]
    call fscanf
    cmp eax, 1
    jne .erro
    movzx r10, BYTE PTR [rbx + r14]
    add rsp, 16
    inc r14
    jmp .le_imagem

# -------------------------
# LER COLUNAS
# -------------------------
.le_linhas:
    sub rsp, 16
    mov rdi, [rip + arquivo]
    lea rsi, [rip + formato_long]  # "%hhu"
    lea rdx, [rip + linhas]
    call fscanf
    add rsp, 16

.le_colunas:
    sub rsp, 16
    mov rdi, [rip + arquivo]
    lea rsi, [rip + formato_long]  # "%hhu"
    lea rdx, [rip + colunas]
    call fscanf
    add rsp, 16
    mov rsp, rbp
    pop rbp



# -------------------------
# IMPRIMIR IMAGEM
# -------------------------
converte:
    push rbp
    mov rbp, rsp
    sub rsp, 16
    mov rcx, 0      # índice imagem
    xor r13, r13        # contador colunas
    mov rax, 0

.loop_imagem:
    cmp rcx, QWORD PTR [rip + tamanho]
    jge pular

    lea rdx, [rip + imagem]
    mov rdx, [rdx]
    movzx rax, BYTE PTR [rdx + rcx]   # imagem[rcx]

    mov r14, rax
    shr r14, 4
    and r14, 0x0F
    and rax, 0x0F


    xor rbx, rbx

.print_loop:
    cmp rbx, r14
    jge .print_newline



    lea rdi, [rip + escritor]
    mov rdi, [rdi]
    lea rsi, [rip + formato_char]
    lea rdx, [rip + vetor]
    mov rdx, [rdx]
    movzx r8, BYTE PTR [rdx + rax]
    mov rdx, r8


    cmp r13, QWORD PTR [rip + colunas]
    jge pular
    push rax
    push rcx
    call fprintf

    pop rcx
    pop rax
    inc rbx
    inc r13
    jmp .print_loop

.print_newline:
    push rax
    push rcx
    pop rcx
    pop rax
    inc rcx
    cmp rcx, QWORD PTR [rip + tamanho]
    jge pular
    jmp .loop_imagem


pular:
    push rax
    push rcx
    mov r15, rsi
    lea rdi, [rip + escritor]
    mov rdi, [rdi]
    lea rsi, [rip + newline]
    xor rdx, rdx
    xor rax, rax
    call fprintf

    xor r13, r13

    pop rcx
    pop rax
    cmp rcx, QWORD PTR [rip + tamanho]
    jge .liberar_imagem

    jmp resto

resto:
    cmp rbx, r14
    jge .print_newline

    push rax
    push rcx

    mov rsi, r15
    lea rdi, [rip + escritor]
    mov rdi, [rdi]
    lea rdx, [rip + vetor]
    mov rdx, [rdx]
    movzx r8, BYTE PTR [rdx + rax]   # vetor[rax]
    mov rdx,r8

    xor rax, rax
    call fprintf

    pop rcx
    pop rax

    inc rbx
    inc r13

    jmp resto

.erro_arquivo:
    mov eax, 1
    jmp .sair

.liberar_imagem:
    mov rdi, [rip + imagem]
    call free
    jmp .leitura

.sair:
   mov rdi, [rip + vetor]
   mov rsp, rbp
   call free
   mov rdi, [rip + arquivo]
   call fclose
   mov rdi, [rip + escritor]
   call fclose
   pop rbp
   mov rax, 0
   ret

.erro:
    xor rax, rax
    mov rsp, rbp
    pop rbp
    ret