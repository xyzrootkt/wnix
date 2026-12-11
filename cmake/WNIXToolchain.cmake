include_guard(GLOBAL)

function(wnix_configure_toolchain target)
    if(NOT WNIX_FREESTANDING)
        return()
    endif()

    target_compile_options(${target} PRIVATE
        -ffreestanding
        -fno-stack-protector
        -fno-pic
        -fno-pie
        -fno-builtin
    )

    target_compile_options(${target} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>"
        "$<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>"
    )

    target_compile_definitions(${target} PRIVATE
        WNIX_FREESTANDING=1
    )

    target_link_options(${target} PRIVATE
        -nostdlib
        -static
        -no-pie
    )
endfunction()
