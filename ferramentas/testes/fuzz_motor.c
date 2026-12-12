/*
 * Espeak Brasil — teste de fuzzing (libFuzzer) do filtro e do motor, com o mesmo código C do
 * aplicativo. O primeiro byte escolhe a velocidade (inclui o aumento especial) e o modo:
 * bytes como Latin-1 (exercita mais o motor) ou como UTF-16 (exercita mais o filtro).
 *
 *   C=app/src/main/cpp
 *   clang -O1 -g -std=gnu11 -w -fwrapv -fsanitize=fuzzer,address,undefined \
 *     -DESPEAKBR_EMBUTIDO -DLIBESPEAK_NG_EXPORT=1 '-DPATH_ESPEAK_DATA="/ebr"' \
 *     -I$C -I$C/espeak/config -I$C/espeak/include -I$C/espeak/libespeak-ng -I$C/sonic \
 *     ferramentas/testes/fuzz_motor.c $C/motor.c $C/filtro.c $C/arquivos.c $C/gerado/*.c \
 *     $C/ucd_latin1.c $C/espeak/libespeak-ng/*.c $C/sonic/sonic.c -lm -o /tmp/fuzz_motor
 *   mkdir -p /tmp/corpus && /tmp/fuzz_motor /tmp/corpus -max_total_time=600 -max_len=2048
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "motor.h"

static int descartar(const int16_t *a, int n, void *c)
{
	(void)a;
	(void)n;
	(void)c;
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *d, size_t s)
{
	static int iniciado = 0;
	static uint16_t t[4000];
	if (!iniciado) {
		if (ebr_iniciar() <= 0)
			__builtin_trap();
		iniciado = 1;
	}
	if (s < 4)
		return 0;
	int vel = 80 + (d[0] % 4) * 400; // 80, 480, 880, 1280
	int utf16 = d[0] & 0x80;
	int tom = d[1] % 101, vol = d[2] % 201, inf = d[3] % 101;
	d += 4;
	s -= 4;
	size_t n;
	if (utf16) {
		n = s / 2 < 4000 ? s / 2 : 4000;
		memcpy(t, d, n * 2);
	} else {
		n = s < 4000 ? s : 4000;
		for (size_t i = 0; i < n; i++)
			t[i] = d[i];
	}
	ebr_falar(t, (int)n, vel, tom, inf, vol, descartar, NULL);
	return 0;
}
