# 德劳内三角剖分。只链接 pcg_core，不链接其他算法。
add_library(pcg_delaunay STATIC delaunay.cpp)
target_link_libraries(pcg_delaunay PUBLIC pcg_core)
