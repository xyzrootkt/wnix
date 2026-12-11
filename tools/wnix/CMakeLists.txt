cmake_minimum_required(VERSION 3.25)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(wnix_cli LANGUAGES CXX)
    set(WNIX_SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
    if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT AND DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
        set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local/share/wnix" CACHE PATH "wnix install prefix" FORCE)
    endif()
    include("${WNIX_SOURCE_ROOT}/cmake/WNIXInstall.cmake")
    wnix_install_toolchain()
else()
    set(WNIX_SOURCE_ROOT "${PROJECT_SOURCE_DIR}")
endif()

file(GLOB_RECURSE WNIX_EMBEDDED_ASSETS CONFIGURE_DEPENDS
    LIST_DIRECTORIES false
    "${WNIX_SOURCE_ROOT}/templates/*"
    "${WNIX_SOURCE_ROOT}/cmake/*"
    "${WNIX_SOURCE_ROOT}/kernel/include/*"
    "${WNIX_SOURCE_ROOT}/kernel/runtime/*"
    "${WNIX_SOURCE_ROOT}/kernel/third_party/*"
)
list(FILTER WNIX_EMBEDDED_ASSETS EXCLUDE REGEX "/(build|CMakeFiles)/")
list(FILTER WNIX_EMBEDDED_ASSETS EXCLUDE REGEX "/CMakeCache\\.txt$")

set(WNIX_EMBEDDED_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_assets.hpp")

add_custom_command(
    OUTPUT "${WNIX_EMBEDDED_HEADER}"
    COMMAND "${CMAKE_COMMAND}"
        "-DWNIX_SOURCE_ROOT=${WNIX_SOURCE_ROOT}"
        "-DWNIX_OUTPUT_HEADER=${WNIX_EMBEDDED_HEADER}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/embed_assets.cmake"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/embed_assets.cmake"
        ${WNIX_EMBEDDED_ASSETS}
    VERBATIM
)

add_executable(wnix main.cpp "${WNIX_EMBEDDED_HEADER}")
target_include_directories(wnix PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(wnix PRIVATE cxx_std_20)

install(TARGETS wnix RUNTIME DESTINATION bin)
