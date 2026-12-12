#!/usr/bin/env python3
# Espeak Brasil — gera as tabelas do filtro de caracteres e a lista de idiomas.
#
# Uso: gerar_tabelas.py <pasta dados> <saida .c> <saida .kt>
#
# Entradas (em dados/): bandeiras.txt, descricoes.dic, idiomas.tsv.
# Saídas: app/src/main/cpp/gerado/tabelas_filtro.c e
#         app/src/main/kotlin/br/espeakbrasil/Idiomas.kt
# O Gradle roda este script antes de compilar.
#
# A transcrição para o Latin-1 usa os dados Unicode do próprio Python
# (módulo unicodedata; licença Unicode, veja licencas/Unicode.txt).
#
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.

import os
import re
import sys
import unicodedata as ud

RI0 = 0x1F1E6  # letra regional A


def ler_tabela(caminho):
    """Lê <chave><TAB><texto>; a última ocorrência de uma chave vale."""
    tabela = {}
    with open(caminho, encoding="utf-8-sig") as f:
        for n, linha in enumerate(f, 1):
            linha = linha.rstrip("\r\n")
            if not linha or linha.startswith("#"):
                continue
            if "\t" not in linha:
                sys.exit("%s:%d: falta o TAB entre o caractere e o texto" % (caminho, n))
            chave, texto = linha.split("\t", 1)
            texto = texto.strip()
            if not chave or not texto:
                sys.exit("%s:%d: caractere ou texto vazio" % (caminho, n))
            tabela[chave] = texto
    return tabela


def eh_latin1_visivel(c):
    o = ord(c)
    return (0x20 <= o <= 0x7E) or (0xA0 <= o <= 0xFF)


# Letras do Latin-1 que o motor não sabe ler: viram a grafia usual sem elas.
LATIN1_TRANSCRITO = {"ß": "ss", "ð": "d", "Ð": "D", "þ": "th", "Þ": "Th"}

# Símbolos do Latin-1 que o motor não lê (ficava em silêncio) e que o derrubariam
# sem os dados do inglês: viram espaço. « » viram aspas retas.
LATIN1_ESPACO = {"¤", "¦", "¨", "¯", "¸"}
LATIN1_ASPAS = {"«": '"', "»": '"'}

# Transcrições à mão para o que a decomposição Unicode não resolve.
MANUAL = {
    "‘": "'", "’": "'", "‚": "'", "‛": "'",
    "“": '"', "”": '"', "„": '"', "‟": '"',
    "‹": '"', "›": '"', "⹂": '"', "〝": '"', "〞": '"', "〟": '"',
    "‐": "-", "‑": "-", "‒": "-", "–": "-", "—": "-", "―": "-",
    "−": "-", "﹘": "-", "﹣": "-", "－": "-",
    "ˆ": "^", "˜": "~", "ʼ": "'", "ʹ": "'", "ʺ": '"',
    "Œ": "OE", "œ": "oe", "ı": "i", "ȷ": "j", "ĸ": "k",
    "Ł": "L", "ł": "l", "Đ": "D", "đ": "d",
    "Ħ": "H", "ħ": "h", "Ŧ": "T", "ŧ": "t",
    "Ŀ": "L", "ŀ": "l", "ŉ": "'n",
    "…": "...",
}


def transcrever(c):
    """Equivalente Latin-1 de um caractere fora do Latin-1, ou None."""
    if c in MANUAL:
        return MANUAL[c]
    o = ord(c)
    # Algarismos de outras escritas viram algarismos comuns.
    if ud.category(c) == "Nd":
        return str(ud.decimal(c))
    d = ud.normalize("NFKD", c)
    d = "".join(x for x in d if not ud.category(x).startswith("M"))
    if d and d != c and all(eh_latin1_visivel(x) for x in d) and d.strip():
        return d
    nome = ud.name(c, "")
    m = re.match(r"LATIN (CAPITAL|SMALL) LETTER (?:DOTLESS |SMALL CAPITAL )?([A-Z])( WITH .*)?$", nome)
    if m:
        letra = m.group(2)
        return letra if m.group(1) == "CAPITAL" else letra.lower()
    return None


def limpar_texto(texto, origem):
    """Leva um texto de substituição para o Latin-1, como o filtro faria."""
    saida = []
    for c in texto:
        if eh_latin1_visivel(c):
            if c in LATIN1_TRANSCRITO:
                saida.append(LATIN1_TRANSCRITO[c])
            elif c in LATIN1_ESPACO:
                saida.append(" ")
            elif c in LATIN1_ASPAS:
                saida.append(LATIN1_ASPAS[c])
            elif c == " ":
                saida.append(" ")
            elif c == "­":
                pass
            else:
                saida.append(c)
        else:
            t = transcrever(c)
            saida.append(t if t is not None else " ")
    s = "".join(saida)
    try:
        s.encode("latin-1")
    except UnicodeEncodeError:
        sys.exit("texto fora do Latin-1 em %s: %r" % (origem, texto))
    return s


def invisivel(c):
    cat = ud.category(c)
    o = ord(c)
    if cat in ("Mn", "Me", "Cf", "Cc"):
        return True
    if 0xFE00 <= o <= 0xFE0F or 0xE0100 <= o <= 0xE01EF or 0xE0000 <= o <= 0xE007F:
        return True
    # Preenchimentos invisíveis do coreano.
    return o in (0x115F, 0x1160, 0x3164, 0xFFA0)


def faixas(predicado):
    res = []
    ini = None
    for o in range(0x100, 0x110000):
        if 0xD800 <= o <= 0xDFFF:
            ok = False
        else:
            ok = predicado(chr(o))
        if ok and ini is None:
            ini = o
        elif not ok and ini is not None:
            res.append((ini, o - 1))
            ini = None
    if ini is not None:
        res.append((ini, 0x10FFFF))
    return res


class Banco:
    def __init__(self):
        self.partes = []
        self.indice = {}
        self.tam = 0

    def add(self, s):
        if s in self.indice:
            return self.indice[s]
        pos = self.tam
        self.indice[s] = pos
        self.partes.append(s)
        self.tam += len(s.encode("latin-1")) + 1
        return pos

    def c(self):
        linhas = []
        for s in self.partes:
            b = s.encode("latin-1") + b"\0"
            linhas.append('\t"' + "".join(
                chr(x) if (0x20 <= x < 0x7F and chr(x) not in '"\\?') else "\\%03o" % x for x in b) + '"')
        return "const char ebr_textos[%d] =\n%s;\n" % (self.tam, "\n".join(linhas))


def main():
    dados, saida_c, saida_kt = sys.argv[1:4]
    bandeiras = ler_tabela(os.path.join(dados, "bandeiras.txt"))
    descricoes = ler_tabela(os.path.join(dados, "descricoes.dic"))
    banco = Banco()
    banco.add("")  # posição 0 = nada

    # 1. Bandeiras
    ri = [0] * 676
    tags = []
    for chave, texto in bandeiras.items():
        t = " " + limpar_texto(texto, "bandeiras.txt") + " "
        cps = [ord(x) for x in chave]
        if len(cps) == 2 and all(RI0 <= x < RI0 + 26 for x in cps):
            ri[(cps[0] - RI0) * 26 + (cps[1] - RI0)] = banco.add(t)
        elif cps[0] == 0x1F3F4 and cps[-1] == 0xE007F and all(0xE0020 <= x <= 0xE007E for x in cps[1:-1]):
            letras = "".join(chr(x - 0xE0000) for x in cps[1:-1])
            tags.append((letras, banco.add(t)))
        else:
            sys.exit("bandeira inválida em bandeiras.txt: %r" % chave)

    # 2. Descrições (vale também para caracteres do Latin-1)
    subst = {}  # código -> posição no banco
    latin1 = {}
    for chave, texto in descricoes.items():
        if len(chave) != 1:
            sys.exit("descricoes.dic: a chave deve ser um único caractere: %r" % chave)
        o = ord(chave)
        if o < 0x80:
            sys.exit("descricoes.dic: caracteres ASCII não são descritos: %r" % chave)
        pos = banco.add(" " + limpar_texto(texto, "descricoes.dic") + " ")
        if o <= 0xFF:
            latin1[o] = pos
        else:
            subst[o] = pos

    # 3. Transcrição para o Latin-1 (só onde não há descrição)
    n_trans = 0
    for o in range(0x100, 0x110000):
        if 0xD800 <= o <= 0xDFFF or o in subst:
            continue
        c = chr(o)
        if ud.category(c) == "Cn":
            continue
        t = transcrever(c)
        if t:
            subst[o] = banco.add(t)
            n_trans += 1

    # Tabela direta para 0xA0..0xFF: -1 manter, -2 espaço, -3 some, -4 espaço especial, >=0 texto
    l1 = []
    for o in range(0xA0, 0x100):
        c = chr(o)
        if o in latin1:
            l1.append(latin1[o])
        elif c in LATIN1_TRANSCRITO:
            l1.append(banco.add(LATIN1_TRANSCRITO[c]))
        elif c in LATIN1_ASPAS:
            l1.append(banco.add(LATIN1_ASPAS[c]))
        elif c in LATIN1_ESPACO:
            l1.append(-2)
        elif o == 0xA0:
            l1.append(-4)
        elif o == 0xAD:
            l1.append(-3)
        else:
            l1.append(-1)

    # Recomposição: letra + acento combinante = letra acentuada do Latin-1
    comp = []
    for o in range(0xC0, 0x100):
        d = ud.normalize("NFD", chr(o))
        if len(d) == 2 and 0x300 <= ord(d[1]) <= 0x36F:
            comp.append((ord(d[0]), ord(d[1]), o))
    comp.sort()

    inv = faixas(invisivel)
    esp = faixas(lambda c: ud.category(c) == "Zs")
    linha = faixas(lambda c: ud.category(c) in ("Zl", "Zp"))

    cps = sorted(subst)
    out = []
    out.append("/* Gerado por ferramentas/gerar_tabelas.py a partir de dados/bandeiras.txt e\n"
               "   dados/descricoes.dic (Unicode %s) — não edite. */\n" % ud.unidata_version)
    out.append('#include "filtro_tabelas.h"\n\n')
    out.append(banco.c())
    out.append("\nconst int32_t ebr_latin1[96] = {%s};\n" % ",".join(map(str, l1)))
    out.append("\nconst uint16_t ebr_ri[676] = {%s};\n" % ",".join(map(str, ri)))
    out.append("\nconst EbrTag ebr_tags[] = {%s};\nconst int ebr_n_tags = %d;\n" % (
        ",".join('{"%s",%d}' % (l, p) for l, p in tags) or "{\"\",0}", len(tags)))
    out.append("\nconst uint32_t ebr_subst_cp[%d] = {%s};\n" % (len(cps), ",".join(map(str, cps))))
    out.append("const uint16_t ebr_subst_pos[%d] = {%s};\n" % (len(cps), ",".join(str(subst[o]) for o in cps)))
    out.append("const int ebr_n_subst = %d;\n" % len(cps))
    out.append("\nconst uint16_t ebr_comp[%d][3] = {%s};\nconst int ebr_n_comp = %d;\n" % (
        len(comp), ",".join("{%d,%d,%d}" % x for x in comp), len(comp)))
    for nome, fx in (("inv", inv), ("esp", esp), ("linha", linha)):
        out.append("\nconst uint32_t ebr_%s[%d][2] = {%s};\nconst int ebr_n_%s = %d;\n" % (
            nome, len(fx), ",".join("{%d,%d}" % x for x in fx), nome, len(fx)))
    if banco.tam > 0xFFFF:
        sys.exit("banco de textos grande demais: as posições são de 16 bits")
    os.makedirs(os.path.dirname(saida_c), exist_ok=True)
    with open(saida_c, "w", encoding="utf-8") as f:
        f.write("".join(out))

    # Idiomas: dados/idiomas.tsv, gerado por ferramentas/idiomas/GerarIdiomas.java com os
    # códigos de três letras já calculados; aqui só vira tabela Kotlin.
    cols = [[] for _ in range(6)]
    with open(os.path.join(dados, "idiomas.tsv"), encoding="utf-8") as f:
        for l in f:
            l = l.rstrip("\r\n")
            if not l or l.startswith("#"):
                continue
            partes = l.split("\t")
            if len(partes) != 6:
                sys.exit("idiomas.tsv: linha com %d colunas: %r" % (len(partes), l))
            for k in range(6):
                cols[k].append(partes[k])
    idiomas = cols[0]
    nomes_kt = ["IDIOMA_NOME", "IDIOMA_LINGUA", "IDIOMA_PAIS", "IDIOMA_VARIANTE", "IDIOMA_LINGUA3", "IDIOMA_PAIS3"]
    os.makedirs(os.path.dirname(saida_kt), exist_ok=True)
    with open(saida_kt, "w", encoding="utf-8") as f:
        f.write("// Gerado por ferramentas/gerar_tabelas.py a partir de dados/idiomas.tsv — não edite.\n")
        f.write("// Os idiomas que o eSpeak declara; todos são falados com as regras do português brasileiro.\n")
        f.write("package br.espeakbrasil\n\n")
        for nome, col in zip(nomes_kt, cols):
            f.write("@JvmField internal val %s = arrayOf(%s)\n\n" % (nome, ", ".join('"%s"' % x for x in col)))
    print("Tabelas: %d bandeiras, %d descrições, %d transcrições, %d bytes de texto, %d idiomas" % (
        len(bandeiras), len(descricoes), n_trans, banco.tam, len(idiomas)))


if __name__ == "__main__":
    main()
