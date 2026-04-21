cmake_minimum_required(VERSION 3.16)

project(ICP VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find either Qt6 or Qt5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Quick Qml)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets REQUIRED)

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Quick Qml)

# Add shared directory
add_subdirectory(../Shared Shared_build)

# Define project sources
set(PROJECT_SOURCES
    main.cpp
    AutomatModel.cpp
    AutomatModel.h
    resources.qrc
)

# Add executable
add_executable(ICP
    ${PROJECT_SOURCES}
    AutomatEditor.qml
    Main.qml
    MainMenu.qml
    ExistingAutomatons.qml

    ExistingAutomatonsList.h ExistingAutomatonsList.cpp
    CustomButton.qml
    AutomatonManager.h AutomatonManager.cpp
    NetworkController.h
    NetworkController.cpp
)

# Link against the correct Qt version and the Shared library
target_link_libraries(ICP
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Quick
        Qt${QT_VERSION_MAJOR}::Qml
        Qt${QT_VERSION_MAJOR}::Widgets
        Shared
)

# Include headers from Shared/
target_include_directories(ICP PRIVATE ../Shared)

set_target_properties(ICP PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# Install settings
include(GNUInstallDirs)
install(TARGETS ICP
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Finalize for Qt6 (Qt5 doesn't have this step)
if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(ICP)
endif()
