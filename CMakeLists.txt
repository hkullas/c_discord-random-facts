cmake_minimum_required(VERSION 3.16)

project(discord-randomfacts LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(${PROJECT_NAME}
    src/main.c
    src/file_handler.c
)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        inc
)

target_compile_definitions(${PROJECT_NAME}
    PRIVATE
        _CRT_SECURE_NO_WARNINGS
)
