cmake_minimum_required(VERSION 3.16)
project(neurotech LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(neurotech ${SOURCES})

target_include_directories(neurotech PRIVATE include)








