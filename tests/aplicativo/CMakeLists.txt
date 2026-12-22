ilha_add_dbus_test(teste_aplicativo SOURCES teste_aplicativo.cpp)
target_compile_definitions(teste_aplicativo PRIVATE ILHA_EXECUTAVEL="$<TARGET_FILE:ilha>")
add_dependencies(teste_aplicativo ilha)
ilha_add_test(teste_calendario_guardado SOURCES teste_calendario_guardado.cpp
    LIBS ilha_modelo ilha_catalogo ilha_agendas)
