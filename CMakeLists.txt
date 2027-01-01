# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.27)
project(tecton_kit LANGUAGES CXX)
include(CTest)
option(TECTON_ASAN "Instrument standalone builds with AddressSanitizer" OFF)
if(TECTON_ASAN AND TECTON_MAX2027)
    message(FATAL_ERROR "Keep AddressSanitizer in a separate standalone build")
endif()

function(tecton_defaults target)
    target_compile_features(${target} PUBLIC cxx_std_20)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /fp:precise /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    if(TECTON_ASAN)
        if(MSVC)
            target_compile_options(${target} PRIVATE /fsanitize=address)
            target_link_options(${target} PRIVATE /INCREMENTAL:NO)
        else()
            target_compile_options(${target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address)
        endif()
    endif()
endfunction()

add_library(tecton_core STATIC
    src/core/mesh.cpp
    src/core/planar.cpp
    src/core/clip.cpp
)
target_include_directories(tecton_core PUBLIC include)
tecton_defaults(tecton_core)

add_library(tecton_generators STATIC
    src/generators/panel_grid.cpp
    src/generators/execution.cpp
    src/generators/viewport.cpp
    src/generators/distribution.cpp
    src/generators/openings.cpp
    src/generators/path.cpp
    src/generators/conform.cpp
    src/generators/inspection.cpp
    src/generators/edges.cpp
    src/generators/layers.cpp
    src/generators/pattern.cpp
    src/generators/motif.cpp
    src/generators/surface.cpp
    src/generators/polygon.cpp
)
find_package(Threads REQUIRED)
target_link_libraries(tecton_generators PUBLIC tecton_core PRIVATE Threads::Threads)
tecton_defaults(tecton_generators)

option(TECTON_MAX2027 "Build the 3ds Max 2027 plug-ins" OFF)
if(TECTON_MAX2027)
    add_subdirectory(src/integrations/max2027)
endif()

if(BUILD_TESTING)
    add_executable(pattern_tests tests/pattern.cpp)
    target_link_libraries(pattern_tests PRIVATE tecton_generators)
    tecton_defaults(pattern_tests)
    foreach(suite IN ITEMS clipping invalid pattern distribution openings path seam_edits continuity bending conform direct execution sustained pressure shading viewport inspection edges expanded polygon layers procedural motifs variants surfaces limits)
        add_test(NAME pattern.${suite} COMMAND pattern_tests ${suite})
    endforeach()
    add_executable(panel_grid_tests tests/panel_grid.cpp)
    target_link_libraries(panel_grid_tests PRIVATE tecton_generators)
    tecton_defaults(panel_grid_tests)
    foreach(suite IN ITEMS geometry validation limits determinism)
        add_test(NAME panel_grid.${suite} COMMAND panel_grid_tests ${suite})
    endforeach()
endif()
