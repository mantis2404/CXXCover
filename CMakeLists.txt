cmake_minimum_required(VERSION 3.16)

# CXX-only: this environment's ambient CXXFLAGS/LDFLAGS (-stdlib=libc++, set
# for an unrelated lab default toolchain) make the default `cc` fail any C
# try-compile, and this project has no C sources anyway.
project(cxxcover CXX)

if(NOT CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER /opt/llvm23/bin/clang++)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# This LLVM install's ClangConfig.cmake references MLIR imported targets
# that aren't shipped, so find_package(Clang CONFIG) fails even though the
# libraries are present. Locate the toolchain via llvm-config instead and
# link against libclang-cpp.so, which bundles Tooling/Frontend/AST/Basic.
find_program(LLVM_CONFIG_EXE
    NAMES llvm-config llvm-config-23
    PATHS /opt/llvm23/bin
    REQUIRED
)

execute_process(
    COMMAND ${LLVM_CONFIG_EXE} --includedir
    OUTPUT_VARIABLE LLVM_INCLUDE_DIRS
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
    COMMAND ${LLVM_CONFIG_EXE} --libdir
    OUTPUT_VARIABLE LLVM_LIBRARY_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

include_directories(${LLVM_INCLUDE_DIRS})
link_directories(${LLVM_LIBRARY_DIR})

# libclang-cpp.so was built against libstdc++; match its ABI (this clang
# otherwise defaults to libc++ here) or symbols fail to resolve at link time.
add_compile_options(-stdlib=libstdc++)
add_link_options(-stdlib=libstdc++)

# This LLVM/Clang build was compiled with -fno-rtti (llvm-config --has-rtti
# is NO), so it never emits typeinfo for classes like ASTFrontendAction or
# ASTConsumer. Compiling our TU with the default -frtti makes our derived
# classes' typeinfo reference those missing base symbols, which fails at
# link time. Match the library's RTTI setting.
add_compile_options(-fno-rtti)

# --- cxxcover: the assignment deliverable -----------------------------------

# src/Report.cpp is not provided -- you write it (see README.md), then add
# it to this list.
add_executable(cxxcover
    src/main.cpp
    src/Instrumenter.cpp
)

target_include_directories(cxxcover
    PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(cxxcover
    PRIVATE
    clang-cpp
)

# --- cxxcover runtime library ----------------------------------------------
#
# Not linked into the cxxcover tool itself: this is compiled directly
# alongside each *instrumented* program, per the workflow in README.md
# section 17, e.g.:
#
#   clang++ build/example.instrumented.cpp runtime/coverage_runtime.cpp \
#       -Iruntime -o build/example
#
# It has no Clang/LLVM dependency and builds with any C++17 compiler, but is
# also built here as a plain library so `cmake --build build` alone proves
# it compiles.

add_library(cxxcover_runtime STATIC
    runtime/coverage_runtime.cpp
)

target_include_directories(cxxcover_runtime
    PUBLIC
    ${CMAKE_SOURCE_DIR}/runtime
)
