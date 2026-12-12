/*
 * Espeak Brasil — registra cada fonema que o compilador de dicionário codifica
 * (regras e lista de palavras do português). Ligado com -Wl,--wrap=EncodePhonemes ao
 * compilador de dados (compilar_dados.c); o motor não muda.
 * Os nomes vão para o arquivo indicado na variável EBR_FONEMAS, um por linha.
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stdio.h>
#include <stdlib.h>

#include <espeak-ng/espeak_ng.h>
#include "phoneme.h"

const char *__real_EncodePhonemes(const char *p, char *outptr, int *bad_phoneme);

const char *__wrap_EncodePhonemes(const char *p, char *outptr, int *bad_phoneme)
{
	const char *r = __real_EncodePhonemes(p, outptr, bad_phoneme);
	static FILE *f = NULL;
	if (f == NULL) {
		const char *nome = getenv("EBR_FONEMAS");
		if (nome == NULL || (f = fopen(nome, "a")) == NULL)
			return r;
	}
	for (const unsigned char *c = (const unsigned char *)outptr; *c; c++) {
		PHONEME_TAB *ph = phoneme_tab[*c];
		if (ph == NULL)
			continue;
		unsigned int m = ph->mnemonic;
		char s[5];
		int k = 0;
		while (m && k < 4) {
			s[k++] = (char)(m & 0xff);
			m >>= 8;
		}
		s[k] = 0;
		fprintf(f, "%s\n", s);
	}
	fflush(f);
	return r;
}
