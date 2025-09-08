.intel_syntax noprefix
.section .data
modo_leitura: .asciz "r"
formato_int: .asciz "%hhu"
formato_hex: .asciz "%hhx"
formato_char: .asciz "%c"
formato_d: .asciz "%d"
newline: .asciz "\n"

.section .bss
vetor: .quad 0
tamanho: .quad 0
quantidade: .quad 0
imagem: .quad 0
colunas: .quad 0
linhas: .quad 0
quantidade_tmp: .long 0



.section .text
.global main
.extern fopen, fscanf, malloc, fprintf, stdout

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
     mov rdi, r12            # FILE* no rdi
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
    mov rdi, r12
    lea rsi , [rip + formato_int]
    lea rdx, [rip + quantidade]
    call fscanf
    add rsp, 16
    movzx rax, BYTE PTR [rip + quantidade]
    mov [rip + quantidade], rax
    jmp .le_tamanho

.le_tamanho:
    sub rsp, 16
    mov rdi, r12
    lea rsi, [rip + formato_int]
    lea rdx, [rip + tamanho]
    call fscanf
    add rsp, 16
    movzx rax, BYTE PTR [rip + tamanho]
    mov [rip + tamanho], rax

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
    mov rdi, r12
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
    mov rdi, r12
    lea rsi, [rip + formato_int]  # "%hhu"
    lea rdx, [rip + linhas]
    call fscanf
    add rsp, 16
    movzx rax, BYTE PTR [rip + linhas]
    mov [rip + linhas], rax
.le_colunas:
    sub rsp, 16
    mov rdi, r12
    lea rsi, [rip + formato_int]  # "%hhu"
    lea rdx, [rip + colunas]
    call fscanf
    add rsp, 16
    movzx rax, BYTE PTR [rip + colunas]
    mov [rip + colunas], rax
    mov rsp,rbp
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
.loop_imagem:
    cmp rcx, QWORD PTR [rip + tamanho]
    jge .fim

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

    push rax
    push rcx

    lea rdi, [rip + formato_char]

    lea rdx, [rip + vetor]
    mov rdx, [rdx]
    movzx rsi, BYTE PTR [rdx + rax]   # vetor[rax]

    xor rax, rax

    cmp r13, QWORD PTR [rip + colunas]
    jge pular

    call printf

    pop rcx
    pop rax
    inc rbx
    inc r13
    jmp .print_loop

.print_newline:
    inc rcx
    jmp .loop_imagem

.fim:
    mov rsp, rbp
    pop rbp
    mov eax, 0
    ret

pular:
    mov r15, rdi

    lea rdi, [rip + newline]
    xor rsi, rsi
    xor rax, rax
    call printf

    xor r13, r13

    pop rcx
    pop rax

    jmp resto

resto:
    cmp rbx, r14
    jge .print_newline

    push rax
    push rcx

    mov rdi, r15

    lea rdx, [rip + vetor]
    mov rdx, [rdx]
    movzx rsi, BYTE PTR [rdx + rax]   # vetor[rax]

    xor rax, rax
    call printf

    pop rcx
    pop rax

    inc rbx
    inc r13

    jmp resto

.erro_arquivo:
    mov eax, 1
    jmp .sair



.sair:
    mov rsp, rbp
    pop rbp
    ret

.erro:
    xor rax, rax
    mov rsp, rbp
    pop rbp
    ret