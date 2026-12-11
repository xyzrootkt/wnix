add_executable(wnix_sdk_tests sdk_tests.cpp)
target_include_directories(wnix_sdk_tests PRIVATE "${PROJECT_SOURCE_DIR}/kernel/include")
target_compile_features(wnix_sdk_tests PRIVATE cxx_std_20)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(wnix_sdk_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_test(NAME wnix_sdk_tests COMMAND wnix_sdk_tests)
