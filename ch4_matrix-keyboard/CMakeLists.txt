cmake_minimum_required(VERSION 3.19)

set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../tools")
file(REAL_PATH "../tools/toolchain-SDCC.cmake" CMAKE_TOOLCHAIN_FILE EXPAND_TILDE)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(ch4_matrix-keyboard LANGUAGES ASM C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory("src")
