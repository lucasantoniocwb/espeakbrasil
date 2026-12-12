/*
 * Espeak Brasil — o motor de voz.
 *
 * Usa o eSpeak NG no modo síncrono: a síntese roda no próprio fio de quem chama
 * ebr_falar() e entrega o áudio em pedaços. Para interromper, ebr_parar() só liga
 * um sinal; o fio da fala vê o sinal no próximo pedaço e encerra pelo caminho de
 * parada do próprio motor. Nada de outro fio mexe no motor enquanto ele fala.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stdatomic.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "arquivos.h"
#include "filtro.h"
#include "motor.h"

static atomic_int parar = 0;
static int iniciado = 0;
static int taxa = 0;

static EbrSaida saida_atual = NULL;
static void *contexto_atual = NULL;
static int interrompido = 0;

// Últimos valores passados ao motor (-1 = ainda não passados).
static int ult_velocidade = -1, ult_tom = -1, ult_inflexao = -1, ult_volume = -1;

static int ao_sintetizar(short *amostras, int n, espeak_EVENT *eventos)
{
	(void)eventos;
	if (atomic_load_explicit(&parar, memory_order_relaxed)) {
		interrompido = 1;
		return 1;
	}
	if (amostras == NULL || n <= 0)
		return 0;
	if (saida_atual(amostras, n, contexto_atual)) {
		interrompido = 1;
		return 1;
	}
	return 0;
}

int ebr_iniciar(void)
{
	if (iniciado)
		return taxa;
	espeak_ng_ERROR_CONTEXT ctx = NULL;
	espeak_ng_InitializePath(EBR_PASTA);
	if (espeak_ng_Initialize(&ctx) != ENS_OK) {
		espeak_ng_ClearErrorContext(&ctx);
		return -1;
	}
	if (espeak_ng_InitializeOutput(ENOUTPUT_MODE_SYNCHRONOUS, EBR_BLOCO_MS, NULL) != ENS_OK)
		return -2;
	espeak_SetSynthCallback(ao_sintetizar);
	if (espeak_ng_SetVoiceByFile(EBR_VOZ) != ENS_OK)
		return -3;
	taxa = espeak_ng_GetSampleRate();
	iniciado = 1;
	return taxa;
}

int ebr_amostras_por_bloco(void)
{
	// Mesma conta do motor (speech.c: outbuf_size, em bytes).
	int milliamostras = EBR_BLOCO_MS * (taxa ? taxa : 22050);
	return ((milliamostras + 1000 - milliamostras % 1000) / 500) / 2;
}

static void passar(espeak_PARAMETER p, int valor, int *ultimo)
{
	if (valor != *ultimo) {
		espeak_SetParameter(p, valor, 0);
		*ultimo = valor;
	}
}

int ebr_falar(const uint16_t *texto, int n, int velocidade, int tom, int inflexao, int volume,
              EbrSaida saida, void *contexto)
{
	if (!iniciado)
		return -1;
	atomic_store_explicit(&parar, 0, memory_order_relaxed);
	interrompido = 0;

	const wchar_t *filtrado;
	int len = ebr_filtrar(texto, n, &filtrado);
	if (len < 0)
		return -2;
	if (len == 0)
		return 0;

	passar(espeakRATE, velocidade, &ult_velocidade);
	passar(espeakPITCH, tom, &ult_tom);
	passar(espeakRANGE, inflexao, &ult_inflexao);
	passar(espeakVOLUME, volume, &ult_volume);

	// Sem SSML: todo texto é lido como texto.
	unsigned int opcoes = espeakCHARS_WCHAR;

	saida_atual = saida;
	contexto_atual = contexto;
	espeak_ERROR r = espeak_Synth(filtrado, (size_t)(len + 1) * sizeof(wchar_t), 0, POS_CHARACTER, 0,
	                              opcoes, NULL, NULL);
	saida_atual = NULL;
	contexto_atual = NULL;
	if (interrompido)
		return 1;
	return r == EE_OK ? 0 : -3;
}

void ebr_parar(void)
{
	atomic_store_explicit(&parar, 1, memory_order_relaxed);
}
