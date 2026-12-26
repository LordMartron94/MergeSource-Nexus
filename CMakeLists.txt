cmake_minimum_required(VERSION 3.20)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(Nexus LANGUAGES C)
    if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
        message(FATAL_ERROR "Use an out-of-source build: cmake -S . -B build")
    endif()
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build configuration" FORCE)
    endif()
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    include(CTest)
endif()

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
# GCC rejects // comments under -std=c90 (see CONVENTIONS.md, Language).
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_C_EXTENSIONS ON)
else()
    set(CMAKE_C_EXTENSIONS OFF)
endif()

set(nexus_project_options)
if(TARGET MergeSource::Options)
    set(nexus_project_options MergeSource::Options)
endif()


include(cmake/NexusDependencies.cmake)

file(GLOB_RECURSE nexus_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)
# GNU declarations are private to the Linux backends that require them.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set_source_files_properties(src/n_network.c src/n_platform.c src/n_filesystem.c src/n_filesystem_linux.c PROPERTIES COMPILE_DEFINITIONS _GNU_SOURCE=1)
endif()
add_library(nexus SHARED ${nexus_sources})
add_library(Nexus::Nexus ALIAS nexus)
target_include_directories(nexus PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(nexus
    PRIVATE ${nexus_project_options} Threads::Threads ${CMAKE_DL_LIBS} nexus_crypto_dependencies
    PUBLIC nexus_c89_extensions External::stb External::xxhash
)
if(UNIX)
    target_link_libraries(nexus PRIVATE m)
endif()
# n_entropy.c reads the system random source through BCryptGenRandom on Windows.
if(WIN32)
    target_link_libraries(nexus PUBLIC bcrypt)
endif()

# These public-header switches must match in Nexus and its consumers.
target_compile_definitions(nexus PUBLIC
    NEXUS_DEVELOPER_MODE=$<IF:$<CONFIG:Debug>,1,0>
    NEXUS_MEMORY_DEBUG_MODE=$<IF:$<CONFIG:Debug>,1,0>
    NEXUS_MEMORY_TRACING=$<IF:$<CONFIG:Debug>,1,0>
    $<$<BOOL:${UNIX}>:_POSIX_C_SOURCE=200809L>
)
# Preserve the archived build's C89 extension flags for this public header.
# Keep them after the general warning policy, as in the archived build.
add_library(nexus_c89_extensions INTERFACE)
target_compile_options(nexus_c89_extensions INTERFACE
    "$<$<C_COMPILER_ID:GNU,Clang>:-Wno-long-long;-Wno-variadic-macros>"
    "$<$<C_COMPILER_ID:Clang>:-fdeclspec;-Wno-gnu-zero-variadic-macro-arguments>"
)

file(GLOB nexus_test_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.c"
)
if(BUILD_TESTING AND nexus_test_sources)
    list(REMOVE_ITEM nexus_test_sources
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_hash_crypto_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_report_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_random_range_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_shuffle_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_network_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_mapping_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_memory_guard_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_memory_span_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_filesystem_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_filesystem_durability_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_filesystem_files_example.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_strings_number_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_strings_scan_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_json_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_data_arena_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_data_arena_example.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_dates_amounts_example.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_helpers_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_helpers_example.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_int128_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_int128_example.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_platform_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_line_editor_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_executable_snapshot_tests.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/n_threads_priority_tests.c"
    )
    add_executable(nexus_tests ${nexus_test_sources})
    target_link_libraries(nexus_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_tests COMMAND nexus_tests)

    add_executable(nexus_hash_crypto_tests tests/n_hash_crypto_tests.c)
    target_compile_definitions(nexus_hash_crypto_tests PRIVATE
        NEXUS_HASH_ENABLE_BLAKE3=$<BOOL:${NEXUS_HASH_ENABLE_BLAKE3}>
        NEXUS_HASH_ENABLE_ARGON2ID=$<BOOL:${NEXUS_HASH_ENABLE_ARGON2ID}>)
    target_link_libraries(nexus_hash_crypto_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_hash_crypto_tests COMMAND nexus_hash_crypto_tests)

    add_executable(nexus_random_range_tests tests/n_random_range_tests.c)
    target_link_libraries(nexus_random_range_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_random_range_tests COMMAND nexus_random_range_tests)

    add_executable(nexus_shuffle_tests tests/n_shuffle_tests.c)
    target_link_libraries(nexus_shuffle_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_shuffle_tests COMMAND nexus_shuffle_tests)

    add_executable(nexus_filesystem_durability_tests tests/n_filesystem_durability_tests.c)
    target_link_libraries(nexus_filesystem_durability_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_filesystem_durability_tests COMMAND nexus_filesystem_durability_tests)

    add_executable(nexus_strings_number_tests tests/n_strings_number_tests.c)
    target_link_libraries(nexus_strings_number_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_strings_number_tests COMMAND nexus_strings_number_tests)

    add_executable(nexus_strings_scan_tests tests/n_strings_scan_tests.c)
    target_link_libraries(nexus_strings_scan_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_strings_scan_tests COMMAND nexus_strings_scan_tests)

    add_executable(nexus_json_tests tests/n_json_tests.c)
    target_link_libraries(nexus_json_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_json_tests COMMAND nexus_json_tests)

    add_executable(nexus_data_arena_tests tests/n_data_arena_tests.c)
    target_link_libraries(nexus_data_arena_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_data_arena_tests COMMAND nexus_data_arena_tests)

    add_executable(nexus_data_arena_example tests/n_data_arena_example.c)
    target_link_libraries(nexus_data_arena_example PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_data_arena_example COMMAND nexus_data_arena_example)

    add_executable(nexus_dates_amounts_example tests/n_dates_amounts_example.c)
    target_link_libraries(nexus_dates_amounts_example PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_dates_amounts_example COMMAND nexus_dates_amounts_example)

    add_executable(nexus_helpers_tests tests/n_helpers_tests.c)
    target_link_libraries(nexus_helpers_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_helpers_tests COMMAND nexus_helpers_tests)

    if(UNIX)
        add_executable(nexus_helpers_example tests/n_helpers_example.c)
        target_link_libraries(nexus_helpers_example PRIVATE ${nexus_project_options} Nexus::Nexus)
        add_test(NAME nexus_helpers_example COMMAND nexus_helpers_example)
    endif()

    add_executable(nexus_int128_tests tests/n_int128_tests.c)
    target_link_libraries(nexus_int128_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_int128_tests COMMAND nexus_int128_tests)

    add_executable(nexus_int128_example tests/n_int128_example.c)
    target_link_libraries(nexus_int128_example PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_int128_example COMMAND nexus_int128_example)

    add_executable(nexus_filesystem_files_example tests/n_filesystem_files_example.c)
    target_link_libraries(nexus_filesystem_files_example PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_filesystem_files_example COMMAND nexus_filesystem_files_example)

    add_executable(nexus_platform_tests tests/n_platform_tests.c)
    target_link_libraries(nexus_platform_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_platform_tests COMMAND nexus_platform_tests)

    add_executable(nexus_line_editor_tests tests/n_line_editor_tests.c)
    target_link_libraries(nexus_line_editor_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_line_editor_tests COMMAND nexus_line_editor_tests)

    add_executable(nexus_memory_guard_tests tests/n_memory_guard_tests.c)
    target_link_libraries(nexus_memory_guard_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_memory_guard_tests COMMAND nexus_memory_guard_tests)

    add_executable(nexus_memory_span_tests tests/n_memory_span_tests.c)
    target_link_libraries(nexus_memory_span_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_memory_span_tests COMMAND nexus_memory_span_tests)

    # Filesystem behavior that differs between platforms. The second build runs the matcher Nexus carries for platforms without regex.h
    # (Windows) on every platform, so its behavior is checked wherever the tests run.
    add_executable(nexus_filesystem_tests tests/n_filesystem_tests.c)
    target_link_libraries(nexus_filesystem_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_filesystem_tests COMMAND nexus_filesystem_tests)

    add_executable(nexus_filesystem_builtin_regex_tests tests/n_filesystem_tests.c ${nexus_sources})
    target_include_directories(nexus_filesystem_builtin_regex_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(nexus_filesystem_builtin_regex_tests PRIVATE
        NEXUS_FILESYSTEM_BUILTIN_REGEX=1 $<TARGET_PROPERTY:nexus,INTERFACE_COMPILE_DEFINITIONS>)
    target_link_libraries(nexus_filesystem_builtin_regex_tests PRIVATE
        ${nexus_project_options} Threads::Threads ${CMAKE_DL_LIBS} nexus_crypto_dependencies nexus_c89_extensions External::stb External::xxhash)
    if(UNIX)
        target_link_libraries(nexus_filesystem_builtin_regex_tests PRIVATE m)
    endif()
    if(WIN32)
        target_link_libraries(nexus_filesystem_builtin_regex_tests PRIVATE bcrypt)
    endif()
    add_test(NAME nexus_filesystem_builtin_regex_tests COMMAND nexus_filesystem_builtin_regex_tests)

    add_executable(nexus_network_tests tests/n_network_tests.c)
    target_link_libraries(nexus_network_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_network_tests COMMAND nexus_network_tests)
    set_tests_properties(nexus_network_tests PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)

    add_executable(nexus_threads_priority_tests tests/n_threads_priority_tests.c)
    target_link_libraries(nexus_threads_priority_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_threads_priority_tests COMMAND nexus_threads_priority_tests)
    set_tests_properties(nexus_threads_priority_tests PROPERTIES TIMEOUT 30)

    add_executable(nexus_mapping_tests tests/n_mapping_tests.c)
    target_link_libraries(nexus_mapping_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_mapping_tests COMMAND nexus_mapping_tests)
    set_tests_properties(nexus_mapping_tests PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # A separate backend object redirects native operations only in tests.
        # Production Nexus contains no hooks or alternative capture path.
        add_library(nexus_executable_snapshot_test_backend OBJECT src/n_filesystem.c)
        target_link_libraries(nexus_executable_snapshot_test_backend PRIVATE ${nexus_project_options} Nexus::Nexus)
        target_compile_definitions(nexus_executable_snapshot_test_backend PRIVATE
            open=n_executable_snapshot_tests_open
            fstat=n_executable_snapshot_tests_fstat
            fstatvfs=n_executable_snapshot_tests_fstatvfs
            memfd_create=n_executable_snapshot_tests_memfd_create
            read=n_executable_snapshot_tests_read
            write=n_executable_snapshot_tests_write
            close=n_executable_snapshot_tests_close
            fcntl=n_executable_snapshot_tests_fcntl
            lseek=n_executable_snapshot_tests_lseek
            fdopen=n_executable_snapshot_tests_fdopen
        )
        add_executable(nexus_executable_snapshot_tests tests/n_executable_snapshot_tests.c
            $<TARGET_OBJECTS:nexus_executable_snapshot_test_backend>)
        target_compile_definitions(nexus_executable_snapshot_tests PRIVATE _GNU_SOURCE=1 NEXUS_EXECUTABLE_SNAPSHOT_INSTRUMENTED=1)
        target_link_libraries(nexus_executable_snapshot_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
        add_test(NAME nexus_executable_snapshot COMMAND nexus_executable_snapshot_tests)

        add_executable(nexus_executable_snapshot_client tests/n_executable_snapshot_tests.c)
        target_compile_definitions(nexus_executable_snapshot_client PRIVATE _GNU_SOURCE=1)
        target_link_libraries(nexus_executable_snapshot_client PRIVATE ${nexus_project_options} Nexus::Nexus)
        add_test(NAME nexus_executable_snapshot_client COMMAND nexus_executable_snapshot_client)
        set_tests_properties(nexus_executable_snapshot nexus_executable_snapshot_client PROPERTIES TIMEOUT 30)
    endif()
endif()

if(BUILD_TESTING)
    add_executable(nexus_report_tests tests/n_report_tests.c)
    target_link_libraries(nexus_report_tests PRIVATE ${nexus_project_options} Nexus::Nexus)
    add_test(NAME nexus_report_tests COMMAND nexus_report_tests)
endif()
