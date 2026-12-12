/*
 * Espeak Brasil — filtro de caracteres. Veja filtro.h e dados/descricoes.dic.
 *
 * Uma passagem só pelo texto, com tabelas geradas na compilação
 * (gerado/tabelas_filtro.c). Nenhuma chamada ao Android.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stdlib.h>
#include <string.h>

#include "filtro.h"
#include "filtro_tabelas.h"

#define RI0 0x1F1E6u

static wchar_t *buf = NULL;
static size_t cap = 0;
static size_t tam = 0;

static int garantir(size_t extra)
{
	if (tam + extra <= cap)
		return 1;
	size_t novo = cap ? cap : 256;
	while (novo < tam + extra)
		novo *= 2;
	wchar_t *p = realloc(buf, novo * sizeof(wchar_t));
	if (p == NULL)
		return 0;
	buf = p;
	cap = novo;
	return 1;
}

static inline int por(wchar_t c)
{
	if (tam >= cap && !garantir(1))
		return 0;
	buf[tam++] = c;
	return 1;
}

static int por_texto(uint32_t pos)
{
	const unsigned char *t = (const unsigned char *)ebr_textos + pos;
	size_t n = strlen((const char *)t);
	if (!garantir(n))
		return 0;
	while (*t)
		buf[tam++] = *t++;
	return 1;
}

static uint32_t ler(const uint16_t *t, int n, int *i)
{
	uint32_t c = t[(*i)++];
	if (c >= 0xD800 && c <= 0xDBFF) {
		if (*i < n && t[*i] >= 0xDC00 && t[*i] <= 0xDFFF)
			return 0x10000 + ((c - 0xD800) << 10) + (t[(*i)++] - 0xDC00);
		return 0xFFFD;
	}
	if (c >= 0xDC00 && c <= 0xDFFF)
		return 0xFFFD;
	return c;
}

static int em_faixas(const uint32_t f[][2], int n, uint32_t c)
{
	int a = 0, b = n - 1;
	while (a <= b) {
		int m = (a + b) / 2;
		if (c < f[m][0])
			b = m - 1;
		else if (c > f[m][1])
			a = m + 1;
		else
			return 1;
	}
	return 0;
}

static int32_t achar_subst(uint32_t c)
{
	int a = 0, b = ebr_n_subst - 1;
	while (a <= b) {
		int m = (a + b) / 2;
		if (c < ebr_subst_cp[m])
			b = m - 1;
		else if (c > ebr_subst_cp[m])
			a = m + 1;
		else
			return (int32_t)ebr_subst_pos[m];
	}
	return -1;
}

static uint32_t achar_comp(uint32_t base, uint32_t acento)
{
	for (int i = 0; i < ebr_n_comp; i++)
		if (ebr_comp[i][0] == base && ebr_comp[i][1] == acento)
			return ebr_comp[i][2];
	return 0;
}

static inline int digito(uint32_t c)
{
	return c >= '0' && c <= '9';
}

// Espaço especial (inseparável, fino...): some entre dois algarismos (separador de
// milhares, "1 000" = "1000"); fora disso, vira espaço.
static int espaco_especial(const uint16_t *t, int n, int i)
{
	if (tam > 0 && digito((uint32_t)buf[tam - 1]) && i < n && digito(t[i]))
		return 1;
	return por(' ');
}

int ebr_filtrar(const uint16_t *t, int n, const wchar_t **saida)
{
	tam = 0;
	if (!garantir((size_t)n + 1))
		return -1;

	int i = 0;
	while (i < n) {
		uint32_t c = ler(t, n, &i);
		int ok = 1;

		// 1. Letra + acento combinante = letra acentuada do Latin-1.
		if (c < 0x100 && i < n && t[i] >= 0x300 && t[i] <= 0x36F) {
			uint32_t r = achar_comp(c, t[i]);
			if (r) {
				c = r;
				i++;
			}
		}

		if (c < 0x80) {
			if (c >= 0x20 && c < 0x7F)
				ok = por((wchar_t)c);
			else if (c >= 0x09 && c <= 0x0D) // tabulação e quebras de linha
				ok = por(' ');
			// demais controles somem
		} else if (c < 0xA0) {
			if (c == 0x85) // quebra de linha
				ok = por(' ');
		} else if (c <= 0xFF) {
			int32_t v = ebr_latin1[c - 0xA0];
			if (v == EBR_MANTER)
				ok = por((wchar_t)c);
			else if (v == EBR_ESPACO)
				ok = por(' ');
			else if (v == EBR_ESPACO_ESPECIAL)
				ok = espaco_especial(t, n, i);
			else if (v >= 0)
				ok = por_texto((uint32_t)v);
		} else {
			// 2. Bandeiras.
			if (c >= RI0 && c < RI0 + 26 && i < n) {
				int j = i;
				uint32_t c2 = ler(t, n, &j);
				if (c2 >= RI0 && c2 < RI0 + 26) {
					uint16_t pos = ebr_ri[(c - RI0) * 26 + (c2 - RI0)];
					if (pos) {
						if (!por_texto(pos))
							return -1;
						i = j;
						continue;
					}
				}
			} else if (c == 0x1F3F4 && i < n) {
				char letras[16];
				int k = 0, j = i, achou = 0;
				while (j < n) {
					uint32_t c2 = ler(t, n, &j);
					if (c2 == 0xE007F) {
						letras[k] = 0;
						for (int b = 0; b < ebr_n_tags; b++)
							if (strcmp(letras, ebr_tags[b].letras) == 0) {
								if (!por_texto(ebr_tags[b].pos))
									return -1;
								achou = 1;
								break;
							}
						break;
					}
					if (c2 < 0xE0020 || c2 > 0xE007E || k >= 15)
						break;
					letras[k++] = (char)(c2 - 0xE0000);
				}
				if (achou) {
					i = j;
					continue;
				}
			}

			// 3 e 4. Descrições e transcrições.
			int32_t pos = achar_subst(c);
			if (pos >= 0)
				ok = por_texto((uint32_t)pos);
			// 5. Invisíveis somem; espaços e quebras de linha viram espaço; o resto, espaço.
			else if (em_faixas(ebr_inv, ebr_n_inv, c))
				;
			else if (em_faixas(ebr_esp, ebr_n_esp, c))
				ok = espaco_especial(t, n, i);
			else
				ok = por(' ');
		}
		if (!ok)
			return -1;
	}
	if (!por(0))
		return -1;
	*saida = buf;
	return (int)tam - 1;
}
