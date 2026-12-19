#pragma once

// 德劳内三角剖分（Delaunay triangulation）。
// 用一组点（例如房间中心）生成三角形。任意三角形的外接圆内部都不包含其他输入点。
// 算法是 Bowyer-Watson：先放一个包住全部点的超级三角形，再逐个插入，最后删掉超级三角形。

#include "pcg/core/graph.hpp"

#include <vector>

namespace pcg::delaunay {

// 二维浮点坐标。房间中心在宽或高为奇数时会落在半格上，所以不用整数 Vec2。
struct Point {
    double x = 0.0;
    double y = 0.0;
};

// 三角形的三个顶点，下标指向传入 triangulate 的点数组。顶点按逆时针存放。
struct Triangle {
    int a = 0;
    int b = 0;
    int c = 0;
};

// 对 points 做 Delaunay 三角剖分。
// 少于 3 个点、去掉重复点后仍不足 3 个、或全部共线时，返回空列表，不抛异常。
// 重复点只保留第一次出现的那个下标。
std::vector<Triangle> triangulate(const std::vector<Point>& points);

// 从三角形收集无向边。同一条边只出现一次，方便后面的 MST 挑选。
std::vector<Edge> collect_edges(const std::vector<Triangle>& triangles);

}  // namespace pcg::delaunay
