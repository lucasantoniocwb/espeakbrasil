/*
 * Espeak Brasil — as quatro funções Unicode que o motor usa, com tabelas só do que pode
 * chegar a ele: o Latin-1 (o filtro garante) e os poucos caracteres que o próprio motor
 * cria por dentro. Substitui a biblioteca ucd-tools inteira (cerca de 110 KB), que
 * continua em ferramentas/ucd/ e gera estas tabelas com exatamente as mesmas respostas.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stddef.h>

#include <ucd/ucd.h>

#include "ucd_latin1.h"

static const EbrUcd *achar(codepoint_t c)
{
	if (c < 256)
		return &ebr_ucd_latin1[c];
	if (c >= 0xE000 && c < 0xE100)
		return &ebr_ucd_privado[c - 0xE000];
	for (int i = 0; i < ebr_ucd_n_extras; i++)
		if (ebr_ucd_extras_cp[i] == c)
			return &ebr_ucd_extras[i];
	return NULL;
}

ucd_category ucd_lookup_category(codepoint_t c)
{
	const EbrUcd *u = achar(c);
	return (ucd_category)(u ? u->categoria : ebr_ucd_categoria_outro);
}

ucd_property ucd_properties(codepoint_t c, ucd_category categoria)
{
	(void)categoria;
	const EbrUcd *u = achar(c);
	return u ? u->propriedades : 0;
}

codepoint_t ucd_tolower(codepoint_t c)
{
	const EbrUcd *u = achar(c);
	return u ? u->minuscula : c;
}

codepoint_t ucd_toupper(codepoint_t c)
{
	const EbrUcd *u = achar(c);
	return u ? u->maiuscula : c;
}
