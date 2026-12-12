/*
 * Espeak Brasil — o motor lê os dados de voz da memória, nunca do disco.
 *
 * O motor original abre arquivos com fopen() e copia tudo para a memória. Aqui, esses
 * arquivos são vetores embutidos na própria biblioteca (gerado/dados_voz.c): as tabelas
 * de fonemas e o dicionário são usados direto de lá, sem cópia (ebr_dados); só o
 * pequeno arquivo da voz é lido como arquivo, com fmemopen().
 * Como ficam dentro do aplicativo instalado, estão disponíveis antes do primeiro
 * desbloqueio, e nada é extraído, copiado ou lido do sistema de arquivos.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <errno.h>
#include <string.h>
#include <strings.h>

#include "arquivos.h"

static const EbrArquivo *achar(const char *caminho)
{
	static const size_t n = sizeof(EBR_RAIZ); // inclui a barra que vem depois
	if (caminho == NULL || strncasecmp(caminho, EBR_RAIZ "/", n) != 0)
		return NULL;
	const char *resto = caminho + n;
	for (int i = 0; i < ebr_n_arquivos; i++)
		if (strcasecmp(resto, ebr_arquivos[i].nome) == 0)
			return &ebr_arquivos[i];
	return NULL;
}

int ebr_tamanho(const char *caminho)
{
	if (caminho != NULL && (strcasecmp(caminho, EBR_RAIZ) == 0 || strcasecmp(caminho, EBR_PASTA) == 0))
		return -EISDIR;
	const EbrArquivo *a = achar(caminho);
	return a ? a->tamanho : -ENOENT;
}

FILE *ebr_abrir(const char *caminho, const char *modo)
{
	const EbrArquivo *a = achar(caminho);
	if (a == NULL || modo == NULL || modo[0] != 'r') {
		errno = ENOENT;
		return NULL;
	}
	// Somente leitura: fmemopen não escreve no vetor.
	return fmemopen((void *)a->dados, (size_t)a->tamanho, "r");
}

const unsigned char *ebr_dados(const char *caminho, int *tamanho)
{
	const EbrArquivo *a = achar(caminho);
	if (a == NULL)
		return NULL;
	if (tamanho != NULL)
		*tamanho = a->tamanho;
	return a->dados;
}
