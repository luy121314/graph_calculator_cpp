cmake_minimum_required(VERSION 3.16)
project(calc_graph_raylib CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Raylib instalada no sistema
find_package(raylib REQUIRED)

# Executável (por enquanto só main.cpp tem código real)
add_executable(${PROJECT_NAME} scr/main.cpp)

# Permite usar #include "calc/algo.hpp" etc. a partir de scr/
target_include_directories(${PROJECT_NAME} PRIVATE scr)

target_link_libraries(${PROJECT_NAME} PRIVATE raylib)