.intel_syntax noprefix
.section .data
# Tabela ASCII com 16 níveis de brilho do mais escuro (índice 0) ao mais claro (índice 15)
ascii_table:
    .asciz "@%#WM&8o*+=-:.  "

format_char:
    .asciz "%c"
format_nl:
    .asciz "\n"

# Imagem 4x2 com pixels de 4 bits (valores de 0 a 15)
# Cada byte representa dois pixels (high nibble, low nibble)
image:
    .byte 0x10  # pixel 1: 1, pixel 2: 0
    .byte 0x32  # pixel 3: 3, pixel 4: 2
    .byte 0xA4  # pixel 5: 10, pixel 6: 4
    .byte 0xF5  # pixel 7: 15, pixel 8: 5

.section .text
.global main
.extern printf

main:
    push rbp

    lea rbx, [rip + image]         # ponteiro para a imagem
    lea rdi, [rip + ascii_table]  # ponteiro para tabela ascii

    mov rcx, 2                    # 4 bytes = 8 pixels (2 por byte)
.loop_pixels:
    movzx eax, byte ptr [rbx]     # carrega 1 byte (2 pixels)

    # pixel alto (high nibble)
    mov edx, eax
    shr edx, 4                    # move para os 4 bits mais baixos
    movzx esi, byte ptr [rdi + rdx]  # caractere ASCII
    lea rdi, [rip + format_char]
    xor eax, eax
    call printf

    # pixel baixo (low nibble)
    and eax, 0xF
    movzx esi, byte ptr [rdi + rax]  # caractere ASCII
    lea rdi, [rip + format_char]
    xor eax, eax
    call printf

    add rbx, 1                    # próximo byte
    loop .loop_pixels

    lea rdi, [rip + format_nl]
    xor eax, eax
    call printf

    pop rbp
    mov eax, 0
    ret
