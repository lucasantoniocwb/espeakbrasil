/*
 * Espeak Brasil — testes do motor e do filtro no computador.
 *
 * Usa exatamente o mesmo código C do aplicativo (motor.c, filtro.c, arquivos.c,
 * dados embutidos), compilado para o computador.
 *
 *   teste_motor filtro <texto>                     mostra o texto filtrado
 *   teste_motor linhas <arq> <vel> <tom> <inf> <vol> [audio.raw]  "bytes hash" por linha
 *   teste_motor wav <texto> <vel> <saida.raw>       grava o áudio cru de um texto
 *   teste_motor parar <arq> <vezes>                  interrompe falas ao acaso e confere
 *   teste_motor aleatorio <vezes> <semente>          texto Unicode aleatório (não pode cair)
 *   teste_motor latencia <texto>                     tempo até o primeiro pedaço de áudio
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "filtro.h"
#include "motor.h"

static int utf8_para_utf16(const char *s, uint16_t *out, int max)
{
	int n = 0;
	const unsigned char *p = (const unsigned char *)s;
	while (*p && n < max - 2) {
		uint32_t c;
		if (*p < 0x80) c = *p++;
		else if ((*p & 0xE0) == 0xC0) { c = (*p++ & 0x1F) << 6; c |= (*p++ & 0x3F); }
		else if ((*p & 0xF0) == 0xE0) { c = (*p++ & 0x0F) << 12; c |= (*p++ & 0x3F) << 6; c |= (*p++ & 0x3F); }
		else { c = (*p++ & 0x07) << 18; c |= (*p++ & 0x3F) << 12; c |= (*p++ & 0x3F) << 6; c |= (*p++ & 0x3F); }
		if (c >= 0x10000) {
			c -= 0x10000;
			out[n++] = (uint16_t)(0xD800 + (c >> 10));
			out[n++] = (uint16_t)(0xDC00 + (c & 0x3FF));
		} else
			out[n++] = (uint16_t)c;
	}
	return n;
}

typedef struct {
	uint64_t hash;
	long bytes;
	FILE *arq;
	int blocos;
	int parar_em; // -1 = nunca
	double primeiro;
	struct timespec ini;
} Acum;

static double agora_ms(struct timespec *ini)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (t.tv_sec - ini->tv_sec) * 1000.0 + (t.tv_nsec - ini->tv_nsec) / 1e6;
}

static int saida(const int16_t *a, int n, void *ctx)
{
	Acum *c = ctx;
	if (c->blocos == 0)
		c->primeiro = agora_ms(&c->ini);
	const unsigned char *b = (const unsigned char *)a;
	for (int i = 0; i < n * 2; i++) {
		c->hash ^= b[i];
		c->hash *= 1099511628211ULL;
	}
	c->bytes += n * 2;
	if (c->arq)
		fwrite(a, 2, (size_t)n, c->arq);
	c->blocos++;
	if (c->parar_em >= 0 && c->blocos >= c->parar_em)
		ebr_parar(); // como o Android faria, de "fora"
	return 0;
}

static int falar(const char *texto, int vel, int tom, int inf, int vol, Acum *c)
{
	static uint16_t buf[200000];
	int n = utf8_para_utf16(texto, buf, 200000);
	c->hash = 1469598103934665603ULL;
	c->bytes = 0;
	c->blocos = 0;
	clock_gettime(CLOCK_MONOTONIC, &c->ini);
	return ebr_falar(buf, n, vel, tom, inf, vol, saida, c);
}

static char *linha(FILE *f)
{
	static char l[200000];
	if (!fgets(l, sizeof(l), f))
		return NULL;
	l[strcspn(l, "\r\n")] = 0;
	return l;
}

int main(int argc, char **argv)
{
	if (argc < 2) return 2;
	if (ebr_iniciar() <= 0) {
		fprintf(stderr, "motor não iniciou\n");
		return 1;
	}
	Acum c;
	memset(&c, 0, sizeof(c));
	c.parar_em = -1;

	if (strcmp(argv[1], "filtro") == 0) {
		static uint16_t buf[200000];
		const wchar_t *s;
		int n = utf8_para_utf16(argv[2], buf, 200000);
		int m = ebr_filtrar(buf, n, &s);
		for (int i = 0; i < m; i++) {
			wchar_t ch = s[i];
			if (ch < 0x80) putchar((int)ch);
			else { putchar(0xC0 | (ch >> 6)); putchar(0x80 | (ch & 0x3F)); }
		}
		putchar('\n');
		return 0;
	}
	if (strcmp(argv[1], "linhas") == 0) {
		FILE *f = fopen(argv[2], "r");
		int vel = atoi(argv[3]), tom = atoi(argv[4]), inf = atoi(argv[5]), vol = atoi(argv[6]);
		if (argc > 7)
			c.arq = fopen(argv[7], "wb");
		char *l;
		int i = 0;
		while ((l = linha(f)) != NULL) {
			// Mesma sequência de interrupções de referencia.c (variável EBR_PARAR).
			c.parar_em = (getenv("EBR_PARAR") && i % 3 == 1) ? (i % 4) + 1 : -1;
			i++;
			int r = falar(l, vel, tom, inf, vol, &c);
			printf("%ld %016llx %d\n", c.bytes, (unsigned long long)c.hash, r);
		}
		return 0;
	}
	if (strcmp(argv[1], "wav") == 0) {
		c.arq = fopen(argv[4], "wb");
		int r = falar(argv[2], atoi(argv[3]), 50, 50, 100, &c);
		fclose(c.arq);
		printf("%ld bytes, %d blocos, retorno %d\n", c.bytes, c.blocos, r);
		return 0;
	}
	if (strcmp(argv[1], "parar") == 0) {
		// Para cada linha: fala inteira (referência), fala interrompida ao acaso e fala
		// inteira de novo. A interrompida tem de parar no pedaço pedido, e a seguinte não
		// pode trazer áudio da anterior. O motor guarda um pouco de estado entre falas
		// (o próprio original varia alguns bytes ao repetir uma frase), então a
		// comparação é pelo tamanho, com folga de 1 pedaço.
		FILE *f = fopen(argv[2], "r");
		int vezes = atoi(argv[3]), feitas = 0, erros = 0;
		long maior = 0;
		int vels[] = { 175, 450, 1350 };
		srand(7);
		char *l;
		while (feitas < vezes && (l = linha(f)) != NULL) {
			int vel = vels[feitas % 3];
			c.parar_em = -1;
			falar(l, vel, 50, 50, 100, &c);
			long refb = c.bytes;
			c.parar_em = 1 + rand() % 4;
			int r = falar(l, vel, 50, 50, 100, &c);
			if (c.blocos > c.parar_em || (r != 1 && c.blocos == c.parar_em && c.bytes < refb)) {
				erros++;
				fprintf(stderr, "não parou: %s\n", l);
			}
			c.parar_em = -1;
			falar(l, vel, 50, 50, 100, &c);
			long d = labs(c.bytes - refb);
			if (d > maior) maior = d;
			if (d > ebr_amostras_por_bloco() * 2) {
				erros++;
				fprintf(stderr, "resíduo após parar (vel %d, %ld bytes): %s\n", vel, d, l);
			}
			feitas++;
		}
		printf("interrupções: %d, erros: %d, maior diferença de tamanho: %ld bytes\n", feitas, erros, maior);
		return erros != 0;
	}
	if (strcmp(argv[1], "aleatorio") == 0) {
		int vezes = atoi(argv[2]);
		srand((unsigned)atoi(argv[3]));
		static uint16_t buf[4096];
		long total = 0;
		for (int k = 0; k < vezes; k++) {
			int n = 1 + rand() % 120;
			for (int i = 0; i < n; i++) {
				int tipo = rand() % 10;
				uint32_t ch;
				if (tipo < 3) ch = 0x20 + rand() % 0x60;
				else if (tipo < 5) ch = rand() % 0x100;
				else if (tipo < 7) ch = rand() % 0x3000;
				else if (tipo < 8) ch = 0xD800 + rand() % 0x800; // substitutos soltos
				else ch = rand() % 0x10000;
				buf[i] = (uint16_t)ch;
			}
			if (rand() % 3 == 0) { // pares substitutos válidos (emojis, etc.)
				uint32_t cp = 0x1F000 + rand() % 0x1000;
				if (n < 4000) { buf[n++] = 0xD800 + ((cp - 0x10000) >> 10); buf[n++] = 0xDC00 + ((cp - 0x10000) & 0x3FF); }
			}
			c.hash = 1469598103934665603ULL; c.bytes = 0; c.blocos = 0; c.parar_em = -1;
			int vel = (k % 5 == 0) ? 1350 : 80 + rand() % 371;
			ebr_falar(buf, n, vel, rand() % 101, rand() % 101, 1 + rand() % 200, saida, &c);
			total += c.bytes;
		}
		printf("textos aleatórios: %d, áudio: %ld bytes, sem quedas\n", vezes, total);
		return 0;
	}
	if (strcmp(argv[1], "latencia") == 0) {
		double soma = 0;
		int n = 50;
		for (int i = 0; i < n; i++) {
			falar(argv[2], 175, 50, 50, 100, &c);
			soma += c.primeiro;
		}
		printf("primeiro pedaço em %.3f ms (média de %d), %d pedaços, %ld bytes\n", soma / n, n, c.blocos, c.bytes);
		return 0;
	}
	return 2;
}
