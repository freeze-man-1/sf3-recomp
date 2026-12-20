# sf3_leafgen, built on its own for the build machine when the game is cross-compiled
# (cmake/sf3_leaf.cmake). A native build compiles the same files as part of the project.
cmake_minimum_required(VERSION 3.25)
project(sf3_leafgen LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(sf3_leafgen leafgen.cpp main.cpp)
