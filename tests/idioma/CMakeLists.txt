# O idioma dos textos. ilha_de.ts faz o papel de um dos outros seis idiomas do mod: embutido
# só neste teste, no mesmo lugar das traduções da Ilha.
ilha_add_test(teste_idioma SOURCES teste_idioma.cpp LIBS ilha_idioma ilha_catalogo)
qt_add_lrelease(TS_FILES ${CMAKE_CURRENT_SOURCE_DIR}/ilha_de.ts QM_FILES_OUTPUT_VARIABLE ILHA_QM_DO_TESTE)
qt_add_resources(teste_idioma "idioma_do_teste" PREFIX /ilha/idiomas BASE ${CMAKE_CURRENT_BINARY_DIR}
    FILES ${ILHA_QM_DO_TESTE})

# Todo texto visível tem tradução em cada idioma de traducoes/ (e nenhum fica fora de qsTr).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME traducoes_completas
    COMMAND Python3::Interpreter -B ${CMAKE_CURRENT_SOURCE_DIR}/conferir_traducoes.py
            $<TARGET_FILE:Qt6::lupdate> ${PROJECT_SOURCE_DIR})
