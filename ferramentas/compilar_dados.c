/*
 * Espeak Brasil — compilador dos dados de voz (roda no computador, não no celular).
 *
 * Uso: compilar_dados <fonemas> <dicionario> <arquivo-da-voz> <saida>
 *
 * Compila, a partir das fontes em dados/, os arquivos binários que o motor usa:
 * intonations, phontab, phonindex, phondata e pt_dict. Eles são gravados em
 * <saida>/espeak-ng-data/ e depois embutidos na biblioteca por embutir.py.
 *
 * Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>

static int falhou(const char *etapa, espeak_ng_STATUS r, espeak_ng_ERROR_CONTEXT ctx)
{
	fprintf(stderr, "Falha em %s:\n", etapa);
	espeak_ng_PrintStatusCodeMessage(r, stderr, ctx);
	espeak_ng_ClearErrorContext(&ctx);
	return EXIT_FAILURE;
}

int main(int argc, char **argv)
{
	if (argc != 5) {
		fprintf(stderr, "Uso: %s <fonemas> <dicionario> <arquivo-da-voz> <saida>\n", argv[0]);
		return EXIT_FAILURE;
	}
	const char *fonemas = argv[1];
	const char *voz = argv[3];
	const char *saida = argv[4];
	char dicionario[1024];
	snprintf(dicionario, sizeof(dicionario), "%s/", argv[2]);

	espeak_ng_ERROR_CONTEXT ctx = NULL;
	espeak_ng_STATUS r;

	espeak_ng_InitializePath(saida);

	if ((r = espeak_ng_CompileIntonationPath(fonemas, NULL, stdout, &ctx)) != ENS_OK)
		return falhou("entonação", r, ctx);
	if ((r = espeak_ng_CompilePhonemeDataPath(22050, fonemas, NULL, stdout, &ctx)) != ENS_OK)
		return falhou("fonemas", r, ctx);
	if ((r = espeak_ng_Initialize(&ctx)) != ENS_OK)
		return falhou("inicialização", r, ctx);
	if ((r = espeak_ng_SetVoiceByFile(voz)) != ENS_OK)
		return falhou("voz", r, ctx);
	if ((r = espeak_ng_CompileDictionary(dicionario, "pt", stdout, 0, &ctx)) != ENS_OK)
		return falhou("dicionário", r, ctx);

	espeak_ng_Terminate();
	return EXIT_SUCCESS;
}
