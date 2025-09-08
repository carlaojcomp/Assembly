.intel_syntax noprefix
.text
.global funcao       # torna a função visível para linker
extern fopen
extern fclose


sum:
    MOV eax, edi    # copia primeiro argumento (a) para eax
    ADD eax, esi    # soma segundo argumento (b) a eax
    RET

fatorial:
         CMP RDI, 1
         JLE retorno
         MOV RDX, RDI
         DEC RDI
         PUSH RDX
         PUSH RDI
         CALL fatorial
         POP RDI
         POP RDX
         MUL RDX
         RET
retorno:
        MOV RAX,1
        RET

funcao:
        MOV RBX, 15
        CALL fumcao
        MOV RAX, RBX
        RET
fumcao:
       PUSH RBX
       MOV RBX, 11
       ADD RBX, 20
       POP RBX
       RET

