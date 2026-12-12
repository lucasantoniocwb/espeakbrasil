// Espeak Brasil — aplicativo.
// Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
import java.util.Properties

plugins {
    id("com.android.application")
}

val raiz = rootProject.projectDir
val chave = Properties().apply {
    val f = raiz.resolve("chave/chave.properties")
    if (f.exists()) f.inputStream().use { load(it) }
}

android {
    namespace = "br.espeakbrasil"
    compileSdk {
        version = release(37) { minorApiLevel = 2 }
    }
    buildToolsVersion = "37.0.0"
    ndkVersion = "30.0.16248370"

    defaultConfig {
        applicationId = "io.github.lucasantoniocwb.espeakbrasil"
        minSdk = 24
        targetSdk = 37
        versionCode = 5
        versionName = "1.4"
        ndk {
            abiFilters += "arm64-v8a"
        }
    }

    signingConfigs {
        create("espeakbrasil") {
            if (chave.isNotEmpty()) {
                storeFile = raiz.resolve(chave.getProperty("arquivo"))
                storePassword = chave.getProperty("senha")
                keyAlias = chave.getProperty("apelido")
                keyPassword = chave.getProperty("senha")
                enableV1Signing = false
                enableV2Signing = true
                enableV3Signing = true
            }
        }
    }

    buildTypes {
        release {
            vcsInfo.include = false
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
            if (chave.isNotEmpty()) signingConfig = signingConfigs.getByName("espeakbrasil")
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "4.1.2"
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = false // biblioteca sem compressão, lida direto do instalador
        }
        resources {
            // Metadados do Kotlin usados só por reflexão, que o aplicativo não usa.
            excludes += setOf("kotlin/**", "META-INF/*.version", "META-INF/**/*.kotlin_module")
        }
    }

    // Sem o bloco de metadados de dependências do Google dentro do APK.
    dependenciesInfo {
        includeInApk = false
        includeInBundle = false
    }

    buildFeatures {
        buildConfig = false
        resValues = false
    }
}

// As tabelas do filtro e a lista de idiomas são geradas dos arquivos em dados/ a cada compilação.
val gerarTabelas = tasks.register<Exec>("gerarTabelas") {
    val script = raiz.resolve("ferramentas/gerar_tabelas.py")
    val dados = raiz.resolve("dados")
    val saidaC = file("src/main/cpp/gerado/tabelas_filtro.c")
    val saidaKt = file("src/main/kotlin/br/espeakbrasil/Idiomas.kt")
    inputs.files(script, dados.resolve("bandeiras.txt"), dados.resolve("descricoes.dic"), dados.resolve("idiomas.tsv"))
    outputs.files(saidaC, saidaKt)
    commandLine("python3", "-I", script.path, dados.path, saidaC.path, saidaKt.path)
}
tasks.named("preBuild") { dependsOn(gerarTabelas) }

// Sem as verificações de nulo que o Kotlin insere em cada chamada (o código já trata os nulos).
kotlin {
    compilerOptions {
        freeCompilerArgs.addAll("-Xno-param-assertions", "-Xno-call-assertions", "-Xno-receiver-assertions")
    }
}
