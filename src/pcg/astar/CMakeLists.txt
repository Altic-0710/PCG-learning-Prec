# A* 寻路。只链接 pcg_core，不链接其他算法。
add_library(pcg_astar STATIC astar.cpp)
target_link_libraries(pcg_astar PUBLIC pcg_core)
