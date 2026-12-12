/*
 * Espeak Brasil — filtro de caracteres: só o Latin-1 chega ao motor de voz.
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
#ifndef ESPEAKBR_FILTRO_H
#define ESPEAKBR_FILTRO_H

#include <stdint.h>
#include <wchar.h>

/*
 * Converte um texto UTF-16 no texto que o motor vai ler, só com caracteres do
 * Latin-1 (0x20..0x7E e 0xA0..0xFF), terminado em zero. A ordem é:
 *   1. recompõe letra + acento combinante;
 *   2. troca bandeiras pelo nome (entre espaços);
 *   3. troca caracteres do descricoes.dic pelo texto (entre espaços);
 *   4. transcreve para o Latin-1 o que tiver equivalente (sem espaços);
 *   5. o que ocupa espaço na tela vira espaço; o invisível some; o resto vira espaço.
 * O resultado fica num espaço de memória reutilizado: vale até a próxima chamada.
 * Retorna o número de caracteres, ou -1 se faltar memória.
 */
int ebr_filtrar(const uint16_t *texto, int n, const wchar_t **saida);

#endif
