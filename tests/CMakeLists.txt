include(FetchContent)

# 配置工程时拉取 doctest，不需要单独安装。
FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

# doctest 2.4.11 会前向声明 std::tuple。VS 2026 把这当成非法特化并警告 C5285。
# 让测试改用标准库头文件。放在拉取之后，这样只作用于下面这五个测试程序。
add_compile_definitions(DOCTEST_CONFIG_USE_STD_HEADERS)

# 每个测试程序只链接自己的算法库。

add_executable(test_bsp bsp/test_bsp.cpp)
target_link_libraries(test_bsp PRIVATE pcg_bsp doctest::doctest)
add_test(NAME bsp COMMAND test_bsp)

add_executable(test_delaunay delaunay/test_delaunay.cpp)
target_link_libraries(test_delaunay PRIVATE pcg_delaunay doctest::doctest)
add_test(NAME delaunay COMMAND test_delaunay)

add_executable(test_mst mst/test_mst.cpp)
target_link_libraries(test_mst PRIVATE pcg_mst doctest::doctest)
add_test(NAME mst COMMAND test_mst)

add_executable(test_astar astar/test_astar.cpp)
target_link_libraries(test_astar PRIVATE pcg_astar doctest::doctest)
add_test(NAME astar COMMAND test_astar)

add_executable(test_flood_fill flood_fill/test_flood_fill.cpp)
target_link_libraries(test_flood_fill PRIVATE pcg_flood_fill doctest::doctest)
add_test(NAME flood_fill COMMAND test_flood_fill)
