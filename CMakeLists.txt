cmake_minimum_required(VERSION 3.16)

project(discord-randomfacts LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

file(
    GLOB_RECURSE
        BEARSSL_SOURCES
            libs/bearssl/src/*.c
)

add_library(
    bearssl
        STATIC
            ${BEARSSL_SOURCES}
)

add_executable(
    ${PROJECT_NAME}
        src/main.c
        src/file_handler.c
        src/tcp_client.c
        src/http_client.c
        src/json_handler.c
        src/websocket_client.c
)

target_include_directories(
    ${PROJECT_NAME}
        SYSTEM PRIVATE
            libs/jsmn/inc
        PRIVATE
            inc
            inc/generated
)

target_include_directories(
    bearssl
        PUBLIC
            libs/bearssl/inc
        PRIVATE
            libs/bearssl/src
)

target_link_libraries(
    ${PROJECT_NAME}
        PRIVATE
            ws2_32
            bearssl
)

target_compile_options(
    ${PROJECT_NAME}
        PRIVATE
            -fdiagnostics-text-art-charset=ascii
            -std=c17
            -Wall
            -Wextra
            -Wpedantic
            -Werror
            -Wvla
            -Walloca
            -Wtrampolines
            -Wjump-misses-init
            -Wimplicit-fallthrough=5
            -Wswitch-enum
            -Wswitch-default
            -Wundef
            -Wunused-macros
            -Warray-bounds=2
            -Wstringop-overflow=4
            -Wuse-after-free=3
            -Wnull-dereference
            -Wformat=2
            -Wformat-overflow=2
            -Wformat-truncation=2
            -Wformat-signedness
            -Wstrict-prototypes
            -Wmissing-prototypes
            -Wmissing-variable-declarations
            -Wold-style-definition
            -Wconversion
            -Warith-conversion
            -Wcast-align=strict
            -Wcast-qual
            -Wwrite-strings
            -Wbad-function-cast
            -Wshadow
            -Wlogical-op
            -Wduplicated-cond
            -Wduplicated-branches
            -Wnested-externs
            -Wredundant-decls
            -Wdouble-promotion
            -Wfloat-equal
            -Wbidi-chars=any,ucn
            -O2
            # -fanalyzer
            # -fsanitize=address
            # -fsanitize=undefined
            # -fsanitize=thread
)
