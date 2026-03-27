cmake_minimum_required(VERSION 3.20)
project(ClangTidyCPython)

find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
message(STATUS "Using ClangConfig.cmake in: ${Clang_DIR}")

list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include(AddLLVM)

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${CLANG_INCLUDE_DIRS})

separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
add_definitions(${LLVM_DEFINITIONS_LIST})

add_library(ClangTidyCPython MODULE
  src/CPythonModule.cpp
  src/MethodDefCheck.cpp
)

target_link_libraries(ClangTidyCPython PRIVATE
  clangTidy
  clangTidyUtils
  clangASTMatchers
  clangBasic
  clangAST
)

set_target_properties(ClangTidyCPython PROPERTIES
  CXX_STANDARD 17
  CXX_STANDARD_REQUIRED ON
)
