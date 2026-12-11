cmake_minimum_required(VERSION 3.16)

project(discord-randomfacts LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(${PROJECT_NAME}
    src/main.c
    src/file_handler.c
    src/tcp_client.c
    src/http_client.c
)

target_include_directories(${PROJECT_NAME}
    SYSTEM PRIVATE
        libs/jsmn/inc
    PRIVATE
        inc
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        ws2_32
)

target_compile_options(discord-randomfacts PRIVATE
    -fdiagnostics-text-art-charset=ascii
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    -Wformat=2
    -Wmisleading-indentation
    -Wconversion
    -Wshadow
    -Wstrict-prototypes
    -Wmissing-prototypes
    -Wcast-qual
    -Wswitch-enum
    -Wundef
    -Wformat-overflow=2
    # -Wvla
    # -Wformat-truncation=2
    # -fanalyzer
)

find_program(CPPCHECK_EXECUTABLE NAMES cppcheck REQUIRED)

add_custom_target(static_analysis ALL
    COMMAND ${CPPCHECK_EXECUTABLE}
        -I${CMAKE_CURRENT_SOURCE_DIR}/inc
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        --inconclusive
        --check-level=exhaustive
        --std=c17
        --platform=win64
        --library=windows
        --error-exitcode=1
        --enable=warning,performance,portability
        # --enable=all
    VERBATIM
)
