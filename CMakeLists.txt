cmake_minimum_required(VERSION 3.20)
project(dsal CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(MINGW)
  add_link_options(-static)
endif()

add_library(algorithms STATIC src/registry.cpp)
if(NOT MSVC)
  target_compile_options(algorithms PUBLIC -Wall -Wextra)
endif()

add_executable(dsal src/main.cpp)
target_link_libraries(dsal PRIVATE algorithms)

add_executable(dsal_tests tests/test_dsal.cpp)
target_link_libraries(dsal_tests PRIVATE algorithms)

enable_testing()
add_test(NAME dsal_tests COMMAND dsal_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
