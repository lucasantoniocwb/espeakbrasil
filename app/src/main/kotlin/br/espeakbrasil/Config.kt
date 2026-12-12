/*
 * Espeak Brasil — os valores da voz, guardados onde o Android lê antes do primeiro desbloqueio.
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
package br.espeakbrasil

import android.content.Context
import android.content.SharedPreferences

/** Valores da voz, nas unidades do eSpeak. */
internal class Valores(
    @JvmField val velocidade: Int, // palavras por minuto, 80 a 450
    @JvmField val aumento: Boolean, // aumento especial de velocidade: multiplica por 3
    @JvmField val volume: Int, // 1 a 200
) {
    fun velocidadeReal(): Int = if (aumento) velocidade * 3 else velocidade
}

internal object Config {
    const val VELOCIDADE_MIN = 80
    const val VELOCIDADE_MAX = 450
    const val VOLUME_MAX = 200

    /** Os padrões do eSpeak. */
    @JvmField val PADRAO = Valores(175, false, 100)

    // O serviço de voz e a tela rodam no mesmo processo: os valores ficam na memória e
    // só são lidos do disco uma vez, quando o processo começa.
    @Volatile private var atual: Valores? = null

    fun valores(contexto: Context): Valores = atual ?: carregar(contexto)

    @Synchronized
    private fun carregar(contexto: Context): Valores {
        val a = atual
        if (a != null) return a
        val p = preferencias(contexto)
        val v = corrigir(
            p.getInt("velocidade", PADRAO.velocidade),
            p.getBoolean("aumento", PADRAO.aumento),
            p.getInt("volume", PADRAO.volume),
        )
        atual = v
        return v
    }

    /** Põe cada valor dentro dos limites; volume zero volta ao padrão. */
    fun corrigir(velocidade: Int, aumento: Boolean, volume: Int): Valores {
        val vel = Math.max(VELOCIDADE_MIN, Math.min(VELOCIDADE_MAX, velocidade))
        var vol = Math.max(0, Math.min(VOLUME_MAX, volume))
        if (vol == 0) vol = PADRAO.volume
        return Valores(vel, aumento, vol)
    }

    fun salvar(contexto: Context, v: Valores) {
        val c = corrigir(v.velocidade, v.aumento, v.volume)
        atual = c
        preferencias(contexto).edit()
            .putInt("velocidade", c.velocidade)
            .putBoolean("aumento", c.aumento)
            .putInt("volume", c.volume)
            .remove("tom") // da versão 1.1; o tom vem só do Android
            .remove("inflexao")
            .apply()
    }

    private fun preferencias(contexto: Context): SharedPreferences =
        contexto.createDeviceProtectedStorageContext().getSharedPreferences("voz", Context.MODE_PRIVATE)
}
