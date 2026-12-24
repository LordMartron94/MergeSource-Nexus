# MergeSource supplies these targets. Other consumers get the same policy
# and pinned upstream sources without needing the private workspace.
if(NOT TARGET MergeSource::Options)
    add_library(nexus_build_options INTERFACE)
    add_library(MergeSource::Options ALIAS nexus_build_options)
    target_compile_options(nexus_build_options INTERFACE
        "$<$<COMPILE_LANG_AND_ID:C,GNU,Clang>:-Wall;-Wextra;-Werror=vla;-Werror=switch;-Wc++-compat;-Wdeclaration-after-statement;-Wshadow;-Wcast-qual;-Wstrict-prototypes;-Wmissing-prototypes;-fwrapv;-fno-strict-aliasing;-fno-delete-null-pointer-checks;-fno-omit-frame-pointer>"
        "$<$<COMPILE_LANG_AND_ID:C,Clang>:-Wpedantic;-Wno-comment;-Wno-variadic-macros>"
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

# stb_sprintf negates the most negative int64 in signed arithmetic, which only wrapping defines. Also for
# a target the parent project provides.
get_target_property(nexus_stb_target External::stb ALIASED_TARGET)
if(NOT nexus_stb_target)
    set(nexus_stb_target External::stb)
endif()
target_compile_options(${nexus_stb_target} PRIVATE "$<$<COMPILE_LANG_AND_ID:C,GNU,Clang>:-fwrapv>")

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

# Backend types remain private to n_hash.c. OpenSSL 3 supplies EVP_Q_mac.
find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)
option(NEXUS_HASH_ENABLE_BLAKE3 "Enable the BLAKE3 backend" ON)
option(NEXUS_HASH_ENABLE_ARGON2ID "Enable the Argon2id backend" ON)
add_library(nexus_crypto_dependencies INTERFACE)
target_link_libraries(nexus_crypto_dependencies INTERFACE OpenSSL::Crypto)
target_compile_definitions(nexus_crypto_dependencies INTERFACE
    NEXUS_HASH_ENABLE_BLAKE3=$<BOOL:${NEXUS_HASH_ENABLE_BLAKE3}>
    NEXUS_HASH_ENABLE_ARGON2ID=$<BOOL:${NEXUS_HASH_ENABLE_ARGON2ID}>
)
if(NEXUS_HASH_ENABLE_BLAKE3)
    include(FetchContent)
    FetchContent_Declare(nexus_blake3
        GIT_REPOSITORY https://github.com/BLAKE3-team/BLAKE3.git
        GIT_TAG df610ddc3b93841ffc59a87e3da659a15910eb46
        SOURCE_SUBDIR c
    )
    FetchContent_MakeAvailable(nexus_blake3)
    set_target_properties(blake3 PROPERTIES POSITION_INDEPENDENT_CODE ON)
    # The backend uses C99 internally; its C89-compatible header does not
    # require upgrading Nexus or its clients to the backend's dialect.
    target_link_libraries(nexus_crypto_dependencies INTERFACE $<LINK_ONLY:BLAKE3::blake3>)
    target_include_directories(nexus_crypto_dependencies SYSTEM INTERFACE
        $<TARGET_PROPERTY:BLAKE3::blake3,INTERFACE_INCLUDE_DIRECTORIES>)
endif()
if(NEXUS_HASH_ENABLE_ARGON2ID)
    include(FetchContent)
    FetchContent_Declare(nexus_argon2_source
        GIT_REPOSITORY https://github.com/P-H-C/phc-winner-argon2.git
        GIT_TAG 62358ba2123abd17fccf2a108a301d4b52c01a7c
    )
    FetchContent_MakeAvailable(nexus_argon2_source)
    add_library(nexus_argon2 STATIC
        ${nexus_argon2_source_SOURCE_DIR}/src/argon2.c
        ${nexus_argon2_source_SOURCE_DIR}/src/core.c
        ${nexus_argon2_source_SOURCE_DIR}/src/blake2/blake2b.c
        ${nexus_argon2_source_SOURCE_DIR}/src/thread.c
        ${nexus_argon2_source_SOURCE_DIR}/src/encoding.c
        ${nexus_argon2_source_SOURCE_DIR}/src/ref.c
    )
    target_include_directories(nexus_argon2 SYSTEM PUBLIC ${nexus_argon2_source_SOURCE_DIR}/include)
    target_link_libraries(nexus_argon2 PRIVATE Threads::Threads)
    set_target_properties(nexus_argon2 PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(nexus_crypto_dependencies INTERFACE nexus_argon2)
endif()
