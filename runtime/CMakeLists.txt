# cxxcover runtime library.
#
# Not linked into the cxxcover tool itself: it is compiled directly alongside
# each *instrumented* program, e.g.:
#
#   clang++ -std=c++17 build/example.instrumented.cpp runtime/coverage_runtime.cpp \
#       -Iruntime -o build/example
#
# It has no Clang/LLVM dependency and must build with any C++17 compiler and
# default flags. It is built here as a plain library only so that
# `cmake --build build` proves it compiles (produces build/libcxxcover_runtime.a).

add_library(cxxcover_runtime STATIC
    coverage_runtime.cpp
)

target_include_directories(cxxcover_runtime
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
