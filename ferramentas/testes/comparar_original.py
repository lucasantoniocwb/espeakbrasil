#!/usr/bin/env python3
# Espeak Brasil — compara, bit a bit, o áudio do motor reduzido com o do eSpeak NG original.
#
# Uso: comparar_original.py <teste_motor> <referencia> <pasta de dados original> <corpus>
#
# <referencia> é ferramentas/testes/referencia.c compilado contra o eSpeak NG original.
# Só entram as linhas que o filtro não altera (ASCII e Latin-1 comum), porque as outras
# são mudadas de propósito. Cada linha é sintetizada sozinha nos dois motores.
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.

import subprocess
import sys

ALTERADOS = {0xA0, 0xA4, 0xA6, 0xA8, 0xA9, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB1, 0xB2, 0xB3,
             0xB8, 0xB9, 0xBB, 0xD0, 0xDE, 0xDF, 0xF0, 0xFE}

AJUSTES = [(175, 50, 50, 100), (80, 0, 0, 20), (450, 100, 100, 200), (300, 25, 75, 150),
           (449, 50, 50, 100), (120, 70, 30, 60)]


def inalterada(l):
    for c in l:
        o = ord(c)
        if 0x20 <= o <= 0x7E:
            continue
        if 0xA0 <= o <= 0xFF and o not in ALTERADOS:
            continue
        return False
    return l.strip() != ""


def rodar(cmd, arq_audio):
    tamanhos = [int(x.split()[0]) for x in subprocess.run(cmd, capture_output=True, text=True,
                                                         check=True).stdout.split("\n") if x.strip()]
    audio = open(arq_audio, "rb").read()
    partes, pos = [], 0
    for t in tamanhos:
        partes.append(audio[pos:pos + t])
        pos += t
    return partes


def main():
    teste, referencia, dados, corpus = sys.argv[1:5]
    linhas = [l.rstrip("\n") for l in open(corpus, encoding="utf-8")]
    linhas = [l for l in linhas if inalterada(l)]
    with open("/tmp/ebr_corpus.txt", "w", encoding="utf-8") as f:
        f.write("\n".join(linhas) + "\n")
    print("linhas comparadas:", len(linhas))
    falhas = 0
    total = 0
    for vel, tom, inf, vol in AJUSTES:
        p = [str(vel), str(tom), str(inf), str(vol)]
        nosso = rodar([teste, "linhas", "/tmp/ebr_corpus.txt"] + p + ["/tmp/ebr_a.raw"], "/tmp/ebr_a.raw")
        ref = rodar([referencia, dados, "/tmp/ebr_corpus.txt"] + p + ["/tmp/ebr_b.raw"], "/tmp/ebr_b.raw")
        dif = [linhas[i] for i in range(len(linhas)) if nosso[i] != ref[i]]
        total += sum(len(x) for x in ref)
        for l in dif[:5]:
            print("  diferente: %r" % l)
        print("velocidade %d, tom %d, inflexão %d, volume %d: %d de %d diferentes" % (
            vel, tom, inf, vol, len(dif), len(linhas)))
        falhas += len(dif)
    print("áudio comparado: %.1f MB" % (total / 1e6))
    sys.exit(1 if falhas else 0)


if __name__ == "__main__":
    main()
