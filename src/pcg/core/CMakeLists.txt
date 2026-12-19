# 头文件库。这里只有点、矩形、格子、图和随机数，没有生成算法。
add_library(pcg_core INTERFACE)

target_include_directories(pcg_core INTERFACE
    ${PROJECT_SOURCE_DIR}/src
)
