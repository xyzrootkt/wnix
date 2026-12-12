include_guard(GLOBAL)

include(GNUInstallDirs)

set(WNIX_LIMINE_DIR "" CACHE PATH "Path to Limine v11.x-binary files")

function(wnix_install_toolchain)
    install(
        DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/include/"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )

    install(
        DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/wnix/cmake"
    )

    install(
        DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/third_party/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/wnix/third_party"
    )

    install(
        DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/runtime/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/wnix/runtime"
    )

    install(
        DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../templates/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/wnix/templates"
        PATTERN "build" EXCLUDE
        PATTERN "CMakeFiles" EXCLUDE
        PATTERN "CMakeCache.txt" EXCLUDE
    )

    install(
        DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../docs/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/wnix/docs"
        PATTERN "build" EXCLUDE
    )

    if(WNIX_LIMINE_DIR)
        foreach(file IN ITEMS
                limine-bios.sys
                limine-bios-cd.bin
                limine-uefi-cd.bin)
            if(NOT EXISTS "${WNIX_LIMINE_DIR}/${file}")
                message(FATAL_ERROR "WNIX_LIMINE_DIR is missing ${file}")
            endif()
        endforeach()

        install(
            FILES
                "${WNIX_LIMINE_DIR}/limine-bios.sys"
                "${WNIX_LIMINE_DIR}/limine-bios-cd.bin"
                "${WNIX_LIMINE_DIR}/limine-uefi-cd.bin"
            DESTINATION limine
        )

        if(EXISTS "${WNIX_LIMINE_DIR}/limine")
            install(
                PROGRAMS "${WNIX_LIMINE_DIR}/limine"
                DESTINATION "${CMAKE_INSTALL_BINDIR}"
            )
        endif()
    endif()
endfunction()
