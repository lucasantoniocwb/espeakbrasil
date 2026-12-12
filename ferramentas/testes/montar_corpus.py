#!/usr/bin/env python3
# Espeak Brasil — monta o corpus dos testes: palavras do dicionário português, os textos de
# dados/bandeiras.txt e dados/descricoes.dic, números e algumas frases.
# Uso: montar_corpus.py <pasta dados> <saida.txt>
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
import os
import sys

dados, saida = sys.argv[1:3]
linhas = []
for l in open(os.path.join(dados, "dicionario", "pt_list"), encoding="utf-8", errors="ignore"):
    l = l.strip()
    if not l or l.startswith("//"):
        continue
    w = l.split()[0]
    if w[0] in "_$(":
        continue
    linhas.append(w)
for nome in ("descricoes.dic", "bandeiras.txt"):
    for l in open(os.path.join(dados, nome), encoding="utf-8"):
        if not l.startswith("#") and "\t" in l:
            linhas.append(l.rstrip("\n").split("\t", 1)[1])
linhas += [str(i) for i in range(0, 2101, 7)]
linhas += [
    "O Brasil é um país tropical, abençoado por Deus e bonito por natureza.",
    "Falar, amar, sorrir, papel, mel, mal, sol, anel, carnaval, Portugal, futebol.",
    "Arroz, carro, terra, rato, honra, Israel, prato, fruta, mar azul, cor amarela.",
    "Você está ouvindo? Sim! Não... Talvez; quem sabe: 3,14 e 1.000.000 de reais, R$ 25,50.",
]
with open(saida, "w", encoding="utf-8") as f:
    f.write("\n".join(linhas) + "\n")
print(len(linhas), "linhas")
