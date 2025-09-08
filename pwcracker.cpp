#include <iostream>
#include <stdint.h>
#include <thread>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <atomic>

using namespace std;
string alfabeto = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
atomic<bool> senha_encontrada(false);
vector <string> combinacoes, combinacoes3D;
vector <uint64_t>  hash_combinacoes;
vector <uint64_t> hash_combinacoes3D;
vector<string> combinacoes4T1, combinacoes4T2, combinacoes4T3, combinacoes4T4;
vector<uint64_t> hash_combinacoes4T1, hash_combinacoes4T2, hash_combinacoes4T3, hash_combinacoes4T4;
string senha = " ";
uint8_t hrand(uint32_t& ri) {
    ri = (1103515245 * ri) + 12345;
    return ri >> 24;
}

uint64_t MAO_64(const string& senha) {
    uint8_t hash[8] = {0};  // agora é seguro e limpo
    uint32_t n = senha.size(), nr = 32, seed = 0;
    uint32_t ri_local; // semente local
    uint64_t hash64 = 0;

    for (uint32_t i = 0; i < n; i++)
        seed = (seed << 8) | ((seed >> 24) ^ senha[i]);

    ri_local = seed;

    for (uint32_t i = 0; i < nr; i++)
        hash[i & 0b111] ^= hrand(ri_local);

    for (int i = 0; i < 8; i++)
        hash64 = (hash64 << 8) | hash[i];

    return hash64;
}

void gerarCombinacoes() {
    // Alfabeto: 26 letras maiúsculas + 26 letras minúsculas + 10 números
    combinacoes.reserve(3844);
    combinacoes3D.reserve(238328);
    combinacoes4T1.reserve(4000000);
    combinacoes4T2.reserve(4000000);
    combinacoes4T3.reserve(4000000);
    combinacoes4T4.reserve(4000000);
    // Gerar todas as combinações de dois caracteres
    for (char c1 : alfabeto) {
        for (char c2 : alfabeto) {
            combinacoes.push_back({c1, c2});
        }
    }
    for(auto& pair : combinacoes){
        hash_combinacoes.push_back(MAO_64(pair));
    }
    for (auto& pair : combinacoes) {
        for (char c : alfabeto) {
            combinacoes3D.push_back(pair + c);
        }
    }
    for(auto& pair : combinacoes3D){
        hash_combinacoes3D.push_back(MAO_64(pair));
    }
}

void gerar4DigitosT1(vector <string> &map){
    for (auto& pair : map) {
        for (int i = 0; i < 15; ++i) {  // Laço iterativo para o alfabeto
            char c = alfabeto[i];  // Acessando o caractere do alfabeto pelo índice
            combinacoes4T1.push_back(pair + c);
        }
    }
    for(auto& pair : combinacoes4T1){
        hash_combinacoes4T1.push_back(MAO_64(pair));
    }
}
void gerar4DigitosT2(vector <string> &map){
    auto start = std::chrono::high_resolution_clock::now();
    for (auto& pair : map) {
        for (int i = 15; i < 31; ++i) {  // Laço iterativo para o alfabeto
            char c = alfabeto[i];  // Acessando o caractere do alfabeto pelo índice
            combinacoes4T2.push_back(pair + c);
        }
    }
    for(auto& pair : combinacoes4T2){
        hash_combinacoes4T2.push_back(MAO_64(pair));
    }
}
void gerar4DigitosT3(vector <string> &map){
    for (auto& pair : map) {
        for (int i = 31; i < 47; ++i) {  // Laço iterativo para o alfabeto
            char c = alfabeto[i];  // Acessando o caractere do alfabeto pelo índice
            combinacoes4T3.push_back(pair + c);
        }
    }
    for(auto& pair : combinacoes4T3){
        hash_combinacoes4T3.push_back(MAO_64(pair));
    }
}
void gerar4DigitosT4(vector <string> &map){
    for (auto& pair : map) {
        for (int i = 47; i < alfabeto.size(); ++i) {  // Laço iterativo para o alfabeto
            char c = alfabeto[i];  // Acessando o caractere do alfabeto pelo índice
            combinacoes4T4.push_back(pair + c);
        }
    }
    for(auto& pair : combinacoes4T4){
        hash_combinacoes4T4.push_back(MAO_64(pair));
    }
}



// Função de número pseudo-aleatório

void buscar_senha_2D(uint64_t hash) {
    uint64_t k = 0;
    for (uint64_t testaHash: hash_combinacoes) {
        if (testaHash == hash) {
            senha = combinacoes.at(k);
            senha_encontrada = true;
            return;
        }
        k++;
    }
    return; // caso nenhuma senha seja encontrada
}
void buscar_senha_3D(uint64_t hash) {
    uint64_t k = 0;
    for (uint64_t testaHash: hash_combinacoes3D) {
        if (testaHash == hash) {
            senha = combinacoes3D.at(k);
            senha_encontrada = true;
            return;
        }
        k++;
    }
    return; // caso nenhuma senha seja encontrada
}
void buscar_senha_4DT1(uint64_t hash) {
    uint64_t k = 0;
    for (uint64_t testaHash: hash_combinacoes4T1) {
        if (testaHash == hash) {
            senha = combinacoes4T1.at(k);
            senha_encontrada = true;
            return;
        }
        k++;
    }
    return; // caso nenhuma senha seja encontrada
}
void buscar_senha_4DT2(uint64_t hash) {
    uint64_t k = 0;
    for (uint64_t testaHash: hash_combinacoes4T2) {
        if (testaHash == hash) {
            senha = combinacoes4T2.at(k);
            senha_encontrada = true;
            return;
        }
        k++;
    }
    return; // caso nenhuma senha seja encontrada
}
void buscar_senha_4DT3(uint64_t hash) {
    uint64_t k = 0;
    for (uint64_t testaHash: hash_combinacoes4T3) {
        if (testaHash == hash) {
            senha = combinacoes4T3.at(k);
            senha_encontrada = true;
            return;
        }
        k++;
    }
    return; // caso nenhuma senha seja encontrada
}
void buscar_senha_4DT4(uint64_t hash) {
    uint64_t k = 0;
    for (uint64_t testaHash : hash_combinacoes4T4) {
        if (testaHash == hash) {
            senha = combinacoes4T4.at(k);
            senha_encontrada = true;
            return;
        }
        k++;
    }
    return; // caso nenhuma senha seja encontrada
}

int main(int argc, char* argv[]){
    uint64_t quantidade = 0;
    gerarCombinacoes();
    thread tgerar1(gerar4DigitosT1, ref(combinacoes3D));
    thread tgerar2(gerar4DigitosT2, ref(combinacoes3D));
    thread tgerar3(gerar4DigitosT3, ref(combinacoes3D));
    thread tgerar4(gerar4DigitosT4, ref(combinacoes3D));
    tgerar1.join();
    tgerar2.join();
    tgerar3.join();
    tgerar4.join();
    if (argc < 3) {
        std::cerr << "Uso: " << argv[0] << " <nome_do_arquivo.txt>\n";
        return 1;
    }

    std::ifstream arquivo(argv[1]);
    std::ofstream saida(argv[2]);
    if (!arquivo) {
        std::cerr << "Erro ao abrir o arquivo: " << argv[1] << '\n';
        return 1;
    }
    if (!saida) {
        std::cerr << "Erro ao abrir o arquivo: " << argv[2] << '\n';
        return 1;
    }
    string linha;
    if (std::getline(arquivo, linha)) {
        std::istringstream iss(linha);
        iss >> quantidade;
    }
    auto start = std::chrono::high_resolution_clock::now();
    for(int i=0; i<quantidade;i++) {
        std::string linha;
        if (!std::getline(arquivo, linha)) {
            std::cerr << "Erro ao ler a linha " << i + 1 << '\n';
            break;
        }

        uint64_t valor = 0;
        std::string chave, valorHex;
        std::istringstream iss(linha);
        if (std::getline(iss, chave, ':') && std::getline(iss, valorHex)) {
            std::istringstream convertHex(valorHex);
            convertHex >> std::hex >> valor;
        } else {
            std::cerr << "Linha malformada: " << linha << '\n';
            continue;
        }
        senha_encontrada = false;
        senha = " ";
        buscar_senha_2D(valor);
        if(senha_encontrada){
            saida << chave << ":" << senha << endl;
        }
        if(!senha_encontrada) {
            buscar_senha_3D(valor);
            if(senha_encontrada) {
                saida << chave << ":" << senha << endl;
            }
        }
        if(!senha_encontrada) {
            thread tbuscar1(buscar_senha_4DT1, valor);
            thread tbuscar2(buscar_senha_4DT2, valor);
            thread tbuscar3(buscar_senha_4DT3, valor);
            thread tbuscar4(buscar_senha_4DT4, valor);
            tbuscar1.join();
            tbuscar2.join();
            tbuscar3.join();
            tbuscar4.join();
            if(senha_encontrada) {
                saida << chave << ":" << senha << endl;
            }
        }
    }
    arquivo.close();
    saida.close();
    return 0;
}