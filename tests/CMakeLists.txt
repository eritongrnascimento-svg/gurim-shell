# Um diretório por costura. Cada tarefa acrescenta o seu com add_subdirectory.
#
#   ilha_add_test(<nome> SOURCES ... LIBS ...)        teste Qt fora da tela
#   ilha_add_dbus_test(<nome> SOURCES ... LIBS ...)   idem, em barramento D-Bus privado
#
# Os executáveis usam os main de apoio/teste.h, que forçam a plataforma fora da
# tela mesmo quando rodados à mão, fora do CTest.

find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)

# XDG_CONFIG_HOME, XDG_DATA_HOME e XDG_CACHE_HOME: nenhum teste lê ou grava as pastas reais.
set(ILHA_TEST_ENV XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/dados XDG_CACHE_HOME=${CMAKE_CURRENT_BINARY_DIR}/cache QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_SCALE_FACTOR=1)

function(_ilha_test_executable nome)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})
    add_executable(${nome} ${ARG_SOURCES})
    target_include_directories(${nome} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
    target_link_libraries(${nome} PRIVATE Qt6::Test Qt6::Gui ${ARG_LIBS})
endfunction()

function(ilha_add_test nome)
    _ilha_test_executable(${nome} ${ARGN})
    add_test(NAME ${nome} COMMAND ${nome})
    set_tests_properties(${nome} PROPERTIES ENVIRONMENT "${ILHA_TEST_ENV}")
endfunction()

function(ilha_add_dbus_test nome)
    _ilha_test_executable(${nome} ${ARGN})
    target_link_libraries(${nome} PRIVATE Qt6::DBus)
    add_test(NAME ${nome}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tests/apoio/barramento-privado.conf
                -- ${CMAKE_COMMAND} -E env ILHA_BARRAMENTO_PRIVADO=1 $<TARGET_FILE:${nome}>)
    set_tests_properties(${nome} PROPERTIES ENVIRONMENT "${ILHA_TEST_ENV}")
endfunction()

add_subdirectory(cena)
add_subdirectory(molas)
add_subdirectory(imagem)
add_subdirectory(adaptadores)
add_subdirectory(aplicativo)
add_subdirectory(instalador)
add_subdirectory(armazenamento)
add_subdirectory(catalogo)
add_subdirectory(icones)
add_subdirectory(kwin)
add_subdirectory(idioma)
