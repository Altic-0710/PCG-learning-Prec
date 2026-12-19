# 空间二叉划分。只链接 pcg_core，不链接其他算法。
add_library(pcg_bsp STATIC bsp.cpp)
target_link_libraries(pcg_bsp PUBLIC pcg_core)
