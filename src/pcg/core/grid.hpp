#pragma once

#include <vector>

namespace pcg {

// 行主序的二维格子。预定下标是 cells[y * width + x]。
// A* 和 Flood Fill 以后读写同一份格子；Grid 自己不做搜索，也不做填充。
template <typename T>
struct Grid {
    int width = 0;
    int height = 0;
    std::vector<T> cells;
};

}  // namespace pcg
