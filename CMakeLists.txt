cmake_minimum_required(VERSION 3.25)
project(ilha VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Piso: Qt 6.10, o do Plasma 6.6 (docs/adr/0002).
find_package(Qt6 6.10 REQUIRED COMPONENTS Gui Widgets Quick DBus Svg Network Multimedia Concurrent LinguistTools)
find_package(LayerShellQt REQUIRED)
find_package(KF6Config 6.24 REQUIRED)
find_package(KF6Runner 6.24 REQUIRED)
find_package(KF6GlobalAccel 6.24 REQUIRED)
# O som: pulseaudio-qt, lançada fora do Frameworks (docs/pesquisa/plasma-capacidades.md).
find_package(KF6PulseAudioQt REQUIRED)
# O nível do som para o visualizador: a libpulse por baixo da PulseAudioQt, que vem com ela
# (o Context::context() dela é um pa_context da libpulse).
find_package(PulseAudio REQUIRED)
# O nome do app que abre a câmera pelo portal: o registro do PipeWire, só lido (decisão 0002, issue 105).
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
# O menu global dos apps X11: o endereço do menu é gravado na janela deles, para o KWin.
pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)
# As redes e o Bluetooth da Central de controle.
find_package(KF6NetworkManagerQt 6.24 REQUIRED)
find_package(KF6BluezQt 6.24 REQUIRED)
# O calendário: as agendas .ics e os feriados, sem internet.
find_package(KF6CalendarCore 6.24 REQUIRED)
find_package(KF6Holidays 6.24 REQUIRED)
# As teclas seguras segundo o compositor (KModifierKeyInfo): Ctrl + arrastar e Shift + roda.
find_package(KF6GuiAddons 6.24 REQUIRED)
# O desfoque do vidro: o KWindowEffects pede ao KWin que desfoque a região atrás da janela (decisão 0006).
find_package(KF6WindowSystem 6.24 REQUIRED)
# As pastas: copiar e mover o que é solto nelas, com o diálogo de conflito e o desfazer do KDE,
# e as miniaturas que faltam no cache (docs/adr/0002).
find_package(KF6KIO 6.24 REQUIRED)
# A geometria do ícone da Dock é publicada ao KWin pelo protocolo de janelas do Plasma.
find_package(KWayland REQUIRED)
include(GNUInstallDirs)

add_subdirectory(src)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.10 REQUIRED COMPONENTS Test QuickControls2)
    add_subdirectory(tests)
endif()
