# 洪水填充。只链接 pcg_core，不链接其他算法。
add_library(pcg_flood_fill STATIC flood_fill.cpp)
target_link_libraries(pcg_flood_fill PUBLIC pcg_core)
