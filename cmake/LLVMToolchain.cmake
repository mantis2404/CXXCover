# Finds the LLVM/Clang 23 install and defines one INTERFACE target,
# `cxxcover::clang`, that carries everything a Clang-using target needs:
# include paths, the library, and the two ABI-matching flags.
#
# Any target that links `cxxcover::clang` gets these settings; nothing else
# does. In particular the runtime library never sees them.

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

add_library(cxxcover_clang INTERFACE)
add_library(cxxcover::clang ALIAS cxxcover_clang)

target_include_directories(cxxcover_clang SYSTEM INTERFACE ${LLVM_INCLUDE_DIRS})
target_link_directories(cxxcover_clang INTERFACE ${LLVM_LIBRARY_DIR})
target_link_libraries(cxxcover_clang INTERFACE clang-cpp)

# libclang-cpp.so was built against libstdc++; match its ABI (this clang
# otherwise defaults to libc++ here) or symbols fail to resolve at link time.
target_compile_options(cxxcover_clang INTERFACE -stdlib=libstdc++)
target_link_options(cxxcover_clang INTERFACE -stdlib=libstdc++)

# This LLVM/Clang build was compiled with -fno-rtti (llvm-config --has-rtti
# is NO), so it never emits typeinfo for classes like ASTFrontendAction or
# ASTConsumer. Compiling our TU with the default -frtti makes our derived
# classes' typeinfo reference those missing base symbols, which fails at
# link time. Match the library's RTTI setting.
target_compile_options(cxxcover_clang INTERFACE -fno-rtti)
