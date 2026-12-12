/*
 * Espeak Brasil — os idiomas declarados ao Android. Todos usam a mesma voz:
 * as regras do português brasileiro.
 *
 * A tabela (Idiomas.kt) já vem com os códigos de três letras calculados na compilação
 * (ferramentas/idiomas/GerarIdiomas.java): o aparelho não converte nada.
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
@file:Suppress("DEPRECATION") // construtor de Locale: o único que existe em todas as versões

package br.espeakbrasil

import android.speech.tts.TextToSpeech
import android.speech.tts.Voice
import java.util.Collections
import java.util.Locale
import java.util.MissingResourceException

internal object Vozes {
    @Volatile private var vozes: List<Voice>? = null

    /** As vozes, uma por idioma; montadas uma vez, na primeira vez que o Android pede. */
    fun vozes(): List<Voice> {
        var v = vozes
        if (v == null) {
            val lista = ArrayList<Voice>(IDIOMA_NOME.size)
            val nenhum = Collections.emptySet<String>()
            for (i in IDIOMA_NOME.indices) {
                lista.add(Voice(IDIOMA_NOME[i], locale(i), Voice.QUALITY_NORMAL, Voice.LATENCY_VERY_LOW, false, nenhum))
            }
            v = lista
            vozes = v
        }
        return v
    }

    fun locale(i: Int) = Locale(IDIOMA_LINGUA[i], IDIOMA_PAIS[i], IDIOMA_VARIANTE[i])

    fun existe(nome: String?): Boolean {
        if (nome == null) return false
        for (n in IDIOMA_NOME) if (n == nome) return true
        return false
    }

    /** No formato que o Android espera da verificação de dados: "por-BRA". */
    fun rotulo(i: Int): String {
        var r = IDIOMA_LINGUA3[i]
        if (IDIOMA_PAIS3[i].isNotEmpty()) r += "-" + IDIOMA_PAIS3[i]
        if (IDIOMA_VARIANTE[i].isNotEmpty()) r += "-" + IDIOMA_VARIANTE[i]
        return r
    }

    private fun iso3Lingua(l: Locale) = try { l.isO3Language } catch (e: MissingResourceException) { l.language }
    private fun iso3Pais(l: Locale) = try { l.isO3Country } catch (e: MissingResourceException) { l.country }

    /**
     * O índice do idioma declarado que melhor corresponde ao pedido, ou -1.
     * Em [grau][0] fica o grau de correspondência (constantes LANG_* de TextToSpeech).
     */
    fun procurar(lingua: String?, pais: String?, variante: String?, grau: IntArray): Int {
        // O Android costuma mandar os códigos de três letras; aí não há conversão.
        val l = lingua ?: ""
        val p = pais ?: ""
        val q = Locale(l, p, variante ?: "")
        val ql = if (l.length == 3) l.lowercase(Locale.ROOT) else iso3Lingua(q)
        val qp = if (p.length == 3) p.uppercase(Locale.ROOT) else iso3Pais(q)
        val qv = q.variant
        var melhor = -1
        var g = TextToSpeech.LANG_NOT_SUPPORTED
        for (i in IDIOMA_NOME.indices) {
            if (IDIOMA_LINGUA3[i] != ql) continue
            val gi = when {
                IDIOMA_PAIS3[i] != qp -> TextToSpeech.LANG_AVAILABLE
                IDIOMA_VARIANTE[i] != qv -> TextToSpeech.LANG_COUNTRY_AVAILABLE
                else -> TextToSpeech.LANG_COUNTRY_VAR_AVAILABLE
            }
            if (gi > g) {
                g = gi
                melhor = i
                if (gi == TextToSpeech.LANG_COUNTRY_VAR_AVAILABLE) break
            }
        }
        grau[0] = g
        return melhor
    }
}
