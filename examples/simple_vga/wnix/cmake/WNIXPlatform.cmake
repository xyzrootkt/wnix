include_guard(GLOBAL)

function(wnix_configure_platform target)
    if(WNIX_ARCH STREQUAL "x86_64")
        target_compile_definitions(${target} PRIVATE
            WNIX_ARCH_X86_64=1
        )
    elseif(WNIX_ARCH STREQUAL "i686")
        target_compile_definitions(${target} PRIVATE
            WNIX_ARCH_I686=1
        )
    elseif(WNIX_ARCH STREQUAL "aarch64")
        target_compile_definitions(${target} PRIVATE
            WNIX_ARCH_AARCH64=1
        )
    elseif(WNIX_ARCH STREQUAL "riscv64")
        target_compile_definitions(${target} PRIVATE
            WNIX_ARCH_RISCV64=1
        )
    endif()
endfunction()
