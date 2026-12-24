cmake_minimum_required(VERSION 3.21)
project(MediaPlayer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(MEDIAPLAYER_BUILD_TESTS "Build the unit tests (needs Qt6::Test)" ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Network Multimedia MultimediaWidgets)
find_package(Qt6 6.4 OPTIONAL_COMPONENTS DBus Test)

# ---- everything except main() lives in a static library (shared with the tests)
add_library(mediaplayer_core STATIC
        views/Theme.h views/Theme.cpp
        views/Icons.h views/Icons.cpp
        views/Settings.h views/Settings.cpp
        views/Widgets.h views/Widgets.cpp
        views/Subtitles.h views/Subtitles.cpp
        views/SingleInstance.h views/SingleInstance.cpp
        views/MediaEngine.h views/MediaEngine.cpp
        views/ControllsBar.h views/ControllsBar.cpp
        views/PlaylistWidget.h views/PlaylistWidget.cpp
        views/WaveCircleWidget.h views/WaveCircleWidget.cpp
        views/PlayerUi.h views/PlayerUi.cpp
        views/Dialogs.h views/Dialogs.cpp
        views/HomeView.h views/HomeView.cpp
        views/videoView.h views/videoView.cpp
        views/AudioView.h views/AudioView.cpp
        views/MainWindow.h views/MainWindow.cpp)

target_include_directories(mediaplayer_core PUBLIC views)
target_compile_definitions(mediaplayer_core PUBLIC APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(mediaplayer_core PUBLIC
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::Multimedia Qt6::MultimediaWidgets)

if (UNIX AND NOT APPLE AND NOT ANDROID AND TARGET Qt6::DBus)
    # MPRIS2: media keys and desktop media controls on Linux/BSD
    target_sources(mediaplayer_core PRIVATE views/Mpris.h views/Mpris.cpp)
    target_compile_definitions(mediaplayer_core PUBLIC HAVE_MPRIS)
    target_link_libraries(mediaplayer_core PUBLIC Qt6::DBus)
endif ()

if (MSVC)
    target_compile_options(mediaplayer_core PRIVATE /W3 /utf-8)
else ()
    target_compile_options(mediaplayer_core PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif ()

# ---- application
set(APP_SOURCES main.cpp)
if (WIN32)
    configure_file(packaging/windows/app.rc.in ${CMAKE_CURRENT_BINARY_DIR}/app.rc @ONLY)
    list(APPEND APP_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/app.rc)
endif ()
add_executable(MediaPlayer ${APP_SOURCES})
target_link_libraries(MediaPlayer PRIVATE mediaplayer_core)
if (WIN32)
    set_target_properties(MediaPlayer PROPERTIES WIN32_EXECUTABLE ON)
endif ()

# ---- tests
if (MEDIAPLAYER_BUILD_TESTS AND TARGET Qt6::Test)
    include(CTest)
    add_subdirectory(tests)
endif ()

# ---- install (Linux layout; Windows uses packaging/windows)
include(GNUInstallDirs)
install(TARGETS MediaPlayer RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if (UNIX AND NOT APPLE)
    install(FILES packaging/linux/MediaPlayer.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/linux/MediaPlayer.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    foreach (size 16 32 48 64 128 256 512)
        install(FILES packaging/icons/mediaplayer-${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME MediaPlayer.png)
    endforeach ()
endif ()
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DOCDIR})

set(CPACK_PACKAGE_NAME "mediaplayer")
set(CPACK_PACKAGE_VENDOR "MediaPlayer")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Leitor de vídeo e áudio")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_GENERATOR "TGZ")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6multimediawidgets6, libqt6multimedia6, libqt6widgets6, libqt6network6, libqt6dbus6")
set(CPACK_DEBIAN_PACKAGE_SECTION "video")
include(CPack)
