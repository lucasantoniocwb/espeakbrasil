// Espeak Brasil — converte os nomes de idioma do eSpeak (dados/idiomas.txt) nos idiomas do
// Android, com os códigos de três letras já calculados (dados/idiomas.tsv). Assim, o aparelho
// não faz nenhuma conversão: só lê a tabela gerada.
//
// Uso: java ferramentas/idiomas/GerarIdiomas.java dados/idiomas.txt dados/idiomas.tsv
//
// A conversão segue a do aplicativo eSpeak original. Os idiomas que não têm código de três
// letras (o Android os recusaria) ficam de fora.
// Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.LinkedHashSet;
import java.util.Locale;
import java.util.Map;
import java.util.MissingResourceException;

public class GerarIdiomas {
    @SuppressWarnings("deprecation")
    static final Map<String, Locale> CORRECOES = Map.of(
            "cmn", new Locale("zh"),
            "en-029", new Locale("en", "JM"),
            "es-419", new Locale("es", "MX"),
            "hy-arevmda", new Locale("hy", "AM", "arevmda"),
            "yue", new Locale("zh", "HK"));

    @SuppressWarnings("deprecation")
    static Locale locale(String nome) {
        Locale c = CORRECOES.get(nome);
        if (c != null) return c;
        String[] p = nome.split("-");
        switch (p.length) {
            case 1: return new Locale(p[0]);
            case 2: return new Locale(p[0], p[1]);
            case 3: return new Locale(p[0], p[1], p[2]);
            case 4: return new Locale(p[0], p[1], p[3]);
            default: return null;
        }
    }

    public static void main(String[] args) throws Exception {
        LinkedHashSet<String> nomes = new LinkedHashSet<>();
        for (String l : Files.readAllLines(Path.of(args[0]), StandardCharsets.UTF_8)) {
            l = l.strip();
            if (!l.isEmpty() && !l.startsWith("#")) nomes.add(l);
        }
        int n = 0;
        try (PrintWriter w = new PrintWriter(Files.newBufferedWriter(Path.of(args[1]), StandardCharsets.UTF_8))) {
            w.println("# Gerado por ferramentas/idiomas/GerarIdiomas.java a partir de dados/idiomas.txt.");
            w.println("# nome do eSpeak, idioma, país, variante, idioma em 3 letras, país em 3 letras");
            for (String nome : nomes) {
                Locale l = locale(nome);
                if (l == null) continue;
                String i3, p3;
                try {
                    i3 = l.getISO3Language();
                    p3 = l.getISO3Country();
                } catch (MissingResourceException e) {
                    continue;
                }
                if (i3.isEmpty() || (p3.isEmpty() && !l.getCountry().isEmpty())) continue;
                w.println(String.join("\t", nome, l.getLanguage(), l.getCountry(), l.getVariant(), i3, p3));
                n++;
            }
        }
        System.out.println(n + " idiomas de " + nomes.size());
    }
}
