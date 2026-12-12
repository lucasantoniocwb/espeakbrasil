# Espeak Brasil — biblioteca nativa: motor eSpeak NG reduzido ao português brasileiro,
# filtro de caracteres, dados de voz embutidos, tabelas Unicode do Latin-1 e a ponte com o Kotlin.
# Copyright (C) 2026 Lucas Antonio Ferreira de Oliveira. Licença: GPL versão 3 ou posterior.

cmake_minimum_required(VERSION 3.22)
project(espeakbrasil C)

file(GLOB MOTOR CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/espeak/libespeak-ng/*.c")

add_library(espeakbrasil SHARED
	ponte.c
	motor.c
	filtro.c
	arquivos.c
	gerado/dados_voz.c
	gerado/tabelas_filtro.c
	gerado/ucd_latin1.c
	ucd_latin1.c
	sonic/sonic.c
	${MOTOR}
)

target_include_directories(espeakbrasil PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/espeak/config
	${CMAKE_CURRENT_SOURCE_DIR}/espeak/include
	${CMAKE_CURRENT_SOURCE_DIR}/espeak/libespeak-ng
	${CMAKE_CURRENT_SOURCE_DIR}/sonic
)

target_compile_definitions(espeakbrasil PRIVATE
	ESPEAKBR_EMBUTIDO
	LIBESPEAK_NG_EXPORT=1
	PATH_ESPEAK_DATA="/ebr"
)

target_compile_options(espeakbrasil PRIVATE
	-std=gnu11
	-O2
	-fwrapv
	-ffunction-sections
	-fdata-sections
	-fvisibility=hidden
	-fno-exceptions
	-fno-unwind-tables
	-fno-asynchronous-unwind-tables
	# Caminhos relativos nas informações de depuração: a identificação (build-id) da
	# biblioteca fica a mesma em qualquer pasta, e a compilação continua reproduzível.
	-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=.
	-ffile-prefix-map=${CMAKE_BINARY_DIR}=.
)

# Avisos ligados no código do Espeak Brasil; desligados só no código de terceiros
# (eSpeak NG, Sonic) e nas tabelas geradas, que não são editados à mão.
set_source_files_properties(ponte.c motor.c filtro.c arquivos.c ucd_latin1.c
	PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra")
set_source_files_properties(${MOTOR} sonic/sonic.c gerado/dados_voz.c gerado/tabelas_filtro.c gerado/ucd_latin1.c
	PROPERTIES COMPILE_OPTIONS "-w")

# Identificação da biblioteca (build-id): permite ligar um relatório de queda do celular a
# esta compilação. É o SHA-1 das fontes, da versão do NDK e deste arquivo, e não do resultado
# da ligação (que, com ThinLTO, muda com a pasta do projeto): a mesma fonte dá a mesma
# biblioteca em qualquer computador. Qualquer fonte alterada faz o CMake recalcular.
file(GLOB_RECURSE EBR_FONTES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/*.c" "${CMAKE_CURRENT_SOURCE_DIR}/*.h" "${CMAKE_CURRENT_SOURCE_DIR}/*.map")
list(SORT EBR_FONTES)
set(EBR_CONTEUDO "${CMAKE_ANDROID_NDK_VERSION};${ANDROID_ABI}")
foreach(f ${CMAKE_CURRENT_LIST_FILE} ${EBR_FONTES})
	file(RELATIVE_PATH r "${CMAKE_CURRENT_SOURCE_DIR}" "${f}")
	file(SHA1 "${f}" h)
	string(APPEND EBR_CONTEUDO ";${r}=${h}")
endforeach()
string(SHA1 EBR_BUILD_ID "${EBR_CONTEUDO}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${EBR_FONTES})

# Só as funções da ponte ficam visíveis; o resto pode ser removido se não for usado.
target_link_options(espeakbrasil PRIVATE
	-Wl,--gc-sections
	-Wl,--icf=all
	-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/exportar.map
	-Wl,-z,max-page-size=16384
	-Wl,--build-id=0x${EBR_BUILD_ID}
)
set_property(TARGET espeakbrasil PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
set_property(TARGET espeakbrasil APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/exportar.map)

target_link_libraries(espeakbrasil PRIVATE m)
