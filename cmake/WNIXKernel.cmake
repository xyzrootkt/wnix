include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/WNIXWarnings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/WNIXPlatform.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/WNIXToolchain.cmake")

function(wnix_add_kernel target)
    cmake_parse_arguments(
        ARG
        ""
        "LINKER_SCRIPT"
        "SOURCES;INCLUDE_DIRECTORIES"
        ${ARGN}
    )

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR
            "wnix_add_kernel(${target}): SOURCES are required"
        )
    endif()

    add_executable(${target} ${ARG_SOURCES})

    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        OUTPUT_NAME "${target}.elf"
        SUFFIX ""
    )

    target_include_directories(${target} PRIVATE
        ${ARG_INCLUDE_DIRECTORIES}
    )

    wnix_enable_warnings(${target})
    wnix_configure_platform(${target})
    wnix_configure_toolchain(${target})

    if(WNIX_ARCH STREQUAL "x86_64")
        if(NOT CMAKE_ASM_COMPILER_LOADED)
            message(FATAL_ERROR
                "wnix_add_kernel(${target}): enable ASM in the project languages"
            )
        endif()

        set(runtime_directory "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../runtime")
        if(NOT IS_DIRECTORY "${runtime_directory}")
            set(runtime_directory "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/runtime")
        endif()
        target_sources(${target} PRIVATE
            "${runtime_directory}/main.cpp"
            "${runtime_directory}/x86_64/interrupts.S"
            "${runtime_directory}/x86_64/interrupts.cpp"
        )
        target_compile_options(${target} PRIVATE -mno-red-zone)
        set_source_files_properties("${runtime_directory}/x86_64/interrupts.cpp"
            PROPERTIES COMPILE_OPTIONS -mgeneral-regs-only
        )
    endif()

    if(ARG_LINKER_SCRIPT)
        target_link_options(${target} PRIVATE
            "-T${ARG_LINKER_SCRIPT}"
        )

        set_property(TARGET ${target} APPEND PROPERTY
            LINK_DEPENDS "${ARG_LINKER_SCRIPT}"
        )
    endif()
endfunction()
