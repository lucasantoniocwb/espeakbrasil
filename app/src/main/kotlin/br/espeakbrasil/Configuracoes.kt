/*
 * Espeak Brasil — a tela do aplicativo. Só controles comuns do Android.
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */
package br.espeakbrasil

import android.app.Activity
import android.content.ActivityNotFoundException
import android.content.Intent
import android.os.Bundle
import android.provider.Settings
import android.text.InputFilter
import android.text.InputType
import android.view.View
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView

class Configuracoes : Activity(), View.OnClickListener {
    private var lista: LinearLayout? = null
    private var velocidade: EditText? = null
    private var aumento: CheckBox? = null
    private var volume: EditText? = null
    private var salvar: Button? = null
    private var abrirAndroid: Button? = null
    private var padrao: Button? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val margem = (16 * resources.displayMetrics.density).toInt()
        val l = LinearLayout(this)
        l.orientation = LinearLayout.VERTICAL
        l.setPadding(margem, margem, margem, margem)
        lista = l

        texto("Velocidade: de 80 a 450. Padrão: 175.")
        velocidade = caixa()
        val a = CheckBox(this)
        a.text = "Aumento especial de velocidade"
        l.addView(a)
        aumento = a
        texto("Volume: de 0 a 200. Padrão: 100. Zero volta ao padrão.")
        volume = caixa()
        salvar = botao("Salvar")
        abrirAndroid = botao("Abrir configurações de voz do Android")
        padrao = botao("Voltar ao padrão")
        // Aviso legal pedido pela GPL versão 3 (seção 5, item d) em telas interativas.
        texto(
            "Espeak Brasil " + versao() + ". Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira; baseado no eSpeak NG, " +
                "Copyright (C) 2005 a 2017 Jonathan Duddington, Reece H. Dunn e colaboradores. " +
                "Software livre: você pode redistribuí-lo e modificá-lo nos termos da GNU General " +
                "Public License, versão 3 ou posterior. Sem nenhuma garantia. " +
                "Licença: https://www.gnu.org/licenses/gpl-3.0.html",
        )
        texto(
            "\nSe este aplicativo é útil para você, peço que ajude os animais. Não maltrate. " +
                "Não seja indiferente à dor deles. Dê alimento aos animais abandonados, apoie os " +
                "abrigos, doe um saco de ração, adote com amor e pratique a guarda responsável. " +
                "Eles são nossos irmãos.",
        )

        val rolagem = ScrollView(this)
        rolagem.fitsSystemWindows = true
        rolagem.addView(l)
        setContentView(rolagem)
        mostrar(Config.valores(this))
    }

    private fun texto(s: String) {
        val t = TextView(this)
        t.text = s
        lista?.addView(t)
    }

    @Suppress("DEPRECATION") // a forma nova só existe a partir do Android 13
    private fun versao(): String =
        try {
            packageManager.getPackageInfo(packageName, 0).versionName ?: ""
        } catch (e: Exception) {
            ""
        }

    private fun caixa(): EditText {
        val e = EditText(this)
        e.inputType = InputType.TYPE_CLASS_NUMBER
        e.filters = arrayOf<InputFilter>(InputFilter.LengthFilter(3))
        e.isSingleLine = true
        lista?.addView(e)
        return e
    }

    private fun botao(s: String): Button {
        val b = Button(this)
        b.text = s
        b.setOnClickListener(this)
        lista?.addView(b)
        return b
    }

    override fun onClick(v: View?) {
        when (v) {
            salvar -> salvar()
            abrirAndroid -> abrirAndroid()
            padrao -> voltarAoPadrao()
        }
    }

    private fun mostrar(v: Valores) {
        velocidade?.setText(v.velocidade.toString())
        aumento?.isChecked = v.aumento
        volume?.setText(v.volume.toString())
    }

    /** Lê os algarismos da caixa; caixa vazia: o padrão. Os limites vêm de Config.corrigir. */
    private fun ler(caixa: EditText?, padrao: Int): Int {
        val t = caixa?.text ?: return padrao
        var n = 0
        var achou = false
        for (i in 0 until t.length) {
            val c = t[i]
            if (c in '0'..'9') {
                n = n * 10 + (c - '0')
                achou = true
            }
        }
        return if (achou) n else padrao
    }

    private fun salvar() {
        val p = Config.PADRAO
        Config.salvar(this, Valores(ler(velocidade, p.velocidade), aumento?.isChecked == true, ler(volume, p.volume)))
        mostrar(Config.valores(this))
    }

    private fun voltarAoPadrao() {
        Config.salvar(this, Config.PADRAO)
        mostrar(Config.PADRAO)
    }

    private fun abrirAndroid() {
        try {
            startActivity(Intent("com.android.settings.TTS_SETTINGS"))
        } catch (e: ActivityNotFoundException) {
            try {
                startActivity(Intent(Settings.ACTION_SETTINGS))
            } catch (e2: ActivityNotFoundException) {
            }
        }
    }
}
