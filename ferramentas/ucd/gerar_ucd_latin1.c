/*
 * Espeak Brasil — gera app/src/main/cpp/gerado/ucd_latin1.c, a versão reduzida das funções
 * Unicode que o motor usa (ucd_lookup_category, ucd_properties, ucd_tolower, ucd_toupper).
 *
 * Como o filtro só deixa o Latin-1 chegar ao motor, basta conhecer:
 *   - os caracteres de 0x00 a 0xFF;
 *   - os que o próprio motor cria por dentro: 0x2026 (reticências), 0xE000 a 0xE0FF
 *     (marcas internas na área de uso privado), 0x131 e 0xD4E;
 *   - as maiúsculas e minúsculas de todos esses que caem fora do Latin-1 (por exemplo,
 *     a maiúscula de ÿ é Ÿ, 0x178), e as delas, até não aparecer nenhum novo.
 * Os valores saem das funções originais do ucd-tools (pasta fontes/), compiladas aqui:
 * a tabela gerada dá exatamente as mesmas respostas para esses caracteres.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stdio.h>
#include <inttypes.h>

#include <ucd/ucd.h>

static void linha(codepoint_t c)
{
	ucd_category cat = ucd_lookup_category(c);
	printf("\t{ %d, %" PRIu64 "ull, 0x%" PRIx32 ", 0x%" PRIx32 " },\n", (int)cat,
	       (uint64_t)ucd_properties(c, cat), (uint32_t)ucd_tolower(c), (uint32_t)ucd_toupper(c));
}

static codepoint_t extras[64];
static int n_extras = 0;

static void incluir(codepoint_t c)
{
	if (c < 256 || (c >= 0xE000 && c < 0xE100))
		return;
	for (int i = 0; i < n_extras; i++)
		if (extras[i] == c)
			return;
	extras[n_extras++] = c;
}

int main(void)
{
	incluir(0x131);
	incluir(0xD4E);
	incluir(0x2026);
	for (codepoint_t c = 0; c < 256; c++) {
		incluir(ucd_tolower(c));
		incluir(ucd_toupper(c));
	}
	for (codepoint_t c = 0xE000; c < 0xE100; c++) {
		incluir(ucd_tolower(c));
		incluir(ucd_toupper(c));
	}
	for (int i = 0; i < n_extras; i++) { // fecha: maiúsculas e minúsculas dos extras
		incluir(ucd_tolower(extras[i]));
		incluir(ucd_toupper(extras[i]));
	}
	// ordem crescente, para a busca
	for (int i = 0; i < n_extras; i++)
		for (int j = i + 1; j < n_extras; j++)
			if (extras[j] < extras[i]) { codepoint_t t = extras[i]; extras[i] = extras[j]; extras[j] = t; }

	printf("/* Gerado por ferramentas/ucd/gerar_ucd_latin1.c a partir do ucd-tools — não edite. */\n");
	printf("#include \"ucd_latin1.h\"\n\n");
	printf("const EbrUcd ebr_ucd_latin1[256] = {\n");
	for (codepoint_t c = 0; c < 256; c++) linha(c);
	printf("};\n\nconst EbrUcd ebr_ucd_privado[256] = {\n");
	for (codepoint_t c = 0xE000; c < 0xE100; c++) linha(c);
	printf("};\n\nconst int ebr_ucd_n_extras = %d;\nconst uint32_t ebr_ucd_extras_cp[%d] = {", n_extras, n_extras);
	for (int i = 0; i < n_extras; i++) printf("%s0x%" PRIx32, i ? ", " : " ", (uint32_t)extras[i]);
	printf(" };\nconst EbrUcd ebr_ucd_extras[%d] = {\n", n_extras);
	for (int i = 0; i < n_extras; i++) linha(extras[i]);
	printf("};\n\n/* Categoria de qualquer outro caractere (o filtro nunca o deixa chegar ao motor). */\n");
	printf("const int ebr_ucd_categoria_outro = %d;\n", (int)UCD_CATEGORY_Cn);
	return 0;
}
