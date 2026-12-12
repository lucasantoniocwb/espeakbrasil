# Espeak Brasil

Mecanismo de voz para Android baseado no eSpeak NG 1.52.0, só com o português do
Brasil. Funciona com o TalkBack e com qualquer aplicativo que use a voz do sistema.

## Instalar

Baixe o instalador na seção Releases
(<https://github.com/lucasantoniocwb/espeakbrasil/releases>). Requer Android 7.0 ou
mais novo, em celular de 64 bits (ARM64).

Depois de instalar, escolha "Espeak Brasil" como mecanismo preferido nas
configurações de voz do Android.

## Como funciona

- Fala qualquer texto, em qualquer idioma, com as regras do português do Brasil. Para
  o Android, ele declara todos os idiomas do eSpeak; assim o TalkBack nunca troca de
  voz no meio da leitura.
- Os dados da voz vão dentro do próprio aplicativo. A voz funciona sem internet e
  antes do primeiro desbloqueio do celular.
- Não pede nenhuma permissão e não usa a rede.
- Emojis, bandeiras e símbolos são lidos pelo nome em português. Para mudar esses
  nomes, edite `dados/bandeiras.txt` e `dados/descricoes.dic` e compile de novo.

## A tela

- **Velocidade:** de 80 a 450 palavras por minuto. Padrão: 175.
- **Aumento especial de velocidade:** multiplica a velocidade por 3, como no NVDA.
- **Volume:** de 0 a 200. Padrão: 100.

O tom vem sempre do Android e do TalkBack. Os valores só valem depois de salvos.

## O que muda em relação ao eSpeak NG

- Só o português do Brasil: saíram os outros idiomas, as variantes, os sintetizadores
  Klatt e speechPlayer, o MBROLA, o SSML e os programas de linha de comando.
- Antes de chegar ao motor, o texto passa por um filtro que converte tudo para o
  Latin-1 e troca emojis e símbolos por nomes.
- Entrou a biblioteca Sonic, para o aumento especial de velocidade.
- Entraram as correções de segurança do eSpeak NG posteriores à versão 1.52.0.

Cada mudança no código do eSpeak NG está marcada com o comentário "Espeak Brasil" no
próprio arquivo.

## Compilar

Precisa do JDK 17 ou mais novo, do Python 3 e do SDK do Android com a plataforma
37.2, as build-tools 37.0.0, o NDK 30.0.16248370 e o CMake 4.1.2. Informe onde está
o SDK pela variável `ANDROID_HOME` ou num arquivo `local.properties` com a linha
`sdk.dir=/caminho/do/sdk`. Depois rode:

    ./gradlew assembleRelease

O instalador sai em `app/build/outputs/apk/release/`.

Para mudar a pronúncia, edite os arquivos de `dados/` e rode
`ferramentas/gerar_dados.sh`, que precisa de um compilador C e do Python 3.

## Licença

Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Baseado no eSpeak NG,
Copyright (C) 2005 a 2017 Jonathan Duddington, Reece H. Dunn e colaboradores.

O Espeak Brasil é software livre: você pode redistribuí-lo e modificá-lo nos termos
da GNU General Public License, publicada pela Free Software Foundation, na versão 3
da licença ou, a seu critério, em qualquer versão posterior. O texto completo está no
arquivo `COPYING`.

Este programa é distribuído na esperança de que seja útil, mas SEM NENHUMA GARANTIA,
nem mesmo a garantia implícita de COMERCIABILIDADE ou de ADEQUAÇÃO A UM PROPÓSITO
ESPECÍFICO.

Os componentes de terceiros e as suas licenças estão listados em `AVISOS.md`. Os
arquivos `gradlew`, `gradlew.bat` e `gradle/wrapper/` são do Gradle, sob a Apache
License, versão 2.0.
