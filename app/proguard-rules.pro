# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira
# SPDX-License-Identifier: GPL-3.0-or-later
# Espeak Brasil
# Chamado pelo código nativo (ponte.c) pelo nome.
-keepclassmembers class br.espeakbrasil.Servico {
    boolean aoAudio(int);
}
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}
