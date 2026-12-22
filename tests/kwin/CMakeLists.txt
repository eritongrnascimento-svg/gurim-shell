# O script do KWin no motor de JavaScript do Qt, com o KWin simulado.
find_package(Qt6 6.10 REQUIRED COMPONENTS Qml)
ilha_add_test(teste_script_do_kwin SOURCES teste_script_do_kwin.cpp LIBS Qt6::Qml)
target_compile_definitions(teste_script_do_kwin PRIVATE
    ILHA_SCRIPT_DO_KWIN="${PROJECT_SOURCE_DIR}/src/kwin/ilha-janelas/contents/code/main.js")
