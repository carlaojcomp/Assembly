#include <iostream>
#include <string>
#include <sstream>
#include <cctype>
#include <chrono>
#include <atomic>
#include <stdint.h>
#include <thread>
#include <vector>

using namespace std;
static uint32_t ri = 0;
atomic<bool> senha_encontrada(false);
void hsrand(uint32_t seed) {
    ri = seed;
}
// Função que simula o cálculo do hash (substitua por um hash real)
uint8_t hrand() {
    // Calculando próximo número
    ri = (1103515245 * ri) + 12345;
    // Selecionando 8 bits mais significativos
    return ri >> 24;
}
uint64_t MAO_64(uint8_t* hash, string senha) {
    // Declarando variáveis auxiliares
    uint32_t i, n = senha.size(), nr = 32, seed = 0;
    uint64_t hash64 = 0;
    // Geração da semente a partir da senha
    for(i = 0; i < n; i++)
        seed = (seed << 8) | ((seed >> 24) ^ senha[i]);
    // Semente dos números pseudo-aleatórios
    hsrand(seed);
    // Executando rodadas sobre os bytes do hash
    for(i = 0; i < nr; i++)
        hash[i & 0b111] = hash[i & 0b111] ^ hrand();
    for (int i = 0; i < 8; i++) {
        hash64 = (hash64 << 8) | hash[i];  // Desloca para a esquerda e adiciona o byte
    }
    return hash64;
}
// Função para converter um número em base 62 para a senha correspondente
string numero_para_senha(int numero, int comprimento) {
    string caracteres = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    string senha = "";

    for (int i = 0; i < comprimento; ++i) {
        senha = caracteres[numero % 62] + senha;  // Adiciona o caractere correspondente
        numero /= 62;
    }

    return senha;
}

// Função para realizar o ataque por força bruta em um intervalo
void ataque_forca_bruta_parte(uint64_t hash_alvo, string caracteres, int start, int end, int thread_id) {
    auto start_time = chrono::high_resolution_clock::now();  // Marca o tempo de início da thread

    for (int i = start; i < end; ++i) {
        if (senha_encontrada.load()) break;  // Se a senha já foi encontrada, a thread para

        // Converte o número para uma senha de comprimento fixo
        string senha = numero_para_senha(i, 4);  // Senha de 4 caracteres

        // Calcula o hash da senha
        uint8_t* hash = new uint8_t [8];
        uint64_t hash_tentativa = MAO_64(hash,senha);

        // Compara com o hash alvo
        if (hash_tentativa == hash_alvo) {
            cout << "Senha encontrada pela thread " << thread_id << ": " << senha << endl;
            senha_encontrada.store(true);  // Marca que a senha foi encontrada
            break;
        }
    }

    auto end_time = chrono::high_resolution_clock::now();  // Marca o tempo de término da thread
    chrono::duration<double> duration = end_time - start_time;  // Calcula a duração
    cout << "Thread " << thread_id << " levou " << duration.count() << " segundos para completar." << endl;
}

int main() {
    // Exemplo de hash alvo (um hash pré-calculado que você quer descobrir a senha)
    uint8_t* hash = new uint8_t [8];
    uint64_t hash_alvo = MAO_64(hash,"Ab12");  // Exemplo de senha, substitua pelo valor real de hash

    // Definir o número total de combinações de senhas de 4 caracteres
    int total_combinacoes = 62*62*62*62;

    // Dividir o espaço de busca em 4 partes (para 4 threads)
    int parte = total_combinacoes / 4;

    // Criar 4 threads para processar diferentes partes do espaço de busca
    vector<thread> threads;

    for (int i = 0; i < 4; ++i) {
        int start = i * parte;
        int end = (i == 3) ? total_combinacoes : (i + 1) * parte;
        threads.push_back(thread(ataque_forca_bruta_parte, hash_alvo, "", start, end, i + 1));
    }

    // Espera todas as threads terminarem
    for (auto &t : threads) {
        t.join();
    }

    return 0;
}