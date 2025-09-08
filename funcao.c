#include <stdio.h>

// Mapa de 16 símbolos da escala de cinza (0 = mais escuro, 15 = mais claro)
const char escalaCinza[16] = "@%#WM&8o*+=-:.  ";

void converterParaASCIIEscala(int valores[], int tamanho) {
    printf("Representação ASCII:\n");

    for (int i = 0; i < tamanho; i++) {
        int valor = valores[i];

        // Garante que o valor esteja entre 0 e 15
        if (valor < 0) valor = 0;
        if (valor > 15) valor = 15;

        printf("%c", escalaCinza[valor]);
    }

    printf("\n");
}

int main() {
    // Exemplo: uma "imagem" de 10 pixels com valores de 4 bits (0–15)
    int imagem[] = {0, 1, 2, 3, 7, 8, 9, 12, 14, 15};
    int tamanho = sizeof(imagem) / sizeof(imagem[0]);

    converterParaASCIIEscala(imagem, tamanho);

    return 0;
}
