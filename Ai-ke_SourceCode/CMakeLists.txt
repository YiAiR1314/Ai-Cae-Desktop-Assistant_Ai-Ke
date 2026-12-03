cmake_minimum_required(VERSION 3.16)

project(Ai-Ke VERSION 0.1 LANGUAGES CXX)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_standard_project_setup()

qt_add_executable(Ai-Ke
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    petwindow.h
    petwindow.cpp
    crypto.h
    crypto.cpp
	resources.qrc
)

target_link_libraries(Ai-Ke PRIVATE Qt6::Widgets Qt6::Network)
target_compile_definitions(Ai-Ke PRIVATE PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

set_target_properties(Ai-Ke PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Ai-Ke
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
