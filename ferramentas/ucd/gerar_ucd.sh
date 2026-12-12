#!/bin/sh
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira
# SPDX-License-Identifier: GPL-3.0-or-later
# Espeak Brasil — gera app/src/main/cpp/gerado/ucd_latin1.c (veja gerar_ucd_latin1.c).
set -eu
RAIZ=$(cd "$(dirname "$0")/../.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
cc -O2 -std=gnu11 -w -I"$RAIZ/app/src/main/cpp/espeak/include" \
	"$RAIZ/ferramentas/ucd/gerar_ucd_latin1.c" "$RAIZ"/ferramentas/ucd/fontes/*.c -o "$TMP/gerar"
"$TMP/gerar" > "$RAIZ/app/src/main/cpp/gerado/ucd_latin1.c"
echo "Pronto: app/src/main/cpp/gerado/ucd_latin1.c"
