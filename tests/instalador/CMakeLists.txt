# instalar.sh em uma pasta pessoal temporária, com sudo, systemctl e os
# gerenciadores de pacotes substituídos. Compila a Ilha de novo, por isso demora mais.
add_test(NAME teste_instalador
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/teste_instalador.sh
            ${PROJECT_SOURCE_DIR} ${CMAKE_BINARY_DIR}/teste-instalador)
set_tests_properties(teste_instalador PROPERTIES TIMEOUT 600)

find_program(SHELLCHECK shellcheck)
if(SHELLCHECK)
    add_test(NAME shellcheck
        COMMAND ${SHELLCHECK} ${PROJECT_SOURCE_DIR}/instalar.sh
                ${CMAKE_CURRENT_SOURCE_DIR}/teste_instalador.sh ${CMAKE_CURRENT_SOURCE_DIR}/stub.sh)
endif()
