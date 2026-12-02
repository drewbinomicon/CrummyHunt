# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Andrew D. Harris <andrew2325@gmail.com> with the help of Gemini

cmake_minimum_required(VERSION 3.16)
project(crummium_wpe VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

# ------------------------------------------------------------------------------
# WPE WebKit detection (supports wpe-webkit-2.0, wpe-webkit-1.1, wpe-webkit-1.0)
# ------------------------------------------------------------------------------
pkg_check_modules(WPEWEBKIT IMPORTED_TARGET wpe-webkit-2.0)
if(WPEWEBKIT_FOUND)
    message(STATUS "CrummyHunt: Using wpe-webkit-2.0 (${WPEWEBKIT_VERSION})")
    set(CRUMMY_WPE_API_DEFINE CRUMMY_WPE_API_2=1)
else()
    pkg_check_modules(WPEWEBKIT IMPORTED_TARGET wpe-webkit-1.1)
    if(WPEWEBKIT_FOUND)
        message(STATUS "CrummyHunt: Using wpe-webkit-1.1 (${WPEWEBKIT_VERSION})")
        set(CRUMMY_WPE_API_DEFINE CRUMMY_WPE_API_1=1)
    else()
        pkg_check_modules(WPEWEBKIT REQUIRED IMPORTED_TARGET wpe-webkit-1.0)
        message(STATUS "CrummyHunt: Using wpe-webkit-1.0 (${WPEWEBKIT_VERSION})")
        set(CRUMMY_WPE_API_DEFINE CRUMMY_WPE_API_1=1)
    endif()
endif()

pkg_check_modules(WPE REQUIRED IMPORTED_TARGET wpe-1.0)
pkg_check_modules(WPE_FDO REQUIRED IMPORTED_TARGET WPEBackend-fdo-1.0)
pkg_check_modules(EGL REQUIRED IMPORTED_TARGET egl)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0 gobject-2.0)
pkg_check_modules(XKBCOMMON REQUIRED IMPORTED_TARGET xkbcommon)
pkg_check_modules(WAYLAND_SERVER REQUIRED IMPORTED_TARGET wayland-server)

# ------------------------------------------------------------------------------
# FLTK 1.4 (CMake CONFIG) or FLTK 1.3 (MODULE / fltk-config) detection
# ------------------------------------------------------------------------------
set(FLTK_SKIP_FLUID TRUE)
set(FLTK_SKIP_FORMS TRUE)
set(FLTK_SKIP_IMAGES TRUE)

find_package(FLTK QUIET CONFIG)
if(FLTK_FOUND AND TARGET fltk::gl)
    message(STATUS "CrummyHunt: Found FLTK via CMake config (1.4+)")
    set(CRUMMY_FLTK_TARGETS fltk::fltk fltk::gl)
elseif(FLTK_FOUND AND TARGET fltk_gl)
    message(STATUS "CrummyHunt: Found FLTK via CMake config (legacy target)")
    set(CRUMMY_FLTK_TARGETS fltk fltk_gl)
else()
    find_package(FLTK QUIET MODULE)
    if(FLTK_FOUND)
        message(STATUS "CrummyHunt: Found FLTK via FindFLTK module")
        set(CRUMMY_FLTK_INCLUDE_DIRS ${FLTK_INCLUDE_DIR})
        set(CRUMMY_FLTK_LIBRARIES ${FLTK_LIBRARIES} ${FLTK_GL_LIBRARY})
    else()
        find_program(FLTK_CONFIG_EXECUTABLE fltk-config)
        if(NOT FLTK_CONFIG_EXECUTABLE)
            message(FATAL_ERROR "FLTK development libraries not found. Install libfltk1.3-dev or libfltk1.4-dev.")
        endif()
        execute_process(
            COMMAND ${FLTK_CONFIG_EXECUTABLE} --use-gl --cxxflags
            OUTPUT_VARIABLE FLTK_CXXFLAGS_RAW
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        execute_process(
            COMMAND ${FLTK_CONFIG_EXECUTABLE} --use-gl --ldflags
            OUTPUT_VARIABLE FLTK_LDFLAGS_RAW
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        separate_arguments(CRUMMY_FLTK_COMPILE_OPTS UNIX_COMMAND "${FLTK_CXXFLAGS_RAW}")
        separate_arguments(CRUMMY_FLTK_LIBRARIES UNIX_COMMAND "${FLTK_LDFLAGS_RAW}")
        message(STATUS "CrummyHunt: Found FLTK via fltk-config")
    endif()
endif()

# ------------------------------------------------------------------------------
# Target: crummium_wpe ("CrummyHunt")
# ------------------------------------------------------------------------------
add_executable(crummium_wpe
    src/main.cpp
    src/keymap.hpp
    src/keymap.cpp
    src/mem_monitor.hpp
    src/mem_monitor.cpp
    src/wpe_bridge.hpp
    src/wpe_bridge.cpp
    src/gl_viewport.hpp
    src/gl_viewport.cpp
    src/browser_window.hpp
    src/browser_window.cpp
)

target_compile_definitions(crummium_wpe PRIVATE
    ${CRUMMY_WPE_API_DEFINE}
    CRUMMY_APP_NAME="CrummyHunt"
    CRUMMY_APP_VERSION="${PROJECT_VERSION}"
)

target_compile_options(crummium_wpe PRIVATE
    -Wall
    -Wextra
    -Wno-unused-parameter
    ${CRUMMY_FLTK_COMPILE_OPTS}
)

if(CRUMMY_FLTK_INCLUDE_DIRS)
    target_include_directories(crummium_wpe PRIVATE ${CRUMMY_FLTK_INCLUDE_DIRS})
endif()

target_link_libraries(crummium_wpe PRIVATE
    PkgConfig::WPEWEBKIT
    PkgConfig::WPE
    PkgConfig::WPE_FDO
    PkgConfig::EGL
    PkgConfig::GLIB
    PkgConfig::XKBCOMMON
    PkgConfig::WAYLAND_SERVER
    OpenGL::GL
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

if(CRUMMY_FLTK_TARGETS)
    target_link_libraries(crummium_wpe PRIVATE ${CRUMMY_FLTK_TARGETS})
else()
    target_link_libraries(crummium_wpe PRIVATE ${CRUMMY_FLTK_LIBRARIES})
endif()

install(TARGETS crummium_wpe RUNTIME DESTINATION bin)
