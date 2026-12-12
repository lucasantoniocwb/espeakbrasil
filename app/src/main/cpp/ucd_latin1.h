/*
 * Espeak Brasil — dados Unicode só do que pode chegar ao motor (veja ucd_latin1.c).
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#ifndef ESPEAKBR_UCD_LATIN1_H
#define ESPEAKBR_UCD_LATIN1_H

#include <stdint.h>

typedef struct {
	uint8_t categoria;   // ucd_category
	uint64_t propriedades; // ucd_property
	uint32_t minuscula;
	uint32_t maiuscula;
} EbrUcd;

extern const EbrUcd ebr_ucd_latin1[256];   // 0x00 a 0xFF
extern const EbrUcd ebr_ucd_privado[256];  // 0xE000 a 0xE0FF
extern const int ebr_ucd_n_extras;
extern const uint32_t ebr_ucd_extras_cp[];
extern const EbrUcd ebr_ucd_extras[];
extern const int ebr_ucd_categoria_outro;

#endif
