cmake_minimum_required(VERSION 3.25)

project(standard LANGUAGES C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(WNIX_ARCH "x86_64" CACHE STRING "Target architecture")

if(NOT DEFINED WNIX_SDK_CMAKE_DIR)
    set(WNIX_SDK_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
endif()
if(NOT DEFINED WNIX_SDK_INCLUDE_DIR)
    set(WNIX_SDK_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../kernel/include")
endif()

include("${WNIX_SDK_CMAKE_DIR}/WNIX.cmake")

wnix_add_kernel(${PROJECT_NAME}
    SOURCES
        src/main.cpp

    INCLUDE_DIRECTORIES
        "${WNIX_SDK_INCLUDE_DIR}"

    LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld"
)

target_compile_options(${PROJECT_NAME} PRIVATE -mcmodel=kernel)
foreach(include_directory IN LISTS CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    target_compile_options(${PROJECT_NAME} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:-isystem${include_directory}>"
    )
endforeach()
wnix_enable_flanterm(${PROJECT_NAME})
