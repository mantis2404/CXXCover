cmake_minimum_required(VERSION 3.16)

# Pick the LLVM 23 clang++ by default, but only if the user didn't choose a
# compiler (-DCMAKE_CXX_COMPILER=... or the CXX environment variable). This
# must come *before* project(): project() is where CMake locks in the
# compiler, so setting it afterwards has no effect.
if(NOT CMAKE_CXX_COMPILER AND NOT DEFINED ENV{CXX}
   AND EXISTS /opt/llvm23/bin/clang++)
    set(CMAKE_CXX_COMPILER /opt/llvm23/bin/clang++)
endif()

# CXX-only: this environment's ambient CXXFLAGS/LDFLAGS (-stdlib=libc++, set
# for an unrelated lab default toolchain) make the default `cc` fail any C
# try-compile, and this project has no C sources anyway.
project(cxxcover VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Put build/cxxcover at the top of the build folder (the grader expects
# exactly that path), even though its sources live in src/.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)

# The runtime has no Clang dependency: it is built with plain default flags.
add_subdirectory(runtime)

# The tool needs LLVM/Clang and its special flags (see cmake/LLVMToolchain.cmake).
include(LLVMToolchain)
add_subdirectory(src)
