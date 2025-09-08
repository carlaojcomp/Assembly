#include <iostream>
#include <vector>
#include <unistd.h>
#include <unordered_map>
#include <stdio.h>
#include <string>
#include <cstring>
#include <fstream>
#include <sstream>
#include <sys/mman.h>
#include <stdint.h>
#include <iomanip>  // Para usar manipuladores de formatação (como hex)
using namespace std;
unordered_map<uint32_t, string> tabela;
int32_t registradores[16]={0};
uint32_t memoria[64] = {
        0x00000D00,  // 0x00 0x00 0x0D 0x00
        0x01120000,  // 0x01 0x12 0x00 0x00
        0x02340000,  // 0x02 0x34 0x00 0x00
        0x03560000,  // 0x03 0x56 0x00 0x00
        0x04780000,  // 0x04 0x78 0x00 0x00
        0x05000000,  // 0x05 0x00 0x00 0x00
        0x0600E4FF,  // 0x06 0x00 0xE4 0xFF
        0x0700DFFF,  // 0x07 0x00 0xDF 0xFF
        0x08000000,  // 0x08 0x00 0x00 0x00
        0x099A0000,  // 0x09 0x9A 0x00 0x00
        0x0ABC0000,  // 0x0A 0xBC 0x00 0x00
        0x0BDE0000,  // 0x0B 0xDE 0x00 0x00
        0x0CF00000,  // 0x0C 0xF0 0x00 0x00
        0x0D120000,  // 0x0D 0x12 0x00 0x00
        0x0E300003,  // 0x0E 0x30 0x00 0x03
        0x0F30000F,  // 0x0F 0x30 0x00 0x0F
        0x0500BC00,  // 0x05 0x00 0xBC 0x00 (índice 16)
        0x78563412,  // 0x78 0x56 0x34 0x12 (índice 17)
        0x39300000   // 0x39 0x30 0x00 0x00 (índice 18)
};
uint16_t offset = 0;
uint8_t flags[3] ={0};
uint32_t ponteiro = 0;
uint32_t i0=0;
uint32_t i1=0;
uint32_t i2=0;
uint32_t i3=0;
uint32_t i4=0;
uint32_t i5=0;
uint32_t i6=0;
uint32_t i7=0;
uint32_t i8=0;
uint32_t i9=0;
uint32_t iA=0;
uint32_t iB=0;
uint32_t iC=0;
uint32_t iD=0;
uint32_t iE=0;
uint32_t iF=0;
uint32_t pc = 0;
uint32_t length = sysconf(_SC_PAGE_SIZE);
typedef void (*JitFunc)(int32_t* base, uint8_t offset,uint32_t* pc, uint32_t* opcodes);
typedef void (*MovReg)(int32_t* base, uint8_t src_offset, uint8_t dest_offset,uint32_t* pc, uint32_t* opcodes);
typedef void (*MovMem)(int32_t* registradores, uint8_t offset, uint32_t* memoria, uint32_t* pc, uint32_t* opcodes);
typedef void (*JmpPcFunc)(uint32_t* pc, int32_t numSinal,uint32_t* opcodes);
typedef void (*JmpCondFunc)(uint32_t* pc, int32_t numSinal, uint8_t flag,uint32_t* opcodes);
typedef void (*MovImediatoFunc)(int32_t* base, uint8_t offset, uint32_t* pc, uint32_t* opcodes);
typedef void (*Comparar)(int32_t* base, uint8_t src_offset, uint8_t dest_offset,uint8_t* flags,uint32_t* pc, uint32_t* opcodes);
static int32_t extender(uint16_t valor) {
    return (int32_t)(int16_t)valor;
}
void* endereco = static_cast<void*>(&registradores);
uint32_t inverterBytes(uint32_t valor) {
    // Separa os 4 bytes do valor original
    uint8_t b1 = (valor >> 24) & 0xFF; // byte mais significativo
    uint8_t b2 = (valor >> 16) & 0xFF;
    uint8_t b3 = (valor >> 8) & 0xFF;
    uint8_t b4 = valor & 0xFF;         // byte menos significativo

    // Remonta com os bytes na ordem invertida
    uint32_t invertido = (b4 << 24) | (b3 << 16) | (b2 << 8) | b1;
    return invertido;
}

void traduzir(uint32_t byte){
    uint8_t byte1 = (byte >> 24) & 0xFF;
    uint8_t byte2 = (byte >> 16) & 0xFF;
    uint8_t byte3 = (byte >> 8) & 0xFF;
    uint8_t byte4 = byte & 0xFF;
    uint8_t registrador = ((byte2 & 0x0F) << 4) | ((byte2 & 0xF0) >> 4);
    uint16_t numero = (byte4 << 8) | byte3;
    uint8_t bits = byte4 & 0x1F;
    uint8_t r1,r2;
    r1 = (byte2 >> 4) & 0x0F;  // Nibble mais significativo (4 bits superiores)
    r2 = byte2 & 0x0F;
    uint32_t rInverso = inverterBytes(memoria[registradores[r2]]);
    uint32_t kInverso = inverterBytes(registradores[r2]);
    switch (byte1) {
        case 0x00: {
            uint8_t executavel[] = {0xC7, 0x04, 0xB7, byte3, byte4, 0x00, 0x00, 0x90,  // [0–7] (8 bytes)
                                    0x83, 0x02, 0x01, 0x83, 0x01, 0x01, 0x90, 0xC3,    // [8–15] (8 bytes)
                                      };

            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            JitFunc func = reinterpret_cast<JitFunc>(buf);
            func(registradores, registrador, &pc, &i0);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", registrador, registradores[registrador]);

            // Libera memória JIT
            munmap(exec_mem, length);
            break;
        }
        case 0x01: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] = {  0x8B, 0x04, 0xB7,             // mov eax, [rdi + rsi*4]
                                      0x89, 0x04, 0x97,             // mov [rdi + rdx*4], eax
                                      0x90, 0x90,                   // NOPs
                                      0x83, 0x01, 0x01, 0x41,0x83,0x00,0x01,0xC3};

            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            MovReg func = (MovReg)buf;
            func(registradores, r2,r1, &pc, &i1);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", r1, registradores[r1]);

            // Libera memória JIT
            munmap(exec_mem, length);

            break;
        }
        case 0x02: {
            uint8_t byter1 = (rInverso >> 24) & 0xFF;
            uint8_t byter2 = (rInverso >> 16) & 0xFF;
            uint8_t byter3 = (rInverso >> 8) & 0xFF;
            uint8_t byter4 = rInverso & 0xFF;
            uint8_t executavel[] = {
                    0xC7, 0x04, 0xB7, byter4, byter3, byter2, byter1, 0x90,   // mov dword ptr [rdi + rsi*4], im32
                    0x83, 0x02, 0x01,                                    // add dword ptr [rdx], 1
                    0x83, 0x01, 0x01,                                    // add dword ptr [rcx], 1
                    0x90,
                    0xC3
            };
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->"
                 << "R"  << (int)r1 << " ="
                 << " MEM[R" << (int)r2 << "]"<< endl;

            MovImediatoFunc func = (MovImediatoFunc)buf;
            func(registradores, r1, &pc, &i2);

            // Libera memória JIT
            munmap(exec_mem, length);

            break;
        }
        case 0x03: {
            uint8_t bytem1 = (kInverso >> 24) & 0xFF;
            uint8_t bytem2 = (kInverso >> 16) & 0xFF;
            uint8_t bytem3 = (kInverso >> 8) & 0xFF;
            uint8_t bytem4 = kInverso & 0xFF;
            uint8_t executavel[] = {
                    // mov eax, [rdi + rsi*4]  ; eax = registradores[r1]
                    0x8B, 0x04, 0xB7,                // mov eax, [rdi + rsi*4]
                    0x90, 0x90, 0x90, 0x90, 0x90,    // NOPs para alinhamento

                    0xC7, 0x04, 0x82,                // mov dword ptr [rdx + rax*4], imm32
                    bytem4, bytem3, bytem2, bytem1,       // mInverso (little-endian)
                    0x90,

                    0x83, 0x01, 0x01,                     // add dword ptr [rcx], 1 (incrementa pc, opcional)
                    0x41, 0x83, 0x00, 0x01,               // add dword ptr [rdx], 1 (incrementa ponteiro)
                    0xC3
            };
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));
            //memoria[registradores[r1]] = kInverso;
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->"
                 << "MEM[R"  << (int)r1 << "]"
                 << " ="
                 << " R" << (int)r2 << endl;


            MovMem func = (MovMem)buf;
            func(registradores, r1, memoria, &pc, &i3);
            // Libera memória JIT
            munmap(exec_mem, length);

            break;
        }
        case 0x04: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] = {
                    // mov eax, [rdi + rsi*4] ; eax = registradores[r1]
                    0x8B, 0x04, 0xB7,                      // [0–2]
                    0x90, 0x90, 0x90, 0x90, 0x90,          // [3–7] padding

                    // cmp eax, [rdi + rdx*4] ; cmp eax, registradores[r2]
                    0x3B, 0x04, 0x97,                      // [8–10]
                    0x90, 0x90, 0x90, 0x90, 0x90,          // [11–15] padding

                    // setg al -> flags[0]
                    0x0F, 0x9F, 0xC0,                      // [16–18] setg al
                    0x88, 0x01,                            // [19–20] mov [rcx], al
                    0x90, 0x90, 0x90,                      // [21–23]

                    // setl al -> flags[1]
                    0x0F, 0x9C, 0xC0,                      // [24–26] setl al
                    0x88, 0x41, 0x01,                      // [27–29] mov [rcx + 1], al
                    0x90, 0x90,                            // [30–31]

                    // sete al -> flags[2]
                    0x0F, 0x94, 0xC0,                      // [32–34] sete al
                    0x88, 0x41, 0x02,                      // [35–37] mov [rcx + 2], al
                    0x90,  0x90,                                // [38] ret
                    0x41,0x83,0x00,0x01,0x90,0x90,0x90,0x90,// [39–41] padding
                    0x41,0x83,0x01,0x01,0x90,0x90,0x90,0xC3
            };

            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->"
                 << " R" <<(int)r1
                 << " <-> R"<< (int)r2 << endl;
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            Comparar func = (Comparar)buf;
            func(registradores, r2,r1,flags,&pc,&i4);

            munmap(exec_mem, length);
            break;
        }
        case 0x05: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            int32_t numSinal = extender(numero);
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->JMP_"
                 << "0x" << hex << setw(8) << setfill('0') << (4*pc) + 4 + (numSinal) << endl;
            uint8_t executavel[] = {
                    // mov eax, [rdi]              ; eax = *pc
                    0x8B, 0x07,                         // [0–1]// [2–7] NOPs para alinhamento 8 bytes

                    // add eax, 1                  ; eax += 1
                    0x83, 0xC0, 0x01,                  // [8–10]
                    0x90, 0x90, 0x90,// [11–15]

                    // add eax, esi                ; eax += numSinal
                    0x03, 0xC6,

                    // mov [rdi], eax              ; *pc = eax
                    0x89, 0x07, 0x83,0x02,0x01,                        // [24–25]
                    0xC3};            // [35–37]

            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            memcpy(buf, executavel, sizeof(executavel));

            JmpPcFunc func = (JmpPcFunc)buf;
            func(&pc,(numSinal)/4, &i5);
            munmap(exec_mem, length);
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << " Novo PC" << endl;
            break;
        }
        case 0x06: {
            int32_t numSinal = extender(numero);
            uint8_t executavel[] = {
                    // mov eax, [rdi]               ; eax = *pc

                    0x83, 0x01, 0x01,
                    0x8B, 0x07,                         // [0–1]
                    0x90, 0x90, 0x90, // [2–7] alinhamento

                    // add eax, 1                   ; eax += 1
                    0x83, 0xC0, 0x01,                  // [8–10]
                    0x90, 0x90, 0x90, 0x90, 0x90,      // [11–15]

                    // test dl, dl                  ; verifica se flag == 0
                    0x84, 0xD2,                        // [16–17]
                    0x75, 0x05,                        // [18–19] jne +5 (se flag != 0, salta para add eax, esi)
                    0x89, 0x07,                        // [20–21] mov [rdi], eax
                    0xC3,                              // [22]    ret
                    0x90, 0x90,                        // [23–24] alinhamento

                    // add eax, esi                 ; eax += numSinal
                    0x03, 0xC6,                        // [25–26]
                    0x89, 0x07,                        // [27–28] mov [rdi], eax
                    0xC3,                              // [29]    ret
                    0x90, 0x90            // [30–33] alinhamento final
            };
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->JG_"
                 <<"0x" << hex << setw(8) << setfill('0') << (4*pc) + 4 + (numSinal) << endl;
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            JmpCondFunc func = (JmpCondFunc)buf;
            func(&pc,(numSinal)/4,flags[0],&i6);

            munmap(exec_mem, length);

            break;
        }
        case 0x07: {
            int32_t numSinal = extender(numero);
            uint8_t executavel[] = {
                    // mov eax, [rdi]               ; eax = *pc

                    0x83, 0x01, 0x01,
                    0x8B, 0x07,                         // [0–1]
                    0x90, 0x90, 0x90, // [2–7] alinhamento

                    // add eax, 1                   ; eax += 1
                    0x83, 0xC0, 0x01,                  // [8–10]
                    0x90, 0x90, 0x90, 0x90, 0x90,      // [11–15]

                    // test dl, dl                  ; verifica se flag == 0
                    0x84, 0xD2,                        // [16–17]
                    0x75, 0x05,                        // [18–19] jne +5 (se flag != 0, salta para add eax, esi)
                    0x89, 0x07,                        // [20–21] mov [rdi], eax
                    0xC3,                              // [22]    ret
                    0x90, 0x90,                        // [23–24] alinhamento

                    // add eax, esi                 ; eax += numSinal
                    0x03, 0xC6,                        // [25–26]
                    0x89, 0x07,                        // [27–28] mov [rdi], eax
                    0xC3,                              // [29]    ret
                    0x90, 0x90            // [30–33] alinhamento final
            };
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->JL_"
                 <<"0x" << hex << setw(8) << setfill('0') << (4*pc) + 4 + (numSinal) << endl;
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            JmpCondFunc func = (JmpCondFunc)buf;
            func(&pc,(numSinal)/4,flags[1],&i7);

            munmap(exec_mem, length);
            break;
        }
        case 0x08: {
            int32_t numSinal = extender(numero);
            uint8_t executavel[] = {
                    // mov eax, [rdi]               ; eax = *pc
                    0x83, 0x01, 0x01,
                    0x8B, 0x07,                         // [0–1]
                    0x90, 0x90, 0x90, // [2–7] alinhamento

                    // add eax, 1                   ; eax += 1
                    0x83, 0xC0, 0x01,                  // [8–10]
                    0x90, 0x90, 0x90, 0x90, 0x90,      // [11–15]

                    // test dl, dl                  ; verifica se flag == 0
                    0x84, 0xD2,                        // [16–17]
                    0x75, 0x05,                        // [18–19] jne +5 (se flag != 0, salta para add eax, esi)
                    0x89, 0x07,                        // [20–21] mov [rdi], eax
                    0xC3,                              // [22]    ret
                    0x90, 0x90,                        // [23–24] alinhamento

                    // add eax, esi                 ; eax += numSinal
                    0x03, 0xC6,                        // [25–26]
                    0x89, 0x07,                        // [27–28] mov [rdi], eax
                    0xC3,                              // [29]    ret
                    0x90, 0x90            // [30–33] alinhamento final
            };
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->JE_"
                 <<"0x" << hex << setw(8) << setfill('0') << (4*pc) + 4 + (numSinal) << endl;
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            JmpCondFunc func = (JmpCondFunc)buf;
            func(&pc,(numSinal)/4,flags[2],&i8);

            munmap(exec_mem, length);
            break;
        }
        case 0x09: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] = {0x8B,0x04,0xB7,0x01,0x04,0x97,0x90,0x90,
                                    0x83, 0x01, 0x01, 0x41,0x83,0x00,0x01,0xC3 };

            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            MovReg func = (MovReg)buf;
            func(registradores, r2,r1,&pc, &i9);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", r1, registradores[r1]);

            // Libera memória JIT
            munmap(exec_mem, length);
            break;
        }
        case 0x0A: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] = {0x8B,0x04,0xB7,0x29,0x04,0x97,0x90,0x90,
                                    0x83, 0x01, 0x01, 0x41,0x83,0x00,0x01,0xC3};
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            MovReg func = (MovReg)buf;
            func(registradores, r2,r1,&pc,&iA);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", r1, registradores[r1]);

            // Libera memória JIT
            munmap(exec_mem, length);
            break;
        }
        case 0x0B: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] = {0x8B,0x04,0xB7,0x21,0x04,0x97,0x90,0x90,
                                    0x83, 0x01, 0x01, 0x41,0x83,0x00,0x01,0xC3 };
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            MovReg func = (MovReg)buf;
            func(registradores, r2,r1,&pc,&iB);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", r1, registradores[r1]);

            // Libera memória JIT
            munmap(exec_mem, length);
            break;
        }
        case 0x0C: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] = {0x8B,0x04,0xB7,0x09,0x04,0x97,0x90,0x90,
                                    0x83, 0x01, 0x01, 0x41,0x83,0x00,0x01,0xC3 };
            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            MovReg func = (MovReg)buf;
            func(registradores, r2,r1,&pc,&iC);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", r1, registradores[r1]);

            // Libera memória JIT
            munmap(exec_mem, length);
            break;
        }
        case 0x0D: {
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS,
                                  -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return ;
            }
            uint8_t executavel[] ={0x8B,0x04,0xB7,0x31,0x04,0x97,0x90,0x90,
                                   0x83, 0x01, 0x01, 0x41,0x83,0x00,0x01,0xC3            // add dword ptr [rcx], 1
                                   };

            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            // 2. Copiar o código para a memória alocada
            memcpy(buf, executavel, sizeof(executavel));

            MovReg func = (MovReg)buf;
            func(registradores, r2,r1,&pc,&iD);

            // Verifica valor escrito
            printf("R%hhu = %hx\n", r1, registradores[r1]);

            // Libera memória JIT
            munmap(exec_mem, length);
            break;
        }
        case 0x0E: {
            uint8_t executavel[] = {0xC1,0x24,0xB7,bits,0x90,0x90,0x90,0x90,
                                    0x83, 0x02, 0x01, 0x83, 0x01, 0x01, 0x90, 0xC3,    // [8–15] (8 bytes)
                                    };


// mmap + verificação
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return;
            }

            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            memcpy(buf, executavel, sizeof(executavel));


            JitFunc func = (JitFunc)buf;
            func(registradores, registrador,&pc,&iE);
            printf("R%hhu = 0x%08x\n", registrador, registradores[registrador]);


            munmap(exec_mem, length);

            break;
        }
        case 0x0F: {
            uint8_t executavel[] = {0xC1,0x2C,0xB7,bits,0x90,0x90,0x90,0x90,
                                    0x83, 0x02, 0x01, 0x83, 0x01, 0x01, 0x90, 0xC3,    // [8–15] (8 bytes)
                                    };

// mmap + verificação
            void *exec_mem = mmap(NULL, length,
                                  PROT_READ | PROT_WRITE | PROT_EXEC,
                                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (exec_mem == MAP_FAILED) {
                perror("mmap");
                return;
            }

            uint8_t* buf = reinterpret_cast<uint8_t*>(exec_mem);
            memcpy(buf, executavel, sizeof(executavel));


            JitFunc func = (JitFunc)buf;
            func(registradores, registrador,&pc,&iF);
            printf("R%hhu = 0x%08x\n", registrador, registradores[registrador]);


            munmap(exec_mem, length);
            break;
        }
        default:
            break;
    }
    }

int main(int argc, char *argv[]) {

    for (int i=0; i<16;i++){
        registradores[i] = 0;
    }

    /*if (argc != 3) {
        cerr << "Uso: " << argv[0] << " <arquivo_entrada> <arquivo_saida>" << endl;
        return 1;
    }

    // Abrir o arquivo de entrada
    ifstream inputFile(argv[1]);
    if (!inputFile) {
        cerr << "Erro ao abrir o arquivo de entrada!" << endl;
        return 1;
    }

    // Abrir o arquivo de saída
    ofstream outputFile(argv[2]);
    if (!outputFile) {
        cerr << "Erro ao abrir o arquivo de saída!" << endl;
        return 1;
    }

    string line;
    int i = 0;
    // Ler cada linha do arquivo de entrada
    while (getline(inputFile, line)) {
        // Criar um stream de string para separar os bytes
        stringstream ss(line);
        uint8_t byte1, byte2, byte3, byte4;

        // Ler os bytes da linha
        ss >> hex >> byte1 >> byte2 >> byte3 >> byte4;

        // Concatenar os bytes para formar um uint32_t
        uint32_t concatenado = (byte1 << 24) | (byte2 << 16) | (byte3 << 8) | byte4;

        // Inserir o valor concatenado no vetor memória
        memoria[i] = concatenado;
        i++;
    }*/

    // Traduzir o primeiro valor de memória
    while(pc<64) {
        traduzir(memoria[pc]);
    }
    cout << "0x" << hex << setw(8) << setfill('0') << 4 * pc << "->EXIT" << endl;
    cout << "Estado Final do Registradores: " << endl;
    for(int i = 0; i<16;i++){
        cout <<"R"<<dec<<i <<": "
        << hex << registradores[i]<< " ";
    }
    cout << endl;
    cout << "Execuções das Instruções: " << endl;
    std::cout << "i0 = " << i0 << std::endl;
    std::cout << "i1 = " << i1 << std::endl;
    std::cout << "i2 = " << i2 << std::endl;
    std::cout << "i3 = " << i3 << std::endl;
    std::cout << "i4 = " << i4 << std::endl;
    std::cout << "i5 = " << i5 << std::endl;
    std::cout << "i6 = " << i6 << std::endl;
    std::cout << "i7 = " << i7 << std::endl;
    std::cout << "i8 = " << i8 << std::endl;
    std::cout << "i9 = " << i9 << std::endl;
    std::cout << "iA = " << iA << std::endl;
    std::cout << "iB = " << iB << std::endl;
    std::cout << "iC = " << iC << std::endl;
    std::cout << "iD = " << iD << std::endl;
    std::cout << "iE = " << iE << std::endl;
    std::cout << "iF = " << iF << std::endl;
    // Fechar os arquivos
    //inputFile.close();
    //outputFile.close();


/*
    size_t pagesize = sysconf(_SC_PAGESIZE);
    void* code = mmap(NULL, pagesize,
                      PROT_WRITE | PROT_READ | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (code == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    uint8_t* buf = reinterpret_cast<uint8_t*>(code);

    // Gerar as instruções:
    // mov dword ptr [rdi + rsi], 0x12345678
    // ret
    //
    // Em bytes (usando RDI como base, RSI como offset):
    //
    // C7 04 37 78 56 34 12  => mov dword ptr [rdi + rsi], 0x12345678
    // C3                    => ret
    //
    // [ModR/M: 0x04] [SIB: 0x37] [Imediato: 78 56 34 12]
    uint8_t code_bytes[] = {
            0xC7, 0x04, 0xB7,             // mov dword ptr [rdi + rsi], ...
            0x78, 0x56, 0x34, 0x12,       // ... 0x12345678 (little endian)
            0xC3                          // ret
    };
    memcpy(buf, code_bytes, sizeof(code_bytes));

    // Vetor para teste
    uint32_t memoria[64] = {};
    uint8_t offset = 8;

    // Chama o código gerado
    JitFunc func = (JitFunc)buf;
    func(memoria, offset);

    // Verifica o valor escrito
    uint32_t* valor = (uint32_t*)(memoria + offset);
    std::cout << "Valor escrito: 0x" << std::hex << *valor << std::endl;

    // Libera a memória
    munmap(code, pagesize);*/

    return 0;
}

