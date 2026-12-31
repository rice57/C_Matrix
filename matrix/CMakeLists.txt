cmake_minimum_required(VERSION 3.21)
project(matrix VERSION 0.1.0 LANGUAGES C)

set(MAT_USE_DOUBLE OFF CACHE BOOL "Use double instead of float for matrix elements")
set(MAT_BUILD_TESTS OFF CACHE BOOL "Build the matrix unit tests")

add_library(matrix STATIC
    Src/mat_core.c
    Src/mat_mult.c
    Src/mat_trans.c
    Src/mat_arith.c
    Src/mat_alloc.c
)

target_include_directories(matrix PUBLIC Inc)
target_compile_features(matrix PUBLIC c_std_99)

# PUBLIC because it changes mat_real_t in the headers users include.
if(MAT_USE_DOUBLE)
    target_compile_definitions(matrix PUBLIC MAT_USE_DOUBLE)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(matrix PRIVATE -Wall -Wextra -Wpedantic -Wdouble-promotion)
endif()

if(MAT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif()
