# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
# TECTON KIT | Original author: Mohammadreza Mohseni
# https://github.com/mohsenicreative/TECTON-KIT

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    message(FATAL_ERROR "Use scripts/build-max2027.cmd for the x64 release runtime build")
endif()
set(MAX2027_SDK "$ENV{ProgramW6432}/Autodesk/3ds Max 2027 SDK/maxsdk" CACHE PATH "Max 2027 SDK root")
enable_language(RC)
function(tecton_max_plugin target source suffix)
    add_library(${target} MODULE ${source}.cpp ${source}.rc)
    tecton_defaults(${target})
    target_include_directories(${target} SYSTEM PRIVATE "${MAX2027_SDK}/include")
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE WIN64 WIN32_LEAN_AND_MEAN
        NOMINMAX _ADESK_3DSMAX_WINDOWS_ _WINDOWS SECURE_SCL=0)
    target_link_libraries(${target} PRIVATE tecton_generators)
    foreach(lib IN ITEMS core geom mesh maxutil paramblk2 bmm)
        target_link_libraries(${target} PRIVATE "${MAX2027_SDK}/lib/x64/Release/${lib}.lib")
    endforeach()
    set_target_properties(${target} PROPERTIES SUFFIX "${suffix}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/v43"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/v43")
endfunction()
tecton_max_plugin(TectonPanelGrid panel_grid .dlo)
tecton_max_plugin(TectonPattern pattern .dlm)
target_sources(TectonPattern PRIVATE nitrous.cpp handles.cpp)
target_link_libraries(TectonPattern PRIVATE "${MAX2027_SDK}/lib/x64/Release/GraphicsDriver.lib")
target_link_libraries(TectonPattern PRIVATE "${MAX2027_SDK}/lib/x64/Release/GraphicsUtility.lib"
"${MAX2027_SDK}/lib/x64/Release/MaxGraphicsObjects.lib"
"${MAX2027_SDK}/lib/x64/Release/optimesh.lib")
target_link_libraries(TectonPattern PRIVATE "${MAX2027_SDK}/lib/x64/Release/DataBridge.lib")

set(TECTON_QT_ROOT "C:/Qt/6.8.3/msvc2022_64" CACHE PATH "Max 2027 Qt kit")
find_package(Qt6 6.8.3 EXACT REQUIRED COMPONENTS Widgets PATHS "${TECTON_QT_ROOT}" NO_DEFAULT_PATH)
add_library(tecton_gallery STATIC visual.cpp studio.cpp configuration.cpp gallery.cpp editor.cpp repeat.cpp preview.cpp opening_editor.cpp path_editor.cpp surface_editor.cpp designer.cpp preset.cpp)
tecton_defaults(tecton_gallery)
target_link_libraries(tecton_gallery PUBLIC tecton_generators Qt6::Widgets)
target_link_libraries(TectonPattern PRIVATE tecton_gallery comctl32)
target_compile_definitions(TectonPattern PRIVATE QT_NO_KEYWORDS)

if(BUILD_TESTING)
    add_executable(compositor_probe ../../../tests/max2027/compositor.cpp)
    tecton_defaults(compositor_probe)
    target_link_libraries(compositor_probe PRIVATE dwmapi advapi32)
    add_executable(gallery_tests ../../../tests/max2027/gallery.cpp)
    tecton_defaults(gallery_tests)
    target_include_directories(gallery_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(gallery_tests PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(gallery_tests PRIVATE tecton_gallery)
    add_test(NAME max2027.gallery COMMAND gallery_tests "${PROJECT_SOURCE_DIR}/presets")
    add_test(NAME max2027.gallery_hidpi COMMAND gallery_tests "${PROJECT_SOURCE_DIR}/presets")
    set_tests_properties(max2027.gallery max2027.gallery_hidpi PROPERTIES TIMEOUT 60
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${TECTON_QT_ROOT}/plugins"
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${TECTON_QT_ROOT}/bin")
    set_property(TEST max2027.gallery_hidpi APPEND PROPERTY ENVIRONMENT "QT_SCALE_FACTOR=2")
endif()
