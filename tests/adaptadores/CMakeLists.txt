# O efeito Desfoque do KWin (o vidro, decisão 0006): só lê o /Effects simulado.
ilha_add_dbus_test(teste_efeito_desfoque_do_kwin
    SOURCES teste_efeito_desfoque_do_kwin.cpp fake_dbus_service.h
    LIBS ilha_fontes)
ilha_add_dbus_test(teste_notificacoes
    SOURCES teste_notificacoes.cpp fake_notifications.h
    LIBS ilha_fontes)
ilha_add_dbus_test(teste_cores_do_sistema
    SOURCES teste_cores_do_sistema.cpp fake_portal_settings.h
    LIBS ilha_fontes)
ilha_add_dbus_test(teste_janelas_do_kwin
    SOURCES teste_janelas_do_kwin.cpp fake_kwin_scripting.h
    LIBS ilha_fontes)
ilha_add_dbus_test(teste_mosaico_do_kwin
    SOURCES teste_mosaico_do_kwin.cpp fake_dbus_service.h
    LIBS ilha_fontes KF6::ConfigCore)
ilha_add_dbus_test(teste_midia_mpris
    SOURCES teste_midia_mpris.cpp fake_mpris_player.h
    LIBS ilha_fontes)
# NetworkManager e BlueZ ficam no barramento do sistema: estes testes o trocam pelo privado
# (apoio/teste_do_sistema.h) e sobem os serviços simulados nele.
ilha_add_dbus_test(teste_bluetooth_do_bluez
    SOURCES teste_bluetooth_do_bluez.cpp fake_dbus_service.h
    LIBS ilha_redes)
set_tests_properties(teste_bluetooth_do_bluez PROPERTIES TIMEOUT 60)
ilha_add_dbus_test(teste_redes_do_networkmanager
    SOURCES teste_redes_do_networkmanager.cpp fake_dbus_service.h
    LIBS ilha_redes)
set_tests_properties(teste_redes_do_networkmanager PROPERTIES TIMEOUT 60)
ilha_add_dbus_test(teste_bandeja_sni
    SOURCES teste_bandeja_sni.cpp fake_status_notifier.h
    LIBS ilha_fontes)
# As agendas: arquivos em pastas temporárias e um servidor HTTP local.
ilha_add_test(teste_agendas SOURCES teste_agendas.cpp LIBS ilha_agendas)
# As fotos https das notificações: uma rede que leva todo pedido ao servidor HTTP local.
ilha_add_test(teste_fotos_da_web SOURCES teste_fotos_da_web.cpp
    LIBS ilha_fontes ilha_modelo ilha_catalogo ilha_armazenamento Qt6::Network)
ilha_add_dbus_test(teste_controles_do_plasma
    SOURCES teste_controles_do_plasma.cpp fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_controles_do_plasma PROPERTIES TIMEOUT 60)
ilha_add_dbus_test(teste_atalhos_do_kglobalaccel
    SOURCES teste_atalhos_do_kglobalaccel.cpp fake_dbus_service.h
    LIBS ilha_fontes)
ilha_add_dbus_test(teste_energia_do_upower
    SOURCES teste_energia_do_upower.cpp fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_energia_do_upower PROPERTIES TIMEOUT 60)
ilha_add_dbus_test(teste_lancador
    SOURCES teste_lancador.cpp fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_lancador PROPERTIES TIMEOUT 60)
# O clima pelo Open-Meteo: as respostas gravadas em dados/, servidas pelo servidor HTTP local.
ilha_add_test(teste_clima_do_open_meteo SOURCES teste_clima_do_open_meteo.cpp
    LIBS ilha_fontes Qt6::Network)
target_compile_definitions(teste_clima_do_open_meteo PRIVATE DADOS="${CMAKE_CURRENT_SOURCE_DIR}/dados")
# As letras pelo lrclib.net: as respostas gravadas em dados/, servidas pelo servidor HTTP local.
ilha_add_test(teste_letras_do_lrclib SOURCES teste_letras_do_lrclib.cpp
    LIBS ilha_fontes Qt6::Network)
target_compile_definitions(teste_letras_do_lrclib PRIVATE DADOS="${CMAKE_CURRENT_SOURCE_DIR}/dados")
# A ilha como serviço de notificações: o próprio main confere que o barramento é o privado
# antes de pedir o nome.
ilha_add_dbus_test(teste_a_ilha_cuida
    SOURCES teste_a_ilha_cuida.cpp fake_notifications.h
    LIBS ilha_fontes ilha_modelo ilha_catalogo ilha_armazenamento)
# O script que recoloca Notificações na bandeja, sobre painéis de mentira num motor JavaScript.
ilha_add_test(teste_recolocar_notificacoes SOURCES teste_recolocar_notificacoes.cpp LIBS ilha_fontes Qt6::Qml)
# O papel de parede pelo plasmashell: um plasmashell simulado roda o script recebido num motor
# JavaScript, sobre áreas de trabalho de mentira.
ilha_add_dbus_test(teste_papel_de_parede_do_plasma
    SOURCES teste_papel_de_parede_do_plasma.cpp fake_dbus_service.h
    LIBS ilha_fontes ilha_desenho Qt6::Quick)
# A lixeira do sistema pela especificação freedesktop, em pastas temporárias: nunca a do usuário.
ilha_add_test(teste_lixeira_do_sistema SOURCES teste_lixeira_do_sistema.cpp LIBS ilha_fontes)
# As áreas de trabalho virtuais pelo KWin: um VirtualDesktopManager simulado; nenhuma área de
# verdade é trocada, criada, fechada nem renomeada.
ilha_add_dbus_test(teste_areas_de_trabalho_do_kwin
    SOURCES teste_areas_de_trabalho_do_kwin.cpp fake_kwin_desktops.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_areas_de_trabalho_do_kwin PROPERTIES TIMEOUT 60)
# O idioma do teclado pelo serviço de layouts do Plasma: um org.kde.keyboard simulado no barramento
# privado; nenhum layout de verdade é trocado e o serviço da sessão nunca é chamado.
ilha_add_dbus_test(teste_idioma_do_teclado_do_plasma
    SOURCES teste_idioma_do_teclado_do_plasma.cpp fake_keyboard_layouts.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_idioma_do_teclado_do_plasma PROPERTIES TIMEOUT 60)
# O que foi copiado pelo Klipper: um org.kde.klipper simulado no barramento privado; a área de transferência e o
# histórico do Klipper da sessão nunca são lidos.
ilha_add_dbus_test(teste_copiado_do_klipper
    SOURCES teste_copiado_do_klipper.cpp fake_klipper.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_copiado_do_klipper PROPERTIES TIMEOUT 60)
# O modo do método de entrada (中/英) pelo fcitx5: um controlador simulado que só lê; o fcitx5 da
# sessão nunca é chamado nem tem o modo mudado.
ilha_add_dbus_test(teste_metodo_de_entrada_do_fcitx5
    SOURCES teste_metodo_de_entrada_do_fcitx5.cpp fake_fcitx5.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_metodo_de_entrada_do_fcitx5 PROPERTIES TIMEOUT 60)
# Os pendrives pelo UDisks2: um UDisks2 simulado no lugar do barramento do sistema; nada de verdade
# é montado nem ejetado.
ilha_add_dbus_test(teste_pendrives_do_udisks2
    SOURCES teste_pendrives_do_udisks2.cpp fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_pendrives_do_udisks2 PROPERTIES TIMEOUT 60)
# Os indicadores de privacidade, cada parte com a fonte de mentira dela: as gravações de um servidor de som
# falso (o microfone), uma árvore de /proc em pasta temporária (a câmera) e um GeoClue2 simulado no barramento
# privado (a localização). Nenhum teste abre o microfone, a câmera nem a localização, nem lê o PipeWire, o
# PulseAudio ou o GeoClue da sessão.
ilha_add_test(teste_privacidade_do_microfone SOURCES teste_privacidade_do_microfone.cpp LIBS ilha_fontes)
ilha_add_test(teste_privacidade_da_camera SOURCES teste_privacidade_da_camera.cpp LIBS ilha_fontes)
ilha_add_test(teste_busca_de_arquivos SOURCES teste_busca_de_arquivos.cpp LIBS ilha_fontes)
# O uso do processador, da memória, da placa de vídeo e da rede, lidos de um /proc e um /sys de mentira em pasta
# temporária: nenhum arquivo do sistema é lido.
ilha_add_test(teste_uso_do_sistema SOURCES teste_uso_do_sistema.cpp LIBS ilha_fontes)
ilha_add_dbus_test(teste_privacidade_da_localizacao
    SOURCES teste_privacidade_da_localizacao.cpp fake_geoclue.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_privacidade_da_localizacao PROPERTIES TIMEOUT 60)
# Os trabalhos do KDE (observados, sem tomar o lugar do plasmashell) e o progresso no ícone dos apps.
ilha_add_dbus_test(teste_trabalhos_do_plasma
    SOURCES teste_trabalhos_do_plasma.cpp fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_trabalhos_do_plasma PROPERTIES TIMEOUT 60)
# Os apps do lançador, lidos de .desktop de mentira numa pasta temporária.
ilha_add_test(teste_apps_do_desktop SOURCES teste_apps_do_desktop.cpp LIBS ilha_fontes)
# O uso de IA lido dos arquivos do Claude Code e do Codex, de mentira numa pasta temporária.
ilha_add_test(teste_uso_de_ia_arquivos SOURCES teste_uso_de_ia_arquivos.cpp LIBS ilha_fontes)
# As atualizações pelo PackageKit: um PackageKit simulado no lugar do barramento do sistema; nada de verdade
# é lido, baixado nem instalado, e o teste confere que só vieram métodos de leitura.
ilha_add_dbus_test(teste_atualizacoes_do_packagekit
    SOURCES teste_atualizacoes_do_packagekit.cpp fake_packagekit.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_atualizacoes_do_packagekit PROPERTIES TIMEOUT 120)
# O botão de energia: o login1, o ScreenSaver e o org.kde.Shutdown simulados no lugar dos serviços de
# verdade; nada é suspenso, hibernado, reiniciado, desligado, bloqueado nem encerrado.
ilha_add_dbus_test(teste_energia_da_sessao
    SOURCES teste_energia_da_sessao.cpp fake_energia.h fake_dbus_service.h
    LIBS ilha_fontes)
set_tests_properties(teste_energia_da_sessao PROPERTIES TIMEOUT 60)
ilha_add_dbus_test(teste_botao_de_energia_ponta_a_ponta
    SOURCES teste_botao_de_energia_ponta_a_ponta.cpp fake_energia.h fake_dbus_service.h
    LIBS ilha_modelo ilha_catalogo ilha_fontes ilha_armazenamento)
set_tests_properties(teste_botao_de_energia_ponta_a_ponta PROPERTIES TIMEOUT 60)
ilha_add_test(teste_paineis_do_plasma SOURCES teste_paineis_do_plasma.cpp LIBS ilha_fontes)
# A Lâmpada Mágica do KWin ao minimizar (issue 09 da dock): só o /Effects simulado e um kwinrc temporário.
ilha_add_dbus_test(teste_efeito_de_minimizar_do_kwin
    SOURCES teste_efeito_de_minimizar_do_kwin.cpp fake_dbus_service.h
    LIBS ilha_fontes KF6::ConfigCore)
