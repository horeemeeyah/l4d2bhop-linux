cmake_minimum_required(VERSION 3.20)
project(l4d2_bhop_ext LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(l4d2_bhop
    src/main.cpp
    src/process.cpp
    src/elf_build_id.cpp
    src/input.cpp
)

target_compile_options(l4d2_bhop PRIVATE -Wall -Wextra -Wpedantic)
