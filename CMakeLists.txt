cmake_minimum_required(VERSION 3.20)

project(EunomiaDB VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(edb STATIC src/database.c)

target_include_directories(edb PUBLIC include)

target_compile_options(edb PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)