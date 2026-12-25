cmake_minimum_required(VERSION 3.16)
project(lidar CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra)
endif()

add_library(core src/core/scan.cpp src/core/walls.cpp)

add_executable(lidar src/main.cpp)
target_link_libraries(lidar core)

enable_testing()
add_executable(test_core tests/test_core.cpp)
target_link_libraries(test_core core)
target_compile_definitions(test_core PRIVATE EXAMPLES="${CMAKE_SOURCE_DIR}/examples")
add_test(NAME core COMMAND test_core)
