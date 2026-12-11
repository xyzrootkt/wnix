cmake_minimum_required(VERSION 3.25)

project(wnix_sdk LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT AND DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local/share/wnix" CACHE PATH "wnix install prefix" FORCE)
endif()

include(CTest)
include("${PROJECT_SOURCE_DIR}/cmake/WNIXInstall.cmake")

add_library(wnix_template_clangd OBJECT EXCLUDE_FROM_ALL
    templates/Minimal/src/main.cpp
    templates/VGA/src/main.cpp
    templates/standard/src/main.cpp
)
target_include_directories(wnix_template_clangd PRIVATE
    "${PROJECT_SOURCE_DIR}/kernel/include"
)
target_compile_features(wnix_template_clangd PRIVATE cxx_std_20)
foreach(include_directory IN LISTS CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    target_compile_options(wnix_template_clangd PRIVATE
        "-isystem${include_directory}"
    )
endforeach()

wnix_install_toolchain()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

add_subdirectory(tools/wnix)
