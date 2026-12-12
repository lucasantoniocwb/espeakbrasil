/*
 * Espeak Brasil — acesso ao motor nativo (app/src/main/cpp/ponte.c).
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
package br.espeakbrasil

internal object Motor {
    init {
        System.loadLibrary("espeakbrasil")
    }

    /** Inicia o motor; devolve a taxa de amostragem (ou um valor negativo). */
    @JvmStatic external fun iniciar(): Int

    /** Tamanho, em bytes, do maior pedaço de áudio que o motor entrega. */
    @JvmStatic external fun bytesPorBloco(): Int

    /**
     * Fala um texto no fio de quem chama. Cada pedaço de áudio é copiado em [bloco] e
     * entregue a [alvo].aoAudio(bytes). Devolve 0 (terminou), 1 (interrompido) ou negativo (erro).
     */
    @JvmStatic external fun falar(
        texto: String, velocidade: Int, tom: Int, inflexao: Int, volume: Int,
        alvo: Servico, bloco: ByteArray,
    ): Int

    /** Interrompe a fala em andamento; pode ser chamada de qualquer fio. */
    @JvmStatic external fun parar()
}
