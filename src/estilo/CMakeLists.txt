add_library(gurim_liquid_glass MODULE gurim_liquid_glass.cpp)
target_link_libraries(gurim_liquid_glass PRIVATE Qt6::Widgets KF6::WindowSystem)
set_target_properties(gurim_liquid_glass PROPERTIES PREFIX "")
install(TARGETS gurim_liquid_glass
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/plugins/styles)
