#include "stdio.h"

#define ALTURA 25
#define LARGURA 80
#define CALOR_MAXIMO 36

void inicializarFogo(int fogo[ALTURA][LARGURA]) {
  for (int i = 0; i < ALTURA; i++) {
    for (int j = 0; j < LARGURA;  j++) {
      fogo[i][j] = 0;
    }
  }
}

void criarFonteDeCalor(int fogo[ALTURA][LARGURA]) {
  int ultima_linha = ALTURA - 1;

  for (int j = 0; j < LARGURA; j++) {
    fogo[ultima_linha][j] = CALOR_MAXIMO;
  }
}

void imprimirFogo(int fogo[ALTURA][LARGURA]) {
  for (int j = 0; j < ALTURA; j++) {
    for (int i = 0; i < LARGURA; i++) {
      if (fogo[j][i] == 0) {
        printf(".");
      }
      else {
        printf("#");
      }
    }
  }
}

int main() {

  int fogo[ALTURA][LARGURA]; 

  inicializarFogo(fogo);
  criarFonteDeCalor(fogo);

  imprimirFogo(fogo);

  return 0;
}
