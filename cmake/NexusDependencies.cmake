# MergeSource supplies these targets. Other consumers get the same policy
# and pinned upstream sources without needing the private workspace.
if(NOT TARGET MergeSource::Options)
    add_library(nexus_build_options INTERFACE)
    add_library(MergeSource::Options ALIAS nexus_build_options)
    target_compile_options(nexus_build_options INTERFACE
        "$<$<COMPILE_LANG_AND_ID:C,GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Werror=vla;-Werror=switch;-Wc++-compat;-Wdeclaration-after-statement;-Wshadow;-Wcast-qual;-Wstrict-prototypes;-Wmissing-prototypes;-fwrapv;-fno-strict-aliasing;-fno-delete-null-pointer-checks;-fno-omit-frame-pointer>"
    )
endif()

if(NOT TARGET Threads::Threads)
    find_package(Threads REQUIRED)
endif()

if(NOT TARGET External::stb)
    include(FetchContent)
    FetchContent_Declare(nexus_stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG 31c1ad37456438565541f4919958214b6e762fb4
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(nexus_stb)
    # Upstream supplies the header; the implementation belongs to this build.
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/stb_sprintf_impl.c" CONTENT
        "#define STB_SPRINTF_IMPLEMENTATION\n#include \"stb_sprintf.h\"\n")
    add_library(nexus_stb STATIC "${CMAKE_CURRENT_BINARY_DIR}/stb_sprintf_impl.c")
    add_library(External::stb ALIAS nexus_stb)
    target_include_directories(nexus_stb SYSTEM PUBLIC "${nexus_stb_SOURCE_DIR}")
    set_target_properties(nexus_stb PROPERTIES C_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON)
endif()

if(NOT TARGET External::xxhash)
    include(FetchContent)
    FetchContent_Declare(nexus_xxhash
        GIT_REPOSITORY https://github.com/Cyan4973/xxHash.git
        GIT_TAG c0b5ea995d66691734b1a79ad89e73a0d2fd5a53
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(nexus_xxhash)
    add_library(nexus_xxhash STATIC "${nexus_xxhash_SOURCE_DIR}/xxhash.c")
    add_library(External::xxhash ALIAS nexus_xxhash)
    target_include_directories(nexus_xxhash SYSTEM PUBLIC "${nexus_xxhash_SOURCE_DIR}")
    set_target_properties(nexus_xxhash PROPERTIES C_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON)
endif()
