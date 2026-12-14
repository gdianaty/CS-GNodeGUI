cmake_minimum_required(VERSION 3.16)
project(gnodegui-root VERSION 0.0.0)

option(GNODEGUI_ENABLE_TESTS "" ON)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  # MSVC compiler options
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
else()
  # GNU compiler options
  set(CMAKE_CXX_FLAGS
      "${CMAKE_CXX_FLAGS} -g -Wall -Wextra -Wno-dangling-reference -O3 -pthread"
  )
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---  dependencies

# CopperSpice (point CMAKE_PREFIX_PATH at the CopperSpice install prefix)
find_package(CopperSpice REQUIRED)

add_subdirectory(GNodeGUI)

if(GNODEGUI_ENABLE_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
