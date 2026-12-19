#pragma once

#include "pcg/core/vec2.hpp"

#include <vector>

namespace pcg {

// 无向边，两端是顶点在 Graph::vertices 里的下标。
struct Edge {
    int from = 0;
    int to = 0;
};

// Delaunay 负责写入边，MST 负责从这些边里挑选。
// 图放在 core 里，两个算法就不必互相包含。
struct Graph {
    std::vector<Vec2> vertices;
    std::vector<Edge> edges;
};

}  // namespace pcg
