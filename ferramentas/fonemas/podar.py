#!/usr/bin/env python3
# Espeak Brasil — poda das tabelas de fonemas: tira as definições que o português nunca usa.
#
# Uso: podar.py <compilar_dados> <compilar_registrando> <raiz do projeto>
#
# A prova de que nada usado sai:
#   1. O compilador de dicionário registra todos os fonemas que as regras e a lista do
#      português podem produzir (registrar.c). Ficam esses, os fonemas de código reservado
#      (pausas, tonicidade, troca de idioma...), que o motor usa pelo número, e os que o
#      motor procura pelo nome (e, E, o, O, em translateword.c).
#   2. As demais definições saem das três tabelas (base1, base2, pt).
#   3. O compilador de fonemas recusa qualquer referência a um fonema que não existe
#      ("Phoneme [x] not declared"). Cada recusa devolve o fonema; repete até compilar.
#   4. O dicionário é recompilado e não pode acusar nenhum fonema desconhecido.
# Depois, o som é comparado bit a bit com a versão anterior (ferramentas/testes).
#
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.

import os
import re
import shutil
import subprocess
import sys
import tempfile

RESERVADOS = {"_\x01", "%", "%%", ",", ",,", "'", "''", "=", "_:", "_", "_!", ":", "@", "@-",
              "||", "1", "#X1", "?", "-", "_^_", "_X1", "_|", "_::", "t#", "'!", "_;_",
              "#@", "#a", "#e", "#i", "#o", "#u"}
PELO_NOME = {"e", "E", "o", "O"}  # translateword.c (atributo $alt do português)
ARQUIVOS = ["phonemes", "ph_base2", "ph_pt_brazil"]
DEF = re.compile(r"^phoneme[ \t]+(\S+).*?^endphoneme[ \t]*\n", re.S | re.M)


def nome(m):
    # No arquivo-fonte, alguns nomes vêm com barra invertida (ex.: "\," é ","), como o
    # compilador os lê.
    return m.group(1).replace("\\", "")


def compilar(ferramenta, fonemas, dicionario, voz, saida, ambiente=None):
    os.makedirs(os.path.join(saida, "espeak-ng-data"), exist_ok=True)
    trabalho = tempfile.mkdtemp()
    shutil.copy(voz, os.path.join(trabalho, "pt-br"))
    r = subprocess.run([ferramenta, fonemas, dicionario, "pt-br", saida], cwd=trabalho,
                       capture_output=True, text=True, errors="replace", env=ambiente)
    shutil.rmtree(trabalho)
    return r.returncode, r.stdout + r.stderr


def main():
    compilar_dados, registrando, raiz = sys.argv[1:4]
    origem = os.path.join(raiz, "dados", "phsource")
    dicionario = os.path.join(raiz, "dados", "dicionario")
    voz = os.path.join(raiz, "dados", "voz", "pt-br")

    tmp = tempfile.mkdtemp()
    reg = os.path.join(tmp, "fonemas.txt")
    amb = dict(os.environ, EBR_FONEMAS=reg)
    rc, log = compilar(registrando, origem, dicionario, voz, os.path.join(tmp, "antes"), amb)
    if rc != 0:
        sys.exit("a compilação original falhou:\n" + log)
    usados = set(l.rstrip("\n") for l in open(reg, encoding="latin-1") if l.strip())
    manter = usados | RESERVADOS | PELO_NOME
    print("fonemas do dicionário: %d; mantidos de início: %d" % (len(usados), len(manter)))

    textos = {a: open(os.path.join(origem, a), encoding="latin-1").read() for a in ARQUIVOS}
    todos = set()
    for t in textos.values():
        todos |= set(nome(m) for m in DEF.finditer(t))

    destino = os.path.join(tmp, "phsource")
    for volta in range(1, 200):
        shutil.rmtree(destino, ignore_errors=True)
        shutil.copytree(origem, destino)
        for a, t in textos.items():
            t2 = DEF.sub(lambda m: m.group(0) if nome(m) in manter else "", t)
            open(os.path.join(destino, a), "w", encoding="latin-1").write(t2)
        rc, log = compilar(compilar_dados, destino, dicionario, voz, os.path.join(tmp, "depois"))
        faltam = set(re.findall(r"Phoneme \[([^\]]+)\] not declared", log))
        if rc == 0 and not faltam:
            break
        if not faltam:
            sys.exit("a compilação falhou por outro motivo:\n" + log[-3000:])
        manter |= faltam
        print("volta %d: devolvidos %s" % (volta, " ".join(sorted(faltam))))
    else:
        sys.exit("não convergiu")

    if re.search(r"(?i)bad phoneme|unknown phoneme", log):
        sys.exit("o dicionário acusou fonema desconhecido:\n" + log[-3000:])

    removidos = sorted(todos - manter)
    print("definições removidas (%d): %s" % (len(removidos), " ".join(removidos)))

    # Sons: ficam só os que o compilador ainda usa.
    usados_sons = set()
    for l in open(os.path.join(tmp, "depois", "espeak-ng-data", "phondata-manifest"), encoding="latin-1"):
        p = l.split()
        if len(p) >= 3 and not l.startswith("#"):
            usados_sons.add(p[-1])
    apagados = 0
    for r, ds, fs in os.walk(destino):
        for f in fs:
            caminho = os.path.join(r, f)
            rel = os.path.relpath(caminho, destino)
            if rel in ARQUIVOS or rel == "intonation":
                continue
            base = rel[:-4] if rel.endswith(".wav") else rel
            if base not in usados_sons:
                os.remove(caminho)
                apagados += 1
    for r, ds, fs in os.walk(destino, topdown=False):
        if not os.listdir(r):
            os.rmdir(r)
    antes = os.path.getsize(os.path.join(tmp, "antes", "espeak-ng-data", "phondata"))
    depois = os.path.getsize(os.path.join(tmp, "depois", "espeak-ng-data", "phondata"))
    print("arquivos de som apagados: %d; phondata: %d -> %d bytes" % (apagados, antes, depois))

    shutil.rmtree(origem)
    shutil.copytree(destino, origem)
    shutil.rmtree(tmp)
    print("dados/phsource podado.")


if __name__ == "__main__":
    main()
