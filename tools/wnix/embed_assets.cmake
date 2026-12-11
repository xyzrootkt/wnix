if(NOT DEFINED WNIX_SOURCE_ROOT OR NOT DEFINED WNIX_OUTPUT_HEADER)
    message(FATAL_ERROR "WNIX_SOURCE_ROOT and WNIX_OUTPUT_HEADER are required")
endif()

get_filename_component(output_directory "${WNIX_OUTPUT_HEADER}" DIRECTORY)
file(MAKE_DIRECTORY "${output_directory}")
file(WRITE "${WNIX_OUTPUT_HEADER}" "#pragma once\n\nnamespace wnix_cli {\nstruct EmbeddedAsset { const char* path; const char* hex; };\ninline constexpr EmbeddedAsset assets[] = {\n")

set(asset_groups
    "templates|templates"
    "cmake|wnix/cmake"
    "kernel/include|wnix/include"
    "kernel/runtime|wnix/runtime"
    "kernel/third_party|wnix/third_party"
)

foreach(asset_group IN LISTS asset_groups)
    string(REPLACE "|" ";" asset_group_parts "${asset_group}")
    list(GET asset_group_parts 0 source_directory)
    list(GET asset_group_parts 1 output_directory_prefix)
    set(source_root "${WNIX_SOURCE_ROOT}/${source_directory}")
    file(GLOB_RECURSE source_files
        LIST_DIRECTORIES false
        RELATIVE "${source_root}"
        "${source_root}/*"
    )
    list(FILTER source_files EXCLUDE REGEX "/(build|CMakeFiles)/")
    list(FILTER source_files EXCLUDE REGEX "/CMakeCache\\.txt$")
    list(SORT source_files)

    foreach(relative_path IN LISTS source_files)
        file(READ "${source_root}/${relative_path}" file_hex HEX)
        string(TOLOWER "${file_hex}" file_hex)
        file(APPEND "${WNIX_OUTPUT_HEADER}"
            "    {\"${output_directory_prefix}/${relative_path}\", \"${file_hex}\"},\n"
        )
    endforeach()
endforeach()

file(APPEND "${WNIX_OUTPUT_HEADER}" "};\n}\n")
