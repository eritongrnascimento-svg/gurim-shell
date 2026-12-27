# Um alvo por módulo da especificação; os testes ligam só o módulo que exercitam.

# O idioma dos textos: o português é o do código; cada traducoes/ilha_<código>.ts vira um
# .qm embutido em qrc:/ilha/idiomas/, e o idioma aparece sem mudar o código.
file(GLOB ILHA_TRADUCOES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/traducoes/ilha_*.ts)
qt_add_lrelease(TS_FILES ${ILHA_TRADUCOES} QM_FILES_OUTPUT_VARIABLE ILHA_QM)
add_library(ilha_idioma STATIC idioma/languages.cpp)
qt_add_resources(ilha_idioma "idiomas" PREFIX /ilha/idiomas BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${ILHA_QM})
target_include_directories(ilha_idioma PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_idioma PUBLIC Qt6::Core)

add_library(ilha_modelo STATIC modelo/island_model.cpp modelo/island_part.cpp modelo/look_model.cpp
    modelo/clock_text.cpp modelo/calendar_model.cpp modelo/sound_model.cpp modelo/media_model.cpp
    modelo/pill_order.cpp modelo/control_center_model.cpp modelo/tray_model.cpp
    modelo/notifications_model.cpp modelo/status_notices.cpp modelo/weather_model.cpp modelo/timer_model.cpp modelo/visualizer_model.cpp
    modelo/notes_model.cpp modelo/tasks_model.cpp modelo/lyrics_model.cpp modelo/folders_model.cpp
    modelo/shortcuts_model.cpp modelo/shelf_model.cpp modelo/wallpapers_model.cpp modelo/drives_model.cpp modelo/launcher_model.cpp modelo/dock_model.cpp modelo/dock_hiding.cpp modelo/ai_usage_model.cpp modelo/commands_model.cpp modelo/updates_model.cpp modelo/privacy_model.cpp modelo/usage_model.cpp modelo/desktops_model.cpp modelo/tiling_model.cpp modelo/keyboard_model.cpp modelo/recycle_bin_model.cpp modelo/power_model.cpp modelo/world_clocks_model.cpp modelo/fill_model.cpp)
target_include_directories(ilha_modelo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_modelo PUBLIC Qt6::Gui ilha_idioma PRIVATE ilha_molas)

# Ícones: a tabela de catalogo/icones.json e o pacote embutido (Fluent), em qrc:/ilha/icones/.
file(GLOB ILHA_ICONES_EMBUTIDOS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/icones/fluent/*.svg)
add_library(ilha_icones STATIC icones/icon_resolver.cpp)
qt_add_resources(ilha_icones "icones_tabela"
    PREFIX /ilha
    BASE ${PROJECT_SOURCE_DIR}/catalogo
    FILES ${PROJECT_SOURCE_DIR}/catalogo/icones.json)
qt_add_resources(ilha_icones "icones_embutidos"
    PREFIX /ilha/icones
    BASE ${CMAKE_CURRENT_SOURCE_DIR}/icones
    FILES ${ILHA_ICONES_EMBUTIDOS})
target_include_directories(ilha_icones PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_icones PUBLIC Qt6::Quick PRIVATE Qt6::Svg Qt6::Network)

add_subdirectory(desenho)
add_subdirectory(estilo)
add_subdirectory(instalar-live)

add_library(ilha_molas STATIC molas/spring.cpp molas/dock_motion.cpp)
target_include_directories(ilha_molas PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_molas PUBLIC Qt6::Core)

add_library(ilha_armazenamento STATIC armazenamento/settings_store.cpp armazenamento/profiles.cpp
    armazenamento/monitors.cpp armazenamento/logs.cpp)
target_include_directories(ilha_armazenamento PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_armazenamento PUBLIC Qt6::Core PRIVATE Qt6::Gui KF6::ConfigCore)
# A versão aparece no Sobre e nos logs.
target_compile_definitions(ilha_armazenamento PUBLIC ILHA_VERSION="${PROJECT_VERSION}")

# O catálogo de opções: o JSON de catalogo/ embutido e quem responde por ele.
add_library(ilha_catalogo STATIC catalogo/options_catalog.cpp)
qt_add_resources(ilha_catalogo "catalogo"
    PREFIX /ilha
    BASE ${PROJECT_SOURCE_DIR}/catalogo
    FILES ${PROJECT_SOURCE_DIR}/catalogo/catalogo.json ${PROJECT_SOURCE_DIR}/catalogo/novidades.json)
target_link_libraries(ilha_catalogo PUBLIC ilha_armazenamento Qt6::Core PRIVATE ilha_idioma ilha_modelo)

add_library(ilha_fontes STATIC fontes/job_progress.cpp fontes/notification_source.h fontes/plasma_notification_source.cpp
    fontes/notification_hints.cpp fontes/island_notification_server.cpp fontes/plasmashell_restarter.cpp fontes/notification_sound.cpp
    fontes/kwin_window_state.cpp fontes/plasma_panels.cpp fontes/kwin_minimize_effect.cpp
    fontes/krunner_search.cpp fontes/home_file_search.cpp
    fontes/app_icon_color.cpp fontes/shortcut_source.cpp
    fontes/system_colors_source.cpp fontes/window_color_source.h
    fontes/window_state_source.h fontes/sound_source.h
    fontes/media_source.h fontes/mpris_media_source.cpp
    fontes/tray_source.h fontes/sni_tray_source.cpp
    fontes/network_source.h fontes/bluetooth_source.h fontes/system_sources.h
    fontes/plasma_sources.cpp fontes/dbus_calls.h fontes/upower_power_source.cpp
    fontes/command_launcher.cpp fontes/caps_lock_source.h fontes/web_pictures.cpp
    fontes/weather_source.h fontes/open_meteo_weather.cpp fontes/lyrics_source.h fontes/lrclib_lyrics.cpp
    fontes/audio_level_source.h fontes/plasma_wallpaper.cpp fontes/desktop_margins.cpp fontes/udisks_drives.cpp fontes/session_power.cpp fontes/desktop_apps.cpp fontes/ai_usage_files.cpp fontes/command_icons.cpp fontes/package_updates.cpp fontes/kwin_desktops.cpp fontes/blur_effect_source.h fontes/window_blur.h fontes/kwin_blur_effect.cpp fontes/keyboard_layouts.cpp fontes/klipper_clipboard.cpp fontes/layout_languages.cpp fontes/input_method.cpp fontes/trash_source.cpp
    fontes/privacy_source.cpp fontes/microphone_privacy.cpp fontes/camera_privacy.cpp fontes/location_privacy.cpp
    fontes/usage_source.cpp fontes/nvml_provider.cpp)
target_include_directories(ilha_fontes PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_fontes PUBLIC Qt6::DBus Qt6::Gui KF6::Runner PRIVATE Qt6::Network Qt6::Concurrent KF6::ConfigCore KF6::GlobalAccel)
# O script que recoloca Notificações na bandeja: o mesmo arquivo vai embutido na Ilha e instalado
# para o instalar.sh (um texto só).
qt_add_resources(ilha_fontes "plasmashell"
    PREFIX /ilha/plasmashell
    BASE ${CMAKE_CURRENT_SOURCE_DIR}/plasmashell
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/plasmashell/recolocar-notificacoes.js)
install(FILES plasmashell/recolocar-notificacoes.js DESTINATION ${CMAKE_INSTALL_DATADIR}/ilha)

# A fonte de som de verdade fica em um alvo só do aplicativo: nenhum teste a liga, então
# nenhum teste alcança o servidor de som da sessão.
# O nível do som para o visualizador também: os fluxos de pico são da libpulse, que a
# PulseAudioQt expõe (Context::context()) mas não repassa no link.
add_library(ilha_som STATIC fontes/pulse_sound_source.cpp fontes/pulse_level_source.cpp fontes/pulse_microphone_streams.cpp fontes/pipewire_camera_clients.cpp)
target_include_directories(ilha_som PRIVATE ${PULSEAUDIO_INCLUDE_DIR})
target_link_libraries(ilha_som PUBLIC ilha_fontes PRIVATE KF6::PulseAudioQt ${PULSEAUDIO_LIBRARY} PkgConfig::PIPEWIRE)

# O tocador de verdade dos sons das notificações, só do aplicativo: nenhum teste toca no
# dispositivo de som.
add_library(ilha_tocador STATIC fontes/qt_sound_player.cpp)
target_link_libraries(ilha_tocador PUBLIC ilha_fontes PRIVATE Qt6::Multimedia KF6::ConfigCore)

# As fontes de rede e de Bluetooth de verdade: NetworkManager e BlueZ, no barramento do
# sistema. Só o aplicativo e os testes de adaptador (com o barramento do sistema trocado
# pelo privado, ver tests/adaptadores) as ligam.
add_library(ilha_redes STATIC fontes/nm_network_source.h fontes/nm_network_source.cpp
    fontes/bluez_bluetooth_source.h fontes/bluez_bluetooth_source.cpp)
target_link_libraries(ilha_redes PUBLIC ilha_fontes KF6::NetworkManagerQt PRIVATE KF6::BluezQt)

# As agendas: os eventos do usuário, as agendas .ics por arquivo ou link e os feriados.
add_library(ilha_agendas STATIC agendas/agenda_reader.cpp agendas/agendas.cpp agendas/holidays.cpp)
target_include_directories(ilha_agendas PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ilha_agendas PUBLIC Qt6::Gui Qt6::Network PRIVATE KF6::CalendarCore KF6::Holidays)

add_executable(ilha main.cpp aplicativo/menu_global.cpp aplicativo/app_icon_watch.cpp)
target_compile_definitions(ilha PRIVATE ILHA_LIBEXEC="${CMAKE_INSTALL_FULL_LIBEXECDIR}")
# Rodando da pasta de compilação, o script do KWin é o do código (o binário não guarda o caminho dela).
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/share/kwin/scripts)
file(CREATE_LINK ${CMAKE_CURRENT_SOURCE_DIR}/kwin/ilha-janelas ${CMAKE_BINARY_DIR}/share/kwin/scripts/ilha-janelas SYMBOLIC)
install(PROGRAMS aplicativo/ilha-desinstalar DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})
target_link_libraries(ilha PRIVATE Qt6::Network KF6::GlobalAccel KF6::ConfigCore ilha_idioma ilha_modelo ilha_armazenamento ilha_catalogo ilha_fontes ilha_som ilha_tocador ilha_redes ilha_agendas ilha_icones ilha_desenho Qt6::Quick LayerShellQt::Interface KF6::GuiAddons KF6::WindowSystem Qt6::Widgets KF6::KIOWidgets KF6::KIOGui Plasma::KWaylandClient PkgConfig::XCB)
install(TARGETS ilha RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
configure_file(${PROJECT_SOURCE_DIR}/ilha.desktop.in ${CMAKE_CURRENT_BINARY_DIR}/ilha.desktop @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ilha.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# O script do KWin que informa o estado das janelas; a Ilha o carrega ao iniciar.
install(DIRECTORY kwin/ilha-janelas DESTINATION ${CMAKE_INSTALL_DATADIR}/kwin/scripts)

# Início automático com a sessão, com reinício em caso de falha.
# O systemd do usuário lê <prefixo>/share/systemd/user quando o prefixo é ~/.local.
configure_file(ilha.service.in ilha.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ilha.service
    DESTINATION ${CMAKE_INSTALL_DATADIR}/systemd/user)

# Para quem traduz: acrescenta aos traducoes/*.ts os textos novos do código e tira os que
# saíram (cmake --build build --target atualizar_traducoes); depois, traduza no Qt Linguist.
add_custom_target(atualizar_traducoes
    COMMAND Qt6::lupdate -locations none -no-obsolete -extensions cpp,h,qml,js
            ${CMAKE_CURRENT_SOURCE_DIR} -ts ${ILHA_TRADUCOES}
    VERBATIM)
