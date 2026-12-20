cmake_minimum_required(VERSION 3.16)
project(rock-3a-samples LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(RGA REQUIRED IMPORTED_TARGET librga)
enable_testing()

function(add_rga_sample target)
    add_executable(${target} main.cpp)
    target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}/common")
    target_link_libraries(${target} PRIVATE PkgConfig::RGA)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES TIMEOUT 30)
endfunction()

add_subdirectory(rga/resize)
add_subdirectory(rga/color-convert)
add_subdirectory(rga/rotate)
add_subdirectory(mpp/h264-roundtrip)
add_subdirectory(rknn/mobilenet)
