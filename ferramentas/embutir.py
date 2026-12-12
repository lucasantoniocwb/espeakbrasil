#!/usr/bin/env python3
# Espeak Brasil — embute os dados de voz compilados num arquivo C.
#
# Uso: embutir.py <espeak-ng-data compilado> <arquivo-da-voz> <saida.c>
#
# Gera um vetor de bytes por arquivo e uma tabela de nomes, lida por arquivos.c.
# O tamanho registrado na tabela é o do arquivo, sem a margem.
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.

import os
import sys

ARQUIVOS = ["phontab", "phonindex", "phondata", "intonations", "pt_dict"]


# O motor usa os dados direto daqui, sem cópia: por isso ficam alinhados a 16 bytes
# (como uma memória de malloc) e com 16 bytes de zeros depois do fim, porque o motor
# lê uma instrução além do fim do último programa de fonema.
MARGEM = 16


def vetor(nome, dados):
    dados = dados + bytes(MARGEM)
    linhas = []
    for i in range(0, len(dados), 24):
        linhas.append("\t" + ",".join(str(b) for b in dados[i:i + 24]) + ",")
    return "static const unsigned char %s[%d] __attribute__((aligned(16))) = {\n%s\n};\n" % (
        nome, len(dados), "\n".join(linhas))


def main():
    origem, voz, saida = sys.argv[1:4]
    partes = ["/* Gerado por ferramentas/embutir.py — não edite. */\n",
              "#include \"arquivos.h\"\n\n"]
    tabela = []
    for i, nome in enumerate(ARQUIVOS):
        with open(os.path.join(origem, nome), "rb") as f:
            dados = f.read()
        partes.append(vetor("d%d" % i, dados))
        tabela.append((nome, "d%d" % i, len(dados)))
    with open(voz, "rb") as f:
        dados = f.read()
    partes.append(vetor("dvoz", dados))
    tabela.append(("lang/roa/pt-br", "dvoz", len(dados)))
    partes.append("\nconst EbrArquivo ebr_arquivos[] = {\n")
    for nome, var, tam in tabela:
        partes.append("\t{ \"%s\", %s, %d },\n" % (nome, var, tam))
    partes.append("};\nconst int ebr_n_arquivos = %d;\n" % len(tabela))
    with open(saida, "w", encoding="utf-8") as f:
        f.write("".join(partes))
    total = sum(t for _, _, t in tabela)
    print("Dados embutidos: %d arquivos, %d bytes" % (len(tabela), total))


if __name__ == "__main__":
    main()
