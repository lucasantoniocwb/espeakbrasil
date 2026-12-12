/*
 * Espeak Brasil — o motor de voz, visto pela ponte com o Android (e pelos testes).
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#ifndef ESPEAKBR_MOTOR_H
#define ESPEAKBR_MOTOR_H

#include <stdint.h>

// Duração de cada pedaço de áudio entregue ao Android, em milissegundos.
// 60 é o mínimo que o eSpeak aceita (speech.c: min_buffer_length).
#define EBR_BLOCO_MS 60

// Recebe um pedaço de áudio (PCM 16 bits, mono). Retorna 0 para continuar, 1 para parar.
typedef int (*EbrSaida)(const int16_t *amostras, int n, void *contexto);

// Inicia o motor (uma vez). Retorna a taxa de amostragem, ou um valor negativo.
int ebr_iniciar(void);

// Máximo de amostras num pedaço.
int ebr_amostras_por_bloco(void);

// Fala um texto UTF-16. Os parâmetros só são repassados ao motor se mudaram.
// velocidade em palavras por minuto (80 a 1350), tom e inflexão de 0 a 100, volume de 0 a 200.
// Retorna 0 se terminou, 1 se foi interrompido, negativo em caso de erro.
int ebr_falar(const uint16_t *texto, int n, int velocidade, int tom, int inflexao, int volume,
              EbrSaida saida, void *contexto);

// Pede para interromper a fala em andamento. Pode ser chamada de qualquer fio.
void ebr_parar(void);

#endif
