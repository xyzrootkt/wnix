include_guard(GLOBAL)

set(WNIX_ARCH "x86_64" CACHE STRING "Target architecture")
set_property(CACHE WNIX_ARCH PROPERTY STRINGS
    x86_64
    i686
    aarch64
    riscv64
)

set(WNIX_BUILD_TYPE "Debug" CACHE STRING "Build type")

option(WNIX_BUILD_TESTS "Build WNIX tests" ON)
option(WNIX_BUILD_EXAMPLES "Build WNIX examples" ON)
option(WNIX_ENABLE_LTO "Enable link-time optimization" OFF)
option(WNIX_ENABLE_ASSERTIONS "Enable assertions" ON)
option(WNIX_ENABLE_WARNINGS "Enable compiler warnings" ON)

option(WNIX_FREESTANDING "Build for freestanding environment" ON)
option(WNIX_ENABLE_EXCEPTIONS "Enable C++ exceptions" OFF)
option(WNIX_ENABLE_RTTI "Enable RTTI" OFF)

set(WNIX_TARGET_TRIPLE "" CACHE STRING "Target triple")
set(WNIX_SYSROOT "" CACHE PATH "Target sysroot")

if(NOT WNIX_ARCH MATCHES "^(x86_64|i686|aarch64|riscv64)$")
    message(FATAL_ERROR "Unsupported WNIX_ARCH: ${WNIX_ARCH}")
endif()
