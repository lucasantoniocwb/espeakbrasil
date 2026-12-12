#!/bin/sh
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira
# SPDX-License-Identifier: GPL-3.0-or-later
# Espeak Brasil — compila o programa de testes no computador (mesmo código C do aplicativo).
set -eu
RAIZ=$(cd "$(dirname "$0")/../.." && pwd)
CPP="$RAIZ/app/src/main/cpp"
SAIDA=${1:-"$RAIZ/build/teste_motor"}
mkdir -p "$(dirname "$SAIDA")"
cc -O2 -g -std=gnu11 -Wall -Wno-unused-function -Wno-unused-but-set-variable -Wno-unused-variable \
	-Wno-misleading-indentation -Wno-format-truncation -Wno-stringop-truncation -Wno-pointer-sign \
	-fwrapv -DESPEAKBR_EMBUTIDO -DLIBESPEAK_NG_EXPORT=1 '-DPATH_ESPEAK_DATA="/ebr"' ${CFLAGS_EXTRA:-} \
	-I"$CPP" -I"$CPP/espeak/config" -I"$CPP/espeak/include" -I"$CPP/espeak/libespeak-ng" -I"$CPP/sonic" \
	"$RAIZ/ferramentas/testes/teste_motor.c" "$CPP/motor.c" "$CPP/filtro.c" "$CPP/arquivos.c" \
	"$CPP"/gerado/*.c "$CPP/ucd_latin1.c" "$CPP"/espeak/libespeak-ng/*.c "$CPP/sonic/sonic.c" \
	-lm -o "$SAIDA"
echo "$SAIDA"
