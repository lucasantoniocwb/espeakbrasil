/*
 * Espeak Brasil — tabelas do filtro de caracteres (geradas por ferramentas/gerar_tabelas.py).
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#ifndef ESPEAKBR_FILTRO_TABELAS_H
#define ESPEAKBR_FILTRO_TABELAS_H

#include <stdint.h>

typedef struct {
	const char *letras; // etiquetas da bandeira, sem o prefixo invisível (ex.: "gbeng")
	uint16_t pos;
} EbrTag;

// Textos Latin-1, cada um terminado em zero; a posição 0 é o texto vazio.
extern const char ebr_textos[];

// 0xA0..0xFF: -1 manter, -2 espaço, -3 some, -4 espaço especial, >= 0 texto.
#define EBR_MANTER -1
#define EBR_ESPACO -2
#define EBR_SOME -3
#define EBR_ESPACO_ESPECIAL -4
extern const int32_t ebr_latin1[96];

// Bandeiras de países: índice (letra1 * 26 + letra2), 0 = não tem.
extern const uint16_t ebr_ri[676];
extern const EbrTag ebr_tags[];
extern const int ebr_n_tags;

// Descrições e transcrições de caracteres acima de 0xFF, em ordem de código.
extern const uint32_t ebr_subst_cp[];
extern const uint16_t ebr_subst_pos[]; // posições em ebr_textos (até 64 KB)
extern const int ebr_n_subst;

// Recomposição: { letra, acento combinante, letra acentuada }, em ordem.
extern const uint16_t ebr_comp[][3];
extern const int ebr_n_comp;

// Faixas [início, fim]: invisíveis (somem), espaços e quebras de linha (viram espaço).
extern const uint32_t ebr_inv[][2];
extern const int ebr_n_inv;
extern const uint32_t ebr_esp[][2];
extern const int ebr_n_esp;
extern const uint32_t ebr_linha[][2];
extern const int ebr_n_linha;

#endif
