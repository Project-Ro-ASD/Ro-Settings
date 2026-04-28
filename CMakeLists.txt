cmake_minimum_required(VERSION 3.21)
project(RoSettings VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 DBus)
find_package(KF6Kirigami2 REQUIRED)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(ro-settings
    src/main.cpp
    src/settingsbridge.cpp
    src/settingsbridge.h
)

qt_add_qml_module(ro-settings
    URI RoSettings
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(ro-settings PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::DBus
    KF6::Kirigami
)

install(TARGETS ro-settings
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
