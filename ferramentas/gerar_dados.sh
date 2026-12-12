#!/bin/sh
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira
# SPDX-License-Identifier: GPL-3.0-or-later
# Espeak Brasil — gera os dados de voz embutidos (app/src/main/cpp/gerado/dados_voz.c)
# a partir das fontes em dados/phsource, dados/dicionario e dados/voz.
#
# Precisa de: um compilador C do computador (cc), python3.
# Rode de novo sempre que mudar algo em dados/phsource, dados/dicionario ou dados/voz.
set -eu

RAIZ=$(cd "$(dirname "$0")/.." && pwd)
CPP="$RAIZ/app/src/main/cpp"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

echo "Compilando o compilador de dados..."
cc -O2 -std=gnu11 -w -fwrapv \
	-I"$CPP/espeak/config" -I"$CPP/espeak/include" -I"$CPP/espeak/libespeak-ng" -I"$CPP/sonic" \
	-DLIBESPEAK_NG_EXPORT=1 '-DPATH_ESPEAK_DATA="/ebr"' \
	"$RAIZ/ferramentas/compilar_dados.c" \
	"$CPP"/espeak/libespeak-ng/*.c "$RAIZ"/ferramentas/ucd/fontes/*.c "$CPP/sonic/sonic.c" \
	-lm -o "$TMP/compilar_dados"

mkdir -p "$TMP/saida/espeak-ng-data"
# O motor converte o nome do arquivo da voz para minúsculas; por isso, caminho relativo e minúsculo.
cp "$RAIZ/dados/voz/pt-br" "$TMP/pt-br"
echo "Compilando entonação, fonemas e dicionário..."
(cd "$TMP" && ./compilar_dados "$RAIZ/dados/phsource" "$RAIZ/dados/dicionario" pt-br "$TMP/saida" > "$TMP/registro.txt") || {
	cat "$TMP/registro.txt"; exit 1; }
grep -i "error" "$TMP/registro.txt" || true

mkdir -p "$CPP/gerado"
python3 -I "$RAIZ/ferramentas/embutir.py" "$TMP/saida/espeak-ng-data" "$RAIZ/dados/voz/pt-br" "$CPP/gerado/dados_voz.c"
if [ "${MANTER_DADOS:-}" != "" ]; then
	rm -rf "$MANTER_DADOS"; cp -r "$TMP/saida/espeak-ng-data" "$MANTER_DADOS"
fi
echo "Pronto: $CPP/gerado/dados_voz.c"
