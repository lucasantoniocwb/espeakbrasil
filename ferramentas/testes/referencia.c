/*
 * Espeak Brasil — referência para os testes: o eSpeak NG ORIGINAL (sem nenhuma mudança),
 * com todos os dados, falando cada linha de um arquivo com os mesmos parâmetros.
 * Compile contra a biblioteca original (veja LEIAME.md, seção de testes).
 *
 *   referencia <pasta de dados> <arq> <vel> <tom> <inf> <vol> <audio.raw>
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/speak_lib.h>

static FILE *saida;
static long bytes;
static int blocos, parar_em = -1;

// Com a variável de ambiente EBR_PARAR definida, a linha i (i % 3 == 1) é interrompida
// depois de (i % 4) + 1 pedaços: a mesma sequência que teste_motor usa.
static int ao_sintetizar(short *a, int n, espeak_EVENT *e)
{
	(void)e;
	if (parar_em >= 0 && blocos >= parar_em)
		return 1;
	if (a && n > 0) {
		fwrite(a, 2, (size_t)n, saida);
		bytes += n * 2;
		blocos++;
	}
	return 0;
}

int main(int argc, char **argv)
{
	if (argc != 8) return 2;
	if (espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 60, argv[1], 0) <= 0) return 1;
	espeak_SetSynthCallback(ao_sintetizar);
	if (espeak_SetVoiceByName("pt-br") != EE_OK) return 1;
	espeak_SetParameter(espeakRATE, atoi(argv[3]), 0);
	espeak_SetParameter(espeakPITCH, atoi(argv[4]), 0);
	espeak_SetParameter(espeakRANGE, atoi(argv[5]), 0);
	espeak_SetParameter(espeakVOLUME, atoi(argv[6]), 0);
	FILE *f = fopen(argv[2], "r");
	saida = fopen(argv[7], "wb");
	static char l[200000];
	int i = 0;
	while (fgets(l, sizeof(l), f)) {
		l[strcspn(l, "\r\n")] = 0;
		bytes = 0;
		blocos = 0;
		parar_em = (getenv("EBR_PARAR") && i % 3 == 1) ? (i % 4) + 1 : -1;
		i++;
		espeak_Synth(l, strlen(l) + 1, 0, POS_CHARACTER, 0, espeakCHARS_UTF8, NULL, NULL);
		printf("%ld\n", bytes);
	}
	fclose(saida);
	return 0;
}
