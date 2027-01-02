ilha_add_test(teste_imagem SOURCES teste_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_linha_imagem SOURCES teste_linha_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_quadros_imagem SOURCES teste_quadros_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_configuracoes SOURCES teste_configuracoes.cpp
    LIBS ilha_modelo ilha_catalogo ilha_desenho Qt6::Quick Qt6::QuickControls2)
# Os botões dos seletores de arquivo no estilo do KDE (issue 47); pulado sem ele.
add_test(NAME teste_configuracoes_kde COMMAND teste_configuracoes osBotoesDosSeletoresDeArquivoCabemInteiros)
set_tests_properties(teste_configuracoes_kde PROPERTIES
    ENVIRONMENT "${ILHA_TEST_ENV};QT_QUICK_CONTROLS_STYLE=org.kde.desktop;ILHA_ESTILO_KDE=1")
ilha_add_test(teste_painel_imagem SOURCES teste_painel_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_estilos_imagem SOURCES teste_estilos_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_engrenagem SOURCES teste_engrenagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_aparencia_imagem SOURCES teste_aparencia_imagem.cpp
    LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_icones_imagem SOURCES teste_icones_imagem.cpp
    LIBS ilha_modelo ilha_catalogo ilha_desenho Qt6::Quick Qt6::Network)
ilha_add_test(teste_entalhes_imagem SOURCES teste_entalhes_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_som_imagem SOURCES teste_som_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_posicao_imagem SOURCES teste_posicao_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_midia_imagem SOURCES teste_midia_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_barra_imagem SOURCES teste_barra_imagem.cpp
    LIBS ilha_modelo ilha_catalogo ilha_desenho Qt6::Quick)
ilha_add_test(teste_ordem_imagem SOURCES teste_ordem_imagem.cpp
    LIBS ilha_modelo ilha_catalogo ilha_desenho Qt6::Quick)
ilha_add_test(teste_central_imagem SOURCES teste_central_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_central_sistema_imagem SOURCES teste_central_sistema_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_central_editar_imagem SOURCES teste_central_editar_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_bandeja_imagem SOURCES teste_bandeja_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_eventos_imagem SOURCES teste_eventos_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick
    Qt6::QuickControls2)
# Os botões do seletor de cor no estilo do KDE, o do Plasma (issue 40); pulado sem ele.
add_test(NAME teste_eventos_imagem_kde COMMAND teste_eventos_imagem osBotoesDoSeletorCabemInteiros)
set_tests_properties(teste_eventos_imagem_kde PROPERTIES
    ENVIRONMENT "${ILHA_TEST_ENV};QT_QUICK_CONTROLS_STYLE=org.kde.desktop;ILHA_ESTILO_KDE=1")
# O texto desses botões com o tema do KDE, que o traduz no idioma do sistema (issue 41); sem o
# tema do KDE, vale o do Qt.
foreach(sistema pt_BR en_US)
    add_test(NAME teste_eventos_imagem_kde_${sistema} COMMAND teste_eventos_imagem osBotoesDoSeletorSeguemOIdiomaDaIlha)
    set_tests_properties(teste_eventos_imagem_kde_${sistema} PROPERTIES
        ENVIRONMENT "${ILHA_TEST_ENV};QT_QUICK_CONTROLS_STYLE=org.kde.desktop;QT_QPA_PLATFORMTHEME=kde;LANGUAGE=${sistema}")
endforeach()
ilha_add_test(teste_perfis_imagem SOURCES teste_perfis_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_desenho Qt6::Quick)
ilha_add_test(teste_notificacoes_imagem SOURCES teste_notificacoes_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
# Gurim OS: o visual do Gurim
ilha_add_test(teste_gurim_imagem SOURCES teste_gurim_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_esconder_imagem SOURCES teste_esconder_imagem.cpp LIBS ilha_modelo ilha_desenho Qt6::Quick)
ilha_add_test(teste_itens_da_pilula_imagem SOURCES teste_itens_da_pilula_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_clima_imagem SOURCES teste_clima_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_letras_imagem SOURCES teste_letras_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_anotacoes_imagem SOURCES teste_anotacoes_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_tarefas_imagem SOURCES teste_tarefas_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_atalhos_imagem SOURCES teste_atalhos_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_prateleira_imagem SOURCES teste_prateleira_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_papeis_de_parede_imagem SOURCES teste_papeis_de_parede_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_lixeira_imagem SOURCES teste_lixeira_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_botao_de_energia_imagem SOURCES teste_botao_de_energia_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_timer_imagem SOURCES teste_timer_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_visualizador_imagem SOURCES teste_visualizador_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_pastas_imagem SOURCES teste_pastas_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_pendrives_imagem SOURCES teste_pendrives_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_relogios_mundiais_imagem SOURCES teste_relogios_mundiais_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_areas_de_trabalho_imagem SOURCES teste_areas_de_trabalho_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_mosaico_imagem SOURCES teste_mosaico_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_idioma_do_teclado_imagem SOURCES teste_idioma_do_teclado_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_privacidade_imagem SOURCES teste_privacidade_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_uso_imagem SOURCES teste_uso_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_preenchimento_da_pilula_imagem SOURCES teste_preenchimento_da_pilula_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_anel_da_bateria_imagem SOURCES teste_anel_da_bateria_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_comandos_imagem SOURCES teste_comandos_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_lancador_de_apps_imagem SOURCES teste_lancador_de_apps_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_uso_de_ia_imagem SOURCES teste_uso_de_ia_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_atualizacoes_imagem SOURCES teste_atualizacoes_imagem.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_vidro_imagem SOURCES teste_vidro_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_icones_dos_apps_imagem SOURCES teste_icones_dos_apps_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_rolagem_imagem SOURCES teste_rolagem_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_dock_imagem SOURCES teste_dock_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick KF6::KIOWidgets KF6::KIOGui)
# Gurim OS: a barra do layout Gurim 11 (busca, central e itens da barra)
ilha_add_test(teste_barra_gurim11_imagem SOURCES teste_barra_gurim11_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
# Gurim OS: o menu de apps no meio da tela
ilha_add_test(teste_menu_de_apps_imagem SOURCES teste_menu_de_apps_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho Qt6::Quick)
ilha_add_test(teste_menu_global_imagem SOURCES teste_menu_global_imagem.cpp LIBS ilha_modelo ilha_fontes ilha_desenho ilha_molas Qt6::Quick)
ilha_add_test(teste_botao_do_sistema_imagem SOURCES teste_botao_do_sistema_imagem.cpp
    LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_desenho ilha_molas Qt6::Quick)
