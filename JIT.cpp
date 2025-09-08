#include <stdio.h>
#include <unistd.h>
#include <cstring>
#include <sys/mman.h>
#include <stdint.h>

typedef int64_t (*JitFunc)(int32_t* registradores, uint32_t* instrucoes,uint8_t* memoria, uint32_t* flags);
static int32_t extender(uint16_t valor) {
    return (int32_t)(int16_t)valor;
}
int pc_to_index(int pc) {
    return pc / 4;
}
uint32_t flags = 0;
int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s arquivo_entrada.txt arquivo_saida.txt\n", argv[0]);
        return 1;
    }

    FILE *entrada = fopen(argv[1], "r");
    if (!entrada) {
        perror("Erro ao abrir o arquivo de entrada");
        return 1;
    }

    FILE *saida = fopen(argv[2], "w+");
    if (!saida) {
        perror("Erro ao abrir o arquivo de saída");
        fclose(entrada);
        return 1;
    }
    uint8_t memoria[256] = {0};
    int h = 0;
    while (h < 256 && fscanf(entrada, "%hhx", &memoria[h]) == 1) {
        h++;
    }
    uint32_t pc = 0;
    int64_t retorno = 0;
    int32_t registradores[16]={0};
    int16_t offset = 0;
    uint32_t instrucoes[16] ={0};
    uint32_t length = sysconf(_SC_PAGE_SIZE);
    void *exec_mem = mmap(NULL, length,
                          PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS,
                          -1, 0);
    if (exec_mem == MAP_FAILED) {
        perror("mmap");
        return 1 ;
    }
    mprotect(exec_mem, length, PROT_READ | PROT_WRITE | PROT_EXEC);
    memset(exec_mem, 0x90, length);
    uint8_t* buf = (uint8_t*)(exec_mem);
    int pc_to_offset[64]; // 256/4 = 64 posições possíveis
    for (int i = 0; i < 64; i++) {
        pc_to_offset[i] = -1; // -1 indica que ainda não foi compilado
    }

// Função auxiliar para converter PC em índice


// Primeira passada: compilar todos os blocos sequencialmente
    for (int bloco = 0; bloco < 256; bloco++) {
        int current_pc = bloco * 4; // PC real (0, 4, 8, 12, ...)
        pc_to_offset[pc_to_index(current_pc)] = offset; // Mapeia PC para offset atual

        // Template do bloco JIT (16 bytes)
        uint8_t bloco_template[] = {
                0x90,                           // nop
                0x90,                           // nop
                0x90,                           // nop
                0x90,                           // nop
                0x48, 0xB8,                     // mov rax, imm64
                (uint8_t)(current_pc & 0xFF),            // PC atual (byte baixo)
                (uint8_t)((current_pc >> 8) & 0xFF),     // PC atual (byte alto)
                0x00, 0x00, 0x00, 0x00,         // padding para 64-bit
                0x00, 0x00,
                0xC3,                           // ret
                0x90                            // nop
        };

        memcpy(buf + offset, bloco_template, sizeof(bloco_template));
        offset += sizeof(bloco_template);
    }

// Reset do offset para começar a execução
    offset = 0;
    while(pc<256) {
        int pc_index = pc_to_index(pc);

        // Se já existe código JIT para este PC, usar o offset mapeado
        if (pc_index < 64 && pc_to_offset[pc_index] != -1) {
            offset = pc_to_offset[pc_index];
        } else {
            // Novo PC, mapear para o offset atual
            if (pc_index < 64) {
                pc_to_offset[pc_index] = offset;
            }
        }
        switch (memoria[pc]) {
            case 0x00: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t byte3 = memoria[pc+2];
                uint8_t byte4 = memoria[pc+3];
                uint8_t registrador = ((byte2 & 0x0F) << 4) | ((byte2 & 0xF0) >> 4);
                fprintf(saida, "0x%04X->MOV_R%u=0x%08X\n", pc, registrador,registradores[registrador]);
                uint8_t executavel[] = {0xC7, 0x47, (uint8_t)(4*registrador), byte3, byte4, 0x00, 0x00,  0xFF,
                                        0x46,(uint8_t)(memoria[pc]), 0x90, 0x90, 0x90,0x90,0x90,0x90   // [8–15] (8 bytes)
                };
                pc_to_offset[pc] = offset;
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = JitFunc(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x01: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->MOV_R%u=R%u=0x%08X\n", pc, r1, r2, registradores[r2]);
                uint8_t executavel[] = {0x8B, 0x47, (uint8_t)(4*r2),             // mov eax, [rdi + rsi*4]
                                        0x89, 0x47, (uint8_t)(4*r1),             // mov [rdi + rdx*4], eax
                                        0xFF,0x46,(uint8_t)(4*memoria[pc]), 0x90,
                                        0x90, 0x90,0x90,0x90,0x90,0x90};
                pc_to_offset[pc_index] = offset;
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x02: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->MOV_R%u=MEM[0x%02X,0x%02X,0x%02X,0x%02X]=[0x%02X,0x%02X,0x%02X,0x%02X]\n",
                        pc, r1,
                        (uint8_t)registradores[r2], (uint8_t)registradores[r2]+1, (uint8_t)registradores[r2]+2, (uint8_t)registradores[r2]+3,
                        (uint8_t)memoria[registradores[r2]],  (uint8_t)memoria[registradores[r2]+1],  (uint8_t)memoria[registradores[r2]+2], (uint8_t)memoria[registradores[r2]+3]);
                uint8_t executavel[] = {
                        0x8B, 0x47, (uint8_t)(r2*4),     // mov eax, [rdi + r2*4]
                        0x8B, 0x04, 0x02,                // mov eax, [rdx + rax*4]
                        0x89, 0x47, (uint8_t)(r1*4),     // mov [rdi + r1*4], eax
                        0xFF, 0x46, (uint8_t)(4*memoria[pc]),  // inc dword ptr [rsi + byte1*4]
                        0x90,0x90,0x90,0x90
                };
                pc_to_offset[pc_index] = offset;
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x03: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                int32_t val = registradores[r2];
                uint8_t mb1 = (val >> 24) & 0xFF;
                uint8_t mb2 = (val >> 16) & 0xFF;
                uint8_t mb3 = (val >> 8) & 0xFF;
                uint8_t mb4 = val & 0xFF;
                fprintf(saida, "0x%04X->MOV_MEM[0x%02X,0x%02X,0x%02X,0x%02X]=R%u=[0x%02X,0x%02X,0x%02X,0x%02X]\n",
                        pc,
                        (uint8_t)registradores[r1], (uint8_t)registradores[r1]+1, (uint8_t)registradores[r1]+2, (uint8_t)registradores[r1]+3,
                        r2,
                        mb1, mb2, mb3, mb4);
                uint8_t executavel[] = {
                        0x8B, 0x47, (uint8_t)(r1*4),        // mov eax, [rdi + r1*4]
                        0x57,                               // push rdi
                        0x8B, 0x7F, (uint8_t)(r2*4),        // mov edi, [rdi + r2*4]
                        0x0F, 0xCF,
                        0x89, 0x3C, 0x02,                   // mov [rdx + rax*4], edi
                        0x5F,                               // pop rdi
                        0xFF, 0x46, (uint8_t)(4*memoria[pc]),     // inc [rsi + byte1*4]
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x04: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                uint8_t executavel[] = {
                        0x8B, 0x47, (uint8_t)(r1*4),     // mov eax, [rdi + r1*4]
                        0x3B, 0x47, (uint8_t)(r2*4),     // cmp eax, [rdi + r2*4]
                        0x9C,  0x58,                          // pushf e pop rax
                        0x48, 0x89, 0x01,                     // mov [rcx], rax
                        0xFF, 0x46, (uint8_t)(4*memoria[pc]),  // inc DWORD PTR [rsi + byte1*4]
                        0x90,0x90
                };
                memcpy(buf+offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf+offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                int ZF = (flags & 0x40) ? 1 : 0;
                int SF = (flags & 0x80) ? 1 : 0;
                int OF = (flags & 0x800) ? 1 : 0;
                int E = ZF;                    // Equal: ZF = 1
                int L = SF ^ OF;               // Less: SF ≠ OF
                int G = !(ZF || (SF ^ OF));
                fprintf(saida, "0x%04X->CMP_R%u<=>R%u(G=%d,L=%d,E=%d)\n",
                        pc, r1, r2, G, L,E);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x05: {
                uint8_t byte3 = memoria[pc+2];
                uint8_t byte4 = memoria[pc+3];
                uint16_t numero = (byte4 << 8) | byte3;
                int32_t numSinal = extender(numero);
                int32_t destino_memoria = (pc) + 4 + (numSinal);
                int32_t endereco_destino = 4 * destino_memoria;
                int32_t salto = endereco_destino - offset - 16  ;
                uint8_t s1 = (salto >> 24) & 0xFF;
                uint8_t s2 = (salto >> 16) & 0xFF;
                uint8_t s3 = (salto >> 8) & 0xFF;
                uint8_t s4 = salto & 0xFF;
                fprintf(saida, "0x%04X->JMP_0x%04X\n", pc, destino_memoria);
                if(destino_memoria >= sizeof(memoria) || destino_memoria <0){
                    instrucoes[memoria[pc]]++;
                    pc = destino_memoria;
                    goto fim_execucao;
                }
                uint8_t executavel[] = {
                        0xFF,0x46,(uint8_t)(4*memoria[pc]),
                        0x90,0x90,0x90,
                        0x90,0x90,0xE9,
                        (uint8_t)s4,(uint8_t)s3,(uint8_t)s2,(uint8_t)s1,0x90,0x90,
                        0x90
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x06: {
                uint8_t byte3 = memoria[pc+2];
                uint8_t byte4 = memoria[pc+3];
                uint16_t numero = (byte4 << 8) | byte3;
                int32_t numSinal = extender(numero);
                int32_t destino_memoria = (pc) + 4 + (numSinal);
                int32_t endereco_destino = 4 * destino_memoria;
                int32_t salto = endereco_destino - offset - 16  ;
                uint8_t s1 = (salto >> 24) & 0xFF;
                uint8_t s2 = (salto >> 16) & 0xFF;
                uint8_t s3 = (salto >> 8) & 0xFF;
                uint8_t s4 = salto & 0xFF;
                fprintf(saida, "0x%04X->JG_0x%04X\n", pc, destino_memoria);
                if(destino_memoria >= sizeof(memoria) || destino_memoria <0){
                    instrucoes[memoria[pc]]++;
                    pc = destino_memoria;
                    goto fim_execucao;
                }
                uint8_t executavel[] = {
                        0xFF, 0x46, (uint8_t)(4*memoria[pc]),           // INC [RSI + 4*byte1]
                        0x8B, 0x01,                               // MOV EAX, [RCX] - carrega flags
                        0x50,                               // push rax            ; empilha flags
                        0x9D,                               // popf                ; restaura EFLAGS reais
                        0x0F,0x8F, (uint8_t)s4, (uint8_t)s3, (uint8_t)s2, (uint8_t)s1,               // jmp destino         ; salto incondicional
                        0x90, 0x90,0x90
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x07: {
                uint8_t byte3 = memoria[pc+2];
                uint8_t byte4 = memoria[pc+3];
                uint16_t numero = (byte4 << 8) | byte3;
                int32_t numSinal = extender(numero);
                int32_t destino_memoria = (pc) + 4 + (numSinal);
                int32_t endereco_destino = 4 * destino_memoria;
                int32_t salto = endereco_destino - offset - 16  ;
                uint8_t s1 = (salto >> 24) & 0xFF;
                uint8_t s2 = (salto >> 16) & 0xFF;
                uint8_t s3 = (salto >> 8) & 0xFF;
                uint8_t s4 = salto & 0xFF;
                fprintf(saida, "0x%04X->JL_0x%04X\n", pc, destino_memoria);
                if(destino_memoria >= sizeof(memoria) || destino_memoria <0){
                    instrucoes[memoria[pc]]++;
                    pc = destino_memoria;
                    goto fim_execucao;
                }
                uint8_t executavel[] = {
                        0xFF, 0x46, (uint8_t)(4*memoria[pc]),
                        0x8B, 0x01,                         // mov eax, ecx        ; EAX = RCX (flags salvos)
                        0x50,                               // push rax            ; empilha flags
                        0x9D,                               // popf                ; restaura EFLAGS reais
                        0x0F,0x8C, (uint8_t)s4, (uint8_t)s3, (uint8_t)s2, (uint8_t)s1,               // jmp destino         ; salto incondicional
                        0x90, 0x90,0x90
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x08: {
                uint8_t byte3 = memoria[pc+2];
                uint8_t byte4 = memoria[pc+3];
                uint16_t numero = (byte4 << 8) | byte3;
                int32_t numSinal = extender(numero);
                int32_t destino_memoria = (pc) + 4 + (numSinal);
                int32_t endereco_destino = 4 * destino_memoria;
                int32_t salto = endereco_destino - offset - 16  ;
                uint8_t s1 = (salto >> 24) & 0xFF;
                uint8_t s2 = (salto >> 16) & 0xFF;
                uint8_t s3 = (salto >> 8) & 0xFF;
                uint8_t s4 = salto & 0xFF;
                fprintf(saida, "0x%04X->JE_0x%04X\n", pc, destino_memoria);
                if(destino_memoria >= sizeof(memoria) || destino_memoria <0){
                    instrucoes[memoria[pc]]++;
                    pc = destino_memoria;
                    goto fim_execucao;
                }
                uint8_t executavel[] = {
                        0xFF, 0x46, (uint8_t)(4*memoria[pc]),           // INC [RSI + 4*byte1]
                        0x8B, 0x01,                               // MOV EAX, [RCX] - carrega flags
                        0x50,                               // push rax            ; empilha flags
                        0x9D,                               // popf                ; restaura EFLAGS reais
                        0x0F,0x84, (uint8_t)s4, (uint8_t)s3, (uint8_t)s2, (uint8_t)s1,               // jmp destino         ; salto incondicional
                        0x90, 0x90,0x90
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc )(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x09: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->ADD_R%u+=R%u=0x%08X+0x%08X=", pc, r1, r2, registradores[r1], registradores[r2]);
                uint8_t executavel[] = {0x8B, 0x47, (uint8_t)(4*r2), 0x01, 0x47, (uint8_t)(4*r1),
                                        0xFF,0x46,(uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90};
                // 2. Copiar o código para a memória alocada
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[r1]);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x0A: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->SUB_R%u-=R%u=0x%08X-0x%08X=", pc, r1, r2, registradores[r1], registradores[r2]);
                uint8_t executavel[] = {0x8B, 0x47, (uint8_t)(4*r2), 0x29, 0x47, (uint8_t)(4*r1),
                                        0xFF,0x46,(uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90};
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[r1]);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x0B: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->AND_R%u&=R%u=0x%08X-0x%08X=", pc, r1, r2, registradores[r1], registradores[r2]);
                uint8_t executavel[] = {0x8B, 0x47, (uint8_t)(4*r2), 0x21, 0x47, (uint8_t)(4*r1),
                                        0xFF,0x46,(uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90};
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[r1]);
                pc = retorno;
                offset = pc * 16;
                pc*=4;
                break;
            }
            case 0x0C: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->OR_R%u|=R%u=0x%08X-0x%08X=", pc, r1, r2, registradores[r1], registradores[r2]);
                uint8_t executavel[] = {0x8B, 0x47, (uint8_t)(4*r2), 0x09, 0x47, (uint8_t)(4*r1),
                                        0xFF,0x46,(uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90};
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[r1]);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x0D: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t r1= (byte2 >> 4) & 0x0F,r2 = byte2 & 0x0F;
                fprintf(saida, "0x%04X->XOR_R%u^=R%u=0x%08X-0x%08X=", pc, r1, r2, registradores[r1], registradores[r2]);
                uint8_t executavel[] = {0x8B, 0x47, (uint8_t)(4*r2), 0x31, 0x47, (uint8_t)(4*r1),
                                        0xFF,0x46,(uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc)(buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[r1]);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x0E: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t byte4 = memoria[pc+3];
                uint8_t registrador = ((byte2 & 0x0F) << 4) | ((byte2 & 0xF0) >> 4);
                uint8_t bits = byte4 & 0x1F;
                fprintf(saida, "0x%04X->SAL_R%u<<=%u=0x%08X<<%u=",
                        pc, registrador, bits, registradores[registrador], bits);
                uint8_t executavel[] = {0xC1, 0x67, (uint8_t)(4*registrador),bits, 0xFF,0x46,
                                        (uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90,0x90,0x90   // [8–15] (8 bytes)
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[registrador]);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            case 0x0F: {
                uint8_t byte2 = memoria[pc+1];
                uint8_t byte4 = memoria[pc+3];
                uint8_t registrador = ((byte2 & 0x0F) << 4) | ((byte2 & 0xF0) >> 4);
                uint8_t bits = byte4 & 0x1F;
                fprintf(saida, "0x%04X->SAR_R%u>>=%u=0x%08X>>%u=",
                        pc, registrador, bits, registradores[registrador], bits);
                uint8_t executavel[] = {0xC1, 0x6F, (uint8_t)(4*registrador),bits,0xFF,0x46,
                                        (uint8_t)(4*memoria[pc]),0x90,0x90,0x90,
                                        0x90,0x90,0x90,0x90,0x90,0x90
                };
                memcpy(buf + offset, executavel, sizeof(executavel));
                JitFunc func = (JitFunc) (buf + offset);
                retorno = func(registradores, instrucoes, memoria, &flags);
                fprintf(saida,"0x%08X\n", registradores[registrador]);
                pc = retorno;
                offset+=sizeof(executavel);
                pc*=4;
                break;
            }
            default: {
                goto fim_execucao;
            }
        }
    }
    fim_execucao:
    fprintf(saida, "0x%04X->EXIT\n", pc);
    munmap(exec_mem, length);
    for(int i = 0; i < 16; i++){
        if(i == 15){
            fprintf(saida, "%02X:%d", i, instrucoes[i]);
        }else{
            fprintf(saida, "%02X:%d,", i, instrucoes[i]);
        }
    }
    fprintf(saida, "]\n");

    fprintf(saida, "[");
    for(int i = 0; i < 16; i++){
        if(i == 15){
            fprintf(saida, "R%u=0x%08X]", i, registradores[i]);
        }else{
            fprintf(saida, "R%u=0x%08X,", i, registradores[i]);
        }
    }
    fclose(entrada);
    fclose(saida);
    return 0;
}



