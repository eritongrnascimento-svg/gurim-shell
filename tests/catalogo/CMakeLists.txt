# O catálogo de opções (catalogo/): o arquivo gravado confere com a
# especificação, e é o que o extrator gera a partir do código do mod.
find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(NAME teste_catalogo
    COMMAND Python3::Interpreter -B ${PROJECT_SOURCE_DIR}/catalogo/testar_catalogo.py)
add_test(NAME catalogo_atualizado
    COMMAND Python3::Interpreter -B ${PROJECT_SOURCE_DIR}/catalogo/extrair_catalogo.py --check)
# A tabela de ícones e o pacote embutido conferem com o código do mod (sem rede).
add_test(NAME icones_atualizados
    COMMAND Python3::Interpreter -B ${PROJECT_SOURCE_DIR}/catalogo/extrair_icones.py --check)
# Toda opção disponível tem quem a leia em src/ (issues 54-58).
add_test(NAME opcoes_disponiveis_lidas
    COMMAND Python3::Interpreter -B ${PROJECT_SOURCE_DIR}/catalogo/testar_leitura_das_opcoes.py)
