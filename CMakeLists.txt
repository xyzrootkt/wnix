cmake_minimum_required(VERSION 3.25)

project(wnix_sdk LANGUAGES CXX)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT AND DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local/share/wnix" CACHE PATH "wnix install prefix" FORCE)
endif()

include(CTest)
include("${PROJECT_SOURCE_DIR}/cmake/WNIXInstall.cmake")

wnix_install_toolchain()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

add_subdirectory(tools/wnix)
