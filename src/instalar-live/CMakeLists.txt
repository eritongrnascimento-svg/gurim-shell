# gurim-instalar-live: o botão de instalar entregue pelo gaturamo na sessão live (main.cpp, Voo.qml).
add_executable(gurim-instalar-live main.cpp)
qt_add_resources(gurim-instalar-live "voo"
    PREFIX /gurim-instalar
    FILES Voo.qml corpo.svg asa.svg)
target_link_libraries(gurim-instalar-live PRIVATE Qt6::Quick Qt6::Svg LayerShellQt::Interface)
install(TARGETS gurim-instalar-live RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
# Começa sozinho no login (só faz algo na live: boot=casper); com o prefixo /usr, vai para /etc/xdg.
install(FILES gurim-instalar-live.desktop DESTINATION ${CMAKE_INSTALL_FULL_SYSCONFDIR}/xdg/autostart)
