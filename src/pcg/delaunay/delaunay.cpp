#include "pcg/delaunay/delaunay.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pcg::delaunay {
namespace {

constexpr double k_eps = 1e-12;

struct WorkingTriangle {
    int a = 0;
    int b = 0;
    int c = 0;
};

bool same_point(const Point& lhs, const Point& rhs) {
    return std::fabs(lhs.x - rhs.x) <= k_eps && std::fabs(lhs.y - rhs.y) <= k_eps;
}

// 叉积：(b - a) × (c - a)。大于 0 表示 a->b->c 逆时针。
double orient(const Point& a, const Point& b, const Point& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

double triangle_area2(const Point& a, const Point& b, const Point& c) {
    return std::fabs(orient(a, b, c));
}

WorkingTriangle make_ccw(const std::vector<Point>& points, int a, int b, int c) {
    if (orient(points[static_cast<std::size_t>(a)], points[static_cast<std::size_t>(b)],
               points[static_cast<std::size_t>(c)]) < 0.0) {
        std::swap(b, c);
    }
    return WorkingTriangle{a, b, c};
}

// a、b、c 为逆时针时，返回值大于 0 表示 p 在外接圆内部。
double in_circle(const Point& a, const Point& b, const Point& c, const Point& p) {
    const double adx = a.x - p.x;
    const double ady = a.y - p.y;
    const double bdx = b.x - p.x;
    const double bdy = b.y - p.y;
    const double cdx = c.x - p.x;
    const double cdy = c.y - p.y;

    const double abdet = adx * bdy - bdx * ady;
    const double bcdet = bdx * cdy - cdx * bdy;
    const double cadet = cdx * ady - adx * cdy;
    const double alift = adx * adx + ady * ady;
    const double blift = bdx * bdx + bdy * bdy;
    const double clift = cdx * cdx + cdy * cdy;

    return alift * bcdet + blift * cadet + clift * abdet;
}

bool point_in_triangle(const Point& a, const Point& b, const Point& c, const Point& p) {
    const double o1 = orient(a, b, p);
    const double o2 = orient(b, c, p);
    const double o3 = orient(c, a, p);
    const bool has_neg = (o1 < -k_eps) || (o2 < -k_eps) || (o3 < -k_eps);
    const bool has_pos = (o1 > k_eps) || (o2 > k_eps) || (o3 > k_eps);
    return !(has_neg && has_pos);
}

bool all_collinear(const std::vector<Point>& points) {
    if (points.size() < 3) {
        return true;
    }

    std::size_t j = 1;
    while (j < points.size() && same_point(points[0], points[j])) {
        ++j;
    }
    if (j == points.size()) {
        return true;
    }

    for (std::size_t i = j + 1; i < points.size(); ++i) {
        if (std::fabs(orient(points[0], points[j], points[i])) > k_eps) {
            return false;
        }
    }
    return true;
}

long long edge_key(int a, int b) {
    const int lo = std::min(a, b);
    const int hi = std::max(a, b);
    return (static_cast<long long>(lo) << 32) | static_cast<unsigned int>(hi);
}

void add_super_triangle(std::vector<Point>& points) {
    double min_x = points[0].x;
    double min_y = points[0].y;
    double max_x = points[0].x;
    double max_y = points[0].y;
    for (const Point& point : points) {
        min_x = std::min(min_x, point.x);
        min_y = std::min(min_y, point.y);
        max_x = std::max(max_x, point.x);
        max_y = std::max(max_y, point.y);
    }

    const double dx = max_x - min_x;
    const double dy = max_y - min_y;
    const double delta = std::max(std::max(dx, dy), 1.0);
    const double mid_x = (min_x + max_x) * 0.5;
    const double mid_y = (min_y + max_y) * 0.5;

    // 超级三角形必须严格包住全部输入点，剖分结束后再删掉。
    points.push_back(Point{mid_x - 20.0 * delta, mid_y - delta});
    points.push_back(Point{mid_x, mid_y + 20.0 * delta});
    points.push_back(Point{mid_x + 20.0 * delta, mid_y - delta});
}

}  // namespace

std::vector<Triangle> triangulate(const std::vector<Point>& points) {
    std::vector<Triangle> result;
    if (points.size() < 3) {
        return result;
    }

    // 重复点会让外接圆判断失去意义，只保留第一次出现的点。
    std::vector<Point> unique_points;
    std::vector<int> original_index;
    unique_points.reserve(points.size());
    original_index.reserve(points.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        bool duplicate = false;
        for (const Point& kept : unique_points) {
            if (same_point(points[i], kept)) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            unique_points.push_back(points[i]);
            original_index.push_back(static_cast<int>(i));
        }
    }

    if (unique_points.size() < 3 || all_collinear(unique_points)) {
        return result;
    }

    const int unique_count = static_cast<int>(unique_points.size());
    std::vector<Point> working = unique_points;
    add_super_triangle(working);

    const int super_a = unique_count;
    const int super_b = unique_count + 1;
    const int super_c = unique_count + 2;

    std::vector<WorkingTriangle> triangles;
    triangles.push_back(make_ccw(working, super_a, super_b, super_c));

    for (int point_index = 0; point_index < unique_count; ++point_index) {
        const Point& point = working[static_cast<std::size_t>(point_index)];

        std::vector<char> is_bad(triangles.size(), 0);
        int bad_count = 0;
        for (std::size_t t = 0; t < triangles.size(); ++t) {
            const WorkingTriangle& triangle = triangles[t];
            const Point& a = working[static_cast<std::size_t>(triangle.a)];
            const Point& b = working[static_cast<std::size_t>(triangle.b)];
            const Point& c = working[static_cast<std::size_t>(triangle.c)];
            if (in_circle(a, b, c, point) > k_eps) {
                is_bad[t] = 1;
                ++bad_count;
            }
        }

        // 数值误差偶尔会漏掉外接圆。这时改用“点落在三角形内”作为补救。
        if (bad_count == 0) {
            for (std::size_t t = 0; t < triangles.size(); ++t) {
                const WorkingTriangle& triangle = triangles[t];
                const Point& a = working[static_cast<std::size_t>(triangle.a)];
                const Point& b = working[static_cast<std::size_t>(triangle.b)];
                const Point& c = working[static_cast<std::size_t>(triangle.c)];
                if (point_in_triangle(a, b, c, point)) {
                    is_bad[t] = 1;
                    ++bad_count;
                }
            }
        }

        if (bad_count == 0) {
            continue;
        }

        std::unordered_map<long long, int> edge_uses;
        std::vector<std::pair<int, int>> directed_edges;
        for (std::size_t t = 0; t < triangles.size(); ++t) {
            if (!is_bad[t]) {
                continue;
            }
            const WorkingTriangle& triangle = triangles[t];
            const int verts[3] = {triangle.a, triangle.b, triangle.c};
            for (int e = 0; e < 3; ++e) {
                const int from = verts[e];
                const int to = verts[(e + 1) % 3];
                directed_edges.push_back({from, to});
                edge_uses[edge_key(from, to)] += 1;
            }
        }

        std::vector<WorkingTriangle> kept;
        kept.reserve(triangles.size() - static_cast<std::size_t>(bad_count) + directed_edges.size());
        for (std::size_t t = 0; t < triangles.size(); ++t) {
            if (!is_bad[t]) {
                kept.push_back(triangles[t]);
            }
        }

        // 只出现一次的边是空腔边界，把它们和新点连成新三角形。
        for (const std::pair<int, int>& edge : directed_edges) {
            if (edge_uses[edge_key(edge.first, edge.second)] != 1) {
                continue;
            }
            WorkingTriangle created = make_ccw(working, edge.first, edge.second, point_index);
            if (triangle_area2(working[static_cast<std::size_t>(created.a)],
                               working[static_cast<std::size_t>(created.b)],
                               working[static_cast<std::size_t>(created.c)]) <= k_eps) {
                continue;
            }
            kept.push_back(created);
        }

        triangles.swap(kept);
    }

    for (const WorkingTriangle& triangle : triangles) {
        if (triangle.a >= unique_count || triangle.b >= unique_count || triangle.c >= unique_count) {
            continue;
        }
        if (triangle_area2(unique_points[static_cast<std::size_t>(triangle.a)],
                           unique_points[static_cast<std::size_t>(triangle.b)],
                           unique_points[static_cast<std::size_t>(triangle.c)]) <= k_eps) {
            continue;
        }
        result.push_back(Triangle{original_index[static_cast<std::size_t>(triangle.a)],
                                  original_index[static_cast<std::size_t>(triangle.b)],
                                  original_index[static_cast<std::size_t>(triangle.c)]});
    }

    return result;
}

std::vector<Edge> collect_edges(const std::vector<Triangle>& triangles) {
    std::unordered_map<long long, Edge> unique;
    unique.reserve(triangles.size() * 3);
    for (const Triangle& triangle : triangles) {
        const int verts[3] = {triangle.a, triangle.b, triangle.c};
        for (int e = 0; e < 3; ++e) {
            const int from = verts[e];
            const int to = verts[(e + 1) % 3];
            const int lo = std::min(from, to);
            const int hi = std::max(from, to);
            unique.emplace(edge_key(lo, hi), Edge{lo, hi});
        }
    }

    std::vector<Edge> edges;
    edges.reserve(unique.size());
    for (const auto& item : unique) {
        edges.push_back(item.second);
    }
    return edges;
}

}  // namespace pcg::delaunay
