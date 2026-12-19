# 最小生成树。只链接 pcg_core，不链接其他算法。
add_library(pcg_mst STATIC mst.cpp)
target_link_libraries(pcg_mst PUBLIC pcg_core)
