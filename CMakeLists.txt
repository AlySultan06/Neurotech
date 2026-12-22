cmake_minimum_required(VERSION 3.16)
project(neurotech LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

file(GLOB_RECURSE SOURCES src/*.cpp gui/*.cpp gui/*.h)
add_executable(neurotech WIN32 ${SOURCES} resources/resources.qrc)
target_include_directories(neurotech PRIVATE include gui)
target_link_libraries(neurotech PRIVATE Qt6::Widgets)
