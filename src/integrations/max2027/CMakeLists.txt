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
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/v6"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins/v6")
endfunction()
tecton_max_plugin(TectonKit grid .dlo)
