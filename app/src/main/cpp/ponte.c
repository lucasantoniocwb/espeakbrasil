/*
 * Espeak Brasil — ponte entre o Kotlin (Motor.kt, Servico.kt) e o motor em C.
 *
 * O áudio vai para o Kotlin num único vetor de bytes, criado uma vez pelo serviço e
 * reaproveitado em todos os pedaços: nada é alocado por pedaço.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <jni.h>
#include <stdlib.h>

#include "motor.h"

typedef struct {
	JNIEnv *env;
	jobject alvo;
	jbyteArray bloco;
	jint capacidade; // em bytes
} Contexto;

static jmethodID ao_audio = NULL;

// Só o fio de síntese do Android chama falar(): um espaço de texto basta.
static jchar *texto_buf = NULL;
static jsize capacidade_texto = 0;

static int entregar(const int16_t *amostras, int n, void *p)
{
	Contexto *c = p;
	JNIEnv *env = c->env;
	const jbyte *bytes = (const jbyte *)amostras;
	jint total = n * 2;
	jint pos = 0;
	while (pos < total) {
		jint parte = total - pos;
		if (parte > c->capacidade)
			parte = c->capacidade;
		(*env)->SetByteArrayRegion(env, c->bloco, 0, parte, bytes + pos);
		jboolean continuar = (*env)->CallBooleanMethod(env, c->alvo, ao_audio, parte);
		if ((*env)->ExceptionCheck(env) || !continuar)
			return 1;
		pos += parte;
	}
	return 0;
}

JNIEXPORT jint JNICALL Java_br_espeakbrasil_Motor_iniciar(JNIEnv *env, jclass classe)
{
	(void)env;
	(void)classe;
	return ebr_iniciar();
}

JNIEXPORT jint JNICALL Java_br_espeakbrasil_Motor_bytesPorBloco(JNIEnv *env, jclass classe)
{
	(void)env;
	(void)classe;
	return ebr_amostras_por_bloco() * 2;
}

JNIEXPORT jint JNICALL Java_br_espeakbrasil_Motor_falar(JNIEnv *env, jclass classe, jstring texto,
                                                        jint velocidade, jint tom, jint inflexao, jint volume,
                                                        jobject alvo, jbyteArray bloco)
{
	(void)classe;
	if (texto == NULL || alvo == NULL || bloco == NULL)
		return -1;
	if (ao_audio == NULL) {
		jclass c = (*env)->GetObjectClass(env, alvo);
		ao_audio = (*env)->GetMethodID(env, c, "aoAudio", "(I)Z");
		(*env)->DeleteLocalRef(env, c);
		if (ao_audio == NULL)
			return -1;
	}
	Contexto ctx = { env, alvo, bloco, (*env)->GetArrayLength(env, bloco) };
	if (ctx.capacidade < 2)
		return -1;
	ctx.capacidade &= ~1; // número par de bytes: amostras inteiras

	// O texto é copiado num espaço reaproveitado entre as falas (só cresce quando
	// aparece um texto maior); nada é alocado a cada fala.
	jsize n = (*env)->GetStringLength(env, texto);
	if (n <= 0)
		return 0;
	if (n > capacidade_texto) {
		jsize nova = n < 1024 ? 1024 : n;
		jchar *p = realloc(texto_buf, (size_t)nova * sizeof(jchar));
		if (p == NULL)
			return -1;
		texto_buf = p;
		capacidade_texto = nova;
	}
	(*env)->GetStringRegion(env, texto, 0, n, texto_buf);
	if ((*env)->ExceptionCheck(env))
		return -1;
	return ebr_falar((const uint16_t *)texto_buf, (int)n, velocidade, tom, inflexao, volume, entregar, &ctx);
}

JNIEXPORT void JNICALL Java_br_espeakbrasil_Motor_parar(JNIEnv *env, jclass classe)
{
	(void)env;
	(void)classe;
	ebr_parar();
}
