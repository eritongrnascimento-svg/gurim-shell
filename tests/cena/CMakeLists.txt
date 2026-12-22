ilha_add_test(teste_cena SOURCES teste_cena.cpp LIBS ilha_modelo)
ilha_add_test(teste_linha SOURCES teste_linha.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_estilos SOURCES teste_estilos.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_opcoes SOURCES teste_opcoes.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_vidro SOURCES teste_vidro.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_aparencia SOURCES teste_aparencia.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_catalogo_de_opcoes SOURCES teste_catalogo_de_opcoes.cpp LIBS ilha_catalogo)
ilha_add_test(teste_entalhes SOURCES teste_entalhes.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_relogio SOURCES teste_relogio.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_painel SOURCES teste_painel.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_calendario SOURCES teste_calendario.cpp LIBS ilha_modelo)
ilha_add_test(teste_janelas SOURCES teste_janelas.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_cor_do_aplicativo SOURCES teste_cor_do_aplicativo.cpp LIBS ilha_modelo ilha_fontes)
ilha_add_test(teste_som SOURCES teste_som.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_posicao SOURCES teste_posicao.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_midia SOURCES teste_midia.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_ordem SOURCES teste_ordem.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_padroes_do_usuario SOURCES teste_padroes_do_usuario.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_central SOURCES teste_central.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_central_sistema SOURCES teste_central_sistema.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_central_editar SOURCES teste_central_editar.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_bandeja SOURCES teste_bandeja.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_eventos SOURCES teste_eventos.cpp LIBS ilha_modelo)
ilha_add_test(teste_perfis_na_pilula SOURCES teste_perfis_na_pilula.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_notificacoes_na_ilha SOURCES teste_notificacoes_na_ilha.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_avisos SOURCES teste_avisos.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_a_ilha_cuida_na_cena SOURCES teste_a_ilha_cuida_na_cena.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_sons_das_notificacoes SOURCES teste_sons_das_notificacoes.cpp LIBS ilha_fontes)
ilha_add_test(teste_monitores SOURCES teste_monitores.cpp LIBS ilha_armazenamento ilha_catalogo)
ilha_add_test(teste_esconder SOURCES teste_esconder.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_itens_da_pilula SOURCES teste_itens_da_pilula.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_mosaico SOURCES teste_mosaico.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
set_tests_properties(teste_mosaico PROPERTIES TIMEOUT 60)
ilha_add_test(teste_relogios_mundiais SOURCES teste_relogios_mundiais.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento)
ilha_add_test(teste_clima SOURCES teste_clima.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_letras SOURCES teste_letras.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_anotacoes SOURCES teste_anotacoes.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_tarefas SOURCES teste_tarefas.cpp LIBS ilha_modelo ilha_catalogo)
ilha_add_test(teste_atalhos SOURCES teste_atalhos.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_prateleira SOURCES teste_prateleira.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
ilha_add_test(teste_papeis_de_parede SOURCES teste_papeis_de_parede.cpp LIBS ilha_modelo ilha_catalogo)
# A lixeira em pastas temporárias (TrashSource): nunca a do usuário.
ilha_add_test(teste_lixeira SOURCES teste_lixeira.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_armazenamento)
ilha_add_test(teste_botao_de_energia SOURCES teste_botao_de_energia.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_armazenamento)
ilha_add_test(teste_visualizador SOURCES teste_visualizador.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_armazenamento)
ilha_add_test(teste_timer SOURCES teste_timer.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_armazenamento)
# Copia, move e faz miniaturas pelo KIO: num barramento privado (o progresso iria para o Plasma).
ilha_add_dbus_test(teste_pastas SOURCES teste_pastas.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento Qt6::Widgets KF6::KIOWidgets KF6::KIOGui)
# As áreas de trabalho virtuais na ilha, contra um VirtualDesktopManager simulado: nenhuma área de
# verdade é trocada, criada, fechada nem renomeada.
ilha_add_dbus_test(teste_areas_de_trabalho SOURCES teste_areas_de_trabalho.cpp ../adaptadores/fake_kwin_desktops.h ../adaptadores/fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
set_tests_properties(teste_areas_de_trabalho PROPERTIES TIMEOUT 120)
# O idioma do teclado na ilha, contra um org.kde.keyboard simulado: nenhum layout de verdade é trocado.
ilha_add_dbus_test(teste_idioma_do_teclado SOURCES teste_idioma_do_teclado.cpp ../adaptadores/fake_keyboard_layouts.h ../adaptadores/fake_fcitx5.h ../adaptadores/evdev_de_teste.h ../adaptadores/fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
set_tests_properties(teste_idioma_do_teclado PROPERTIES TIMEOUT 120)
# Os indicadores de privacidade na ilha, com as três fontes de mentira: nenhum teste abre o microfone,
# a câmera nem a localização.
ilha_add_test(teste_privacidade SOURCES teste_privacidade.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
# O uso do processador, da memória e da rede na ilha, contra um /proc e um /sys de mentira em pasta temporária.
ilha_add_test(teste_uso SOURCES teste_uso.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
# Os pendrives na ilha, contra um UDisks2 simulado no lugar do barramento do sistema.
ilha_add_dbus_test(teste_pendrives SOURCES teste_pendrives.cpp ../adaptadores/fake_udisks.h ../adaptadores/fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
set_tests_properties(teste_pendrives PROPERTIES TIMEOUT 120)
# A pílula como barra de progresso: o que enche, as cores, o parado pausado e o fim.
ilha_add_test(teste_preenchimento_da_pilula SOURCES teste_preenchimento_da_pilula.cpp LIBS ilha_modelo)
# A pílula como barra de progresso ligada às fontes, contra um servidor de trabalhos simulado.
ilha_add_dbus_test(teste_pilula_de_progresso SOURCES teste_pilula_de_progresso.cpp ../adaptadores/fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
set_tests_properties(teste_pilula_de_progresso PROPERTIES TIMEOUT 120)
# O lançador de apps, com .desktop de mentira: nenhum app é aberto, o pedido é só anotado.
ilha_add_test(teste_comandos SOURCES teste_comandos.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
ilha_add_test(teste_lancador_de_apps SOURCES teste_lancador_de_apps.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
ilha_add_test(teste_uso_de_ia SOURCES teste_uso_de_ia.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
# As atualizações na ilha, contra um PackageKit simulado no lugar do barramento do sistema.
ilha_add_dbus_test(teste_atualizacoes SOURCES teste_atualizacoes.cpp ../adaptadores/fake_packagekit.h ../adaptadores/fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
set_tests_properties(teste_atualizacoes PROPERTIES TIMEOUT 120)
# O balão do que foi copiado, contra um org.kde.klipper simulado: a área de transferência e o histórico do
# Klipper da sessão nunca são lidos.
ilha_add_dbus_test(teste_balao_do_copiado SOURCES teste_balao_do_copiado.cpp ../adaptadores/fake_klipper.h ../adaptadores/fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
set_tests_properties(teste_balao_do_copiado PROPERTIES TIMEOUT 120)
ilha_add_test(teste_de_onde_cada_painel_sai SOURCES teste_de_onde_cada_painel_sai.cpp LIBS ilha_modelo ilha_catalogo ilha_fontes)
# A dock (decisão 0008): o modelo, os fixados, as telas e a aba. Apps e mimeapps.list de mentira.
ilha_add_test(teste_dock SOURCES teste_dock.cpp LIBS ilha_modelo ilha_catalogo ilha_armazenamento ilha_fontes)
