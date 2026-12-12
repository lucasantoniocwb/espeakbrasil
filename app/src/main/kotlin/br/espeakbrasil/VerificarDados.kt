/*
 * Espeak Brasil — responde ao Android quais idiomas o mecanismo tem (todos já instalados).
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
package br.espeakbrasil

import android.app.Activity
import android.content.Intent
import android.os.Bundle
import android.speech.tts.TextToSpeech

class VerificarDados : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val disponiveis = ArrayList<String>(IDIOMA_NOME.size)
        for (i in IDIOMA_NOME.indices) disponiveis.add(Vozes.rotulo(i))
        setResult(
            TextToSpeech.Engine.CHECK_VOICE_DATA_PASS,
            Intent()
                .putStringArrayListExtra(TextToSpeech.Engine.EXTRA_AVAILABLE_VOICES, disponiveis)
                .putStringArrayListExtra(TextToSpeech.Engine.EXTRA_UNAVAILABLE_VOICES, ArrayList()),
        )
        finish()
    }
}
