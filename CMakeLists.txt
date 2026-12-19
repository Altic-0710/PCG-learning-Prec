cmake_minimum_required(VERSION 3.16)

project(PCG_Prec LANGUAGES CXX)

# 整个学习项目统一使用 C++17。子目录里的目标会继承这项设置。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

option(PCG_BUILD_TESTS "为每个算法构建 doctest 测试" ON)

# core 必须先于算法加入：五个算法库都只链接它，彼此不链接。
add_subdirectory(src/pcg/core)
add_subdirectory(src/pcg/bsp)
add_subdirectory(src/pcg/delaunay)
add_subdirectory(src/pcg/mst)
add_subdirectory(src/pcg/astar)
add_subdirectory(src/pcg/flood_fill)

if(PCG_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
