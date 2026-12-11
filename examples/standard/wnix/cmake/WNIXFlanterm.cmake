include_guard(GLOBAL)

function(wnix_enable_flanterm target)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "wnix_enable_flanterm(${target}): target does not exist")
    endif()
    if(NOT CMAKE_C_COMPILER_LOADED)
        message(FATAL_ERROR "wnix_enable_flanterm(${target}): enable C in the project languages")
    endif()

    set(flanterm_source_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../third_party/flanterm/src")
    set(flanterm_sources
        "${flanterm_source_dir}/flanterm.c"
        "${flanterm_source_dir}/flanterm_backends/fb.c"
    )
    set(memory_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../runtime/memory.cpp")
    set(console_init_source "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../runtime/flanterm_init.cpp")
    target_sources(${target} PRIVATE
        ${flanterm_sources}
        "${memory_source}"
        "${console_init_source}"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../runtime/flanterm.cpp"
    )
    target_include_directories(${target} PRIVATE "${flanterm_source_dir}")
    set_target_properties(${target} PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        set_source_files_properties(${flanterm_sources} PROPERTIES
            COMPILE_OPTIONS "-Wno-conversion;-Wno-sign-conversion"
        )
    endif()

    if(WNIX_ARCH STREQUAL "x86_64")
        set_property(SOURCE ${flanterm_sources} "${memory_source}" "${console_init_source}"
            APPEND PROPERTY COMPILE_OPTIONS -mgeneral-regs-only
        )
    endif()
endfunction()
