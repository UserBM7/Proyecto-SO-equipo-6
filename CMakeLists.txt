cmake_minimum_required(VERSION 3.19)
project(simulador_memoria_SO LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(simulador_memoria_SO
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

set_target_properties(simulador_memoria_SO PROPERTIES AUTORCC ON)

target_sources(simulador_memoria_SO
    PRIVATE
        recursos.qrc
)

target_link_libraries(simulador_memoria_SO
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS simulador_memoria_SO
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET simulador_memoria_SO
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
