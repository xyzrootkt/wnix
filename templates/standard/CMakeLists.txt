cmake_minimum_required(VERSION 3.25)

project(@PROJECT_NAME@ LANGUAGES C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(WNIX_ARCH "x86_64" CACHE STRING "Target architecture")

include("${CMAKE_CURRENT_SOURCE_DIR}/wnix/cmake/WNIX.cmake")

wnix_add_kernel(${PROJECT_NAME}
    SOURCES
        src/main.cpp

    INCLUDE_DIRECTORIES
        "${CMAKE_CURRENT_SOURCE_DIR}/wnix/include"

    LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linker.ld"
)

target_compile_options(${PROJECT_NAME} PRIVATE -mcmodel=kernel)
foreach(include_directory IN LISTS CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    target_compile_options(${PROJECT_NAME} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:-isystem${include_directory}>"
    )
endforeach()
wnix_enable_flanterm(${PROJECT_NAME})
