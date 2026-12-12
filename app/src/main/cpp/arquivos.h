/*
 * Espeak Brasil — dados de voz embutidos na biblioteca.
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#ifndef ESPEAKBR_ARQUIVOS_H
#define ESPEAKBR_ARQUIVOS_H

#include <stdio.h>

typedef struct {
	const char *nome;            // caminho relativo a RAIZ, em minúsculas
	const unsigned char *dados;
	int tamanho;
} EbrArquivo;

extern const EbrArquivo ebr_arquivos[];
extern const int ebr_n_arquivos;

// Pasta fictícia em que o motor "vê" os dados.
#define EBR_PASTA "/ebr"
#define EBR_RAIZ EBR_PASTA "/espeak-ng-data"
#define EBR_VOZ EBR_RAIZ "/lang/roa/pt-br"

FILE *ebr_abrir(const char *caminho, const char *modo);
int ebr_tamanho(const char *caminho);
// Os bytes do arquivo, direto da biblioteca (somente leitura, alinhados a 16 bytes e com
// 16 bytes de zeros depois do fim), ou NULL.
const unsigned char *ebr_dados(const char *caminho, int *tamanho);

#endif
