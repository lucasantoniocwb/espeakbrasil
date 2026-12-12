/*
 * Espeak Brasil — o mecanismo de voz do Android.
 *
 * Declara todos os idiomas do eSpeak, mas fala qualquer texto com as regras do português
 * brasileiro. A velocidade enviada pelo Android ou pelo leitor de tela é ignorada: vale a
 * salva na tela do aplicativo. O tom vem só do Android, em cada fala (inclusive as mudanças
 * de tom do TalkBack). A inflexão fica no padrão do eSpeak: o Android não tem esse ajuste.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
package br.espeakbrasil

import android.media.AudioFormat
import android.speech.tts.SynthesisCallback
import android.speech.tts.SynthesisRequest
import android.speech.tts.TextToSpeech
import android.speech.tts.TextToSpeechService
import android.speech.tts.Voice

/** Inflexão: o padrão do eSpeak (o Android não tem esse ajuste). */
private const val INFLEXAO = 50

class Servico : TextToSpeechService() {
    private var taxa = 22050
    private var bloco = ByteArray(0)
    private var pronto = false

    // Só o fio de síntese mexe nestes dois.
    private var saida: SynthesisCallback? = null
    private var maximo = 0

    @Volatile private var idioma = arrayOf("por", "BRA", "")

    override fun onCreate() {
        // O motor começa antes de o Android poder pedir qualquer fala.
        val t = Motor.iniciar()
        if (t > 0) {
            taxa = t
            pronto = true
        }
        bloco = ByteArray(Motor.bytesPorBloco())
        // Lê as configurações agora, e não na primeira fala.
        Config.valores(this)
        super.onCreate()
    }

    override fun onIsLanguageAvailable(lang: String?, country: String?, variant: String?): Int {
        val g = IntArray(1)
        Vozes.procurar(lang, country, variant, g)
        return g[0]
    }

    override fun onGetLanguage(): Array<String> = idioma

    override fun onLoadLanguage(lang: String?, country: String?, variant: String?): Int {
        val g = IntArray(1)
        val i = Vozes.procurar(lang, country, variant, g)
        if (i >= 0) idioma = arrayOf(IDIOMA_LINGUA3[i], IDIOMA_PAIS3[i], IDIOMA_VARIANTE[i])
        return g[0]
    }

    override fun onGetVoices(): List<Voice> = Vozes.vozes()

    override fun onIsValidVoiceName(voiceName: String?): Int =
        if (Vozes.existe(voiceName)) TextToSpeech.SUCCESS else TextToSpeech.ERROR

    override fun onLoadVoice(voiceName: String?): Int =
        if (Vozes.existe(voiceName)) TextToSpeech.SUCCESS else TextToSpeech.ERROR

    override fun onGetDefaultVoiceNameFor(lang: String?, country: String?, variant: String?): String? {
        val i = Vozes.procurar(lang, country, variant, IntArray(1))
        return if (i >= 0) IDIOMA_NOME[i] else null
    }

    override fun onStop() {
        Motor.parar()
    }

    override fun onSynthesizeText(request: SynthesisRequest?, callback: SynthesisCallback?) {
        if (request == null || callback == null) return
        // Se o motor não iniciou, o Android é avisado e pode usar outra voz.
        if (!pronto) {
            callback.error(TextToSpeech.ERROR_SYNTHESIS)
            return
        }
        val texto = request.charSequenceText?.toString() ?: ""
        if (callback.start(taxa, AudioFormat.ENCODING_PCM_16BIT, 1) != TextToSpeech.SUCCESS) return
        val v = Config.valores(this)
        saida = callback
        maximo = callback.maxBufferSize
        val r = try {
            Motor.falar(texto, v.velocidadeReal(), tomDoAndroid(request.pitch), INFLEXAO, v.volume, this, bloco)
        } finally {
            saida = null
        }
        // 0: terminou; 1: interrompido; negativo: erro do motor, informado ao Android.
        if (r < 0) callback.error(TextToSpeech.ERROR_SYNTHESIS) else callback.done()
    }

    /**
     * O Android manda o tom como multiplicador da frequência da voz (100 = normal, 200 = o dobro).
     * No eSpeak, o tom 50 é a frequência normal e cada 50 pontos dobram ou dividem por dois a
     * frequência (tabela pitch_adjust_tab em wavegen.c): tom = 50 + 50 × log2(multiplicador).
     */
    private fun tomDoAndroid(pitch: Int): Int {
        if (pitch <= 0) return 0
        val t = Math.round(50.0 + 50.0 * Math.log(pitch / 100.0) / Math.log(2.0)).toInt()
        return Math.max(0, Math.min(100, t))
    }

    /** Chamado pelo código nativo a cada pedaço de áudio; false interrompe a fala. */
    @Suppress("unused")
    fun aoAudio(bytes: Int): Boolean {
        val s = saida ?: return false
        var pos = 0
        while (pos < bytes) {
            val n = Math.min(maximo, bytes - pos)
            if (s.audioAvailable(bloco, pos, n) != TextToSpeech.SUCCESS) return false
            pos += n
        }
        return true
    }
}
