cmake_minimum_required(VERSION 3.22)
project(SWEL LANGUAGES C)

option(SWEL_SOURCE_DIRECTORY "SWEL location" "${PROJECT_SOURCE_DIR}/../src")

SET(CMAKE_INSTALL_RPATH "${PROJECT_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)

set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_C_COMPILER clang)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED true)
set(CMAKE_BUILD_TYPE Debug)

add_compile_options(-Wextra -O0 -g)
add_link_options(-Wextra -O0 -g)

include_directories(.)
include_directories(${SWEL_SOURCE_DIRECTORY}/src)

add_executable(swel_test
        src/tokenizer_util.c
        src/tokenizer.c
        src/re.c
        examples/main.c)

install (
        TARGETS swel_test
        RUNTIME DESTINATION ${PROJECT_SOURCE_DIR}/bin
)
