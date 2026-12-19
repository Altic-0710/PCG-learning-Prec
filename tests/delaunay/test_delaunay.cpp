#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "pcg/delaunay/delaunay.hpp"

#include <cmath>
#include <set>
#include <utility>
#include <vector>

namespace {

using pcg::delaunay::Point;
using pcg::delaunay::Triangle;

double orient(const Point& a, const Point& b, const Point& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool circumcircle_contains_strictly(const Point& a, const Point& b, const Point& c, const Point& p) {
    const double d = 2.0 * (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
    if (std::fabs(d) <= 1e-12) {
        return false;
    }

    const double a2 = a.x * a.x + a.y * a.y;
    const double b2 = b.x * b.x + b.y * b.y;
    const double c2 = c.x * c.x + c.y * c.y;
    const double ux = (a2 * (b.y - c.y) + b2 * (c.y - a.y) + c2 * (a.y - b.y)) / d;
    const double uy = (a2 * (c.x - b.x) + b2 * (a.x - c.x) + c2 * (b.x - a.x)) / d;
    const double radius2 = (a.x - ux) * (a.x - ux) + (a.y - uy) * (a.y - uy);
    const double dist2 = (p.x - ux) * (p.x - ux) + (p.y - uy) * (p.y - uy);
    const double margin = 1e-9 * std::max(1.0, radius2);
    return dist2 < radius2 - margin;
}

void check_indices_in_range(const std::vector<Point>& points, const std::vector<Triangle>& triangles) {
    const int count = static_cast<int>(points.size());
    for (const Triangle& triangle : triangles) {
        CHECK(triangle.a >= 0);
        CHECK(triangle.b >= 0);
        CHECK(triangle.c >= 0);
        CHECK(triangle.a < count);
        CHECK(triangle.b < count);
        CHECK(triangle.c < count);
        CHECK(triangle.a != triangle.b);
        CHECK(triangle.b != triangle.c);
        CHECK(triangle.c != triangle.a);
    }
}

void check_delaunay_property(const std::vector<Point>& points, const std::vector<Triangle>& triangles) {
    REQUIRE_FALSE(triangles.empty());
    check_indices_in_range(points, triangles);

    for (const Triangle& triangle : triangles) {
        const Point& a = points[static_cast<std::size_t>(triangle.a)];
        const Point& b = points[static_cast<std::size_t>(triangle.b)];
        const Point& c = points[static_cast<std::size_t>(triangle.c)];
        CHECK(std::fabs(orient(a, b, c)) > 1e-12);

        for (std::size_t i = 0; i < points.size(); ++i) {
            if (static_cast<int>(i) == triangle.a || static_cast<int>(i) == triangle.b ||
                static_cast<int>(i) == triangle.c) {
                continue;
            }
            CHECK_FALSE(circumcircle_contains_strictly(a, b, c, points[i]));
        }
    }
}

void check_every_point_is_vertex(const std::vector<Point>& points,
                                 const std::vector<Triangle>& triangles) {
    std::vector<char> used(points.size(), 0);
    for (const Triangle& triangle : triangles) {
        used[static_cast<std::size_t>(triangle.a)] = 1;
        used[static_cast<std::size_t>(triangle.b)] = 1;
        used[static_cast<std::size_t>(triangle.c)] = 1;
    }
    for (std::size_t i = 0; i < points.size(); ++i) {
        CHECK(used[i] == 1);
    }
}

std::set<std::pair<int, int>> edge_set(const std::vector<pcg::Edge>& edges) {
    std::set<std::pair<int, int>> result;
    for (const pcg::Edge& edge : edges) {
        result.insert({std::min(edge.from, edge.to), std::max(edge.from, edge.to)});
    }
    return result;
}

}  // namespace

TEST_CASE("少于三个点时返回空剖分") {
    CHECK(pcg::delaunay::triangulate({}).empty());
    CHECK(pcg::delaunay::triangulate({{0.0, 0.0}}).empty());
    CHECK(pcg::delaunay::triangulate({{0.0, 0.0}, {1.0, 0.0}}).empty());
}

TEST_CASE("三个点得到一个三角形") {
    const std::vector<Point> points{{0.0, 0.0}, {4.0, 0.0}, {1.0, 3.0}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);

    REQUIRE(triangles.size() == 1);
    check_delaunay_property(points, triangles);
    check_every_point_is_vertex(points, triangles);
}

TEST_CASE("正方形的两个三角形满足空圆性质") {
    const std::vector<Point> points{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);

    REQUIRE(triangles.size() == 2);
    check_delaunay_property(points, triangles);
    check_every_point_is_vertex(points, triangles);
}

TEST_CASE("正方形加中心点满足空圆性质") {
    const std::vector<Point> points{{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}, {2.0, 2.0}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);

    REQUIRE(triangles.size() == 4);
    check_delaunay_property(points, triangles);
    check_every_point_is_vertex(points, triangles);
}

TEST_CASE("房间中心样式的半格点也能剖分") {
    const std::vector<Point> points{{5.5, 8.5}, {18.0, 7.0}, {12.5, 16.5}, {24.5, 14.0}, {8.0, 20.5}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);

    check_delaunay_property(points, triangles);
    check_every_point_is_vertex(points, triangles);
}

TEST_CASE("重复点不会崩溃") {
    const std::vector<Point> points{{0.0, 0.0}, {3.0, 0.0}, {0.0, 0.0}, {1.0, 2.0}, {3.0, 0.0}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);

    REQUIRE(triangles.size() == 1);
    check_indices_in_range(points, triangles);
    check_delaunay_property(points, triangles);
}

TEST_CASE("共线点返回空剖分") {
    const std::vector<Point> points{{0.0, 0.0}, {1.0, 1.0}, {2.0, 2.0}, {3.0, 3.0}};
    CHECK(pcg::delaunay::triangulate(points).empty());
}

TEST_CASE("部分共线的点仍然包含全部顶点") {
    const std::vector<Point> points{{0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0}, {1.0, 2.0}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);

    check_delaunay_property(points, triangles);
    check_every_point_is_vertex(points, triangles);
}

TEST_CASE("收集到的边没有重复") {
    const std::vector<Point> points{{0.0, 0.0}, {4.0, 0.0}, {4.0, 4.0}, {0.0, 4.0}, {2.0, 2.0}};
    const std::vector<Triangle> triangles = pcg::delaunay::triangulate(points);
    const std::vector<pcg::Edge> edges = pcg::delaunay::collect_edges(triangles);

    CHECK(edges.size() == edge_set(edges).size());
    CHECK(edges.size() == 8);
}
