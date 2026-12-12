# Avisos de direitos autorais e licenças

O Espeak Brasil é distribuído sob a **GNU General Public License, versão 3 ou posterior**
(`licencas/GPL-3.0.txt`). É uma versão modificada do eSpeak NG; as mudanças estão descritas
no `LEIAME.md` e marcadas com "Espeak Brasil" nos arquivos alterados (novembro de 2026).

Componentes incluídos:

- **eSpeak NG 1.52.0** (motor e dados de voz do português) — Copyright (C) 2005 a 2015
  Jonathan Duddington; Copyright (C) 2013 a 2017 Reece H. Dunn; e demais colaboradores
  indicados no início de cada arquivo.
  GPL versão 3 ou posterior. <https://github.com/espeak-ng/espeak-ng>
- **ucd-tools** (dados de caracteres Unicode) — Copyright (C) 2012 a 2018, 2021 Reece H. Dunn.
  GPL versão 3 ou posterior; contém dados da Unicode (`licencas/Unicode.txt`). Fica em
  `ferramentas/ucd/fontes/` e gera a tabela reduzida `gerado/ucd_latin1.c`, que vai no aplicativo.
- **ieee80.c** (parte do eSpeak NG) — licença BSD de 2 cláusulas (`licencas/BSD-2-Clause.txt`).
- **Sonic** (aumento especial de velocidade) — Copyright (C) 2010 Bill Cox.
  Apache 2.0 (`licencas/Apache-2.0.txt`), compatível com a GPL versão 3.
  <https://github.com/waywardgeek/sonic>
- **Nomes de bandeiras, emojis e símbolos** (`dados/bandeiras.txt`, `dados/descricoes.dic`) —
  tirados do NVDA (NV Access e colaboradores; GPL versão 2 ou posterior, usada aqui sob a
  versão 3), que por sua vez usa os nomes da CLDR, da Unicode (`licencas/Unicode.txt`).
  Os nomes de ±, ¬, © e ® vêm do arquivo de símbolos do português do NVDA.
- **Tabelas de transcrição para o Latin-1** (`gerado/tabelas_filtro.c`) — geradas a partir dos
  dados Unicode (`licencas/Unicode.txt`).

O código novo do Espeak Brasil (aplicativo em Kotlin, filtro, ponte, ferramentas e testes) é
Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira, GPL versão 3 ou posterior.

Este programa é distribuído na esperança de que seja útil, mas SEM NENHUMA GARANTIA; sem
mesmo a garantia implícita de COMERCIABILIDADE ou ADEQUAÇÃO A UM PROPÓSITO ESPECÍFICO.
Veja a GNU General Public License para mais detalhes.
