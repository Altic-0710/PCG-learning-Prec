#pragma once

// 空间二叉划分（Binary Space Partitioning）。
// 把一块矩形递归切成更小的区域，并在叶子区域里放房间。

#include "pcg/core/random.hpp"
#include "pcg/core/rect.hpp"

#include <memory>
#include <vector>

namespace pcg::bsp {

// BSP 树上的一个节点。叶子没有左右孩子。
struct BSPNode {
    Rect area;
    int depth = 0;
    std::unique_ptr<BSPNode> left;
    std::unique_ptr<BSPNode> right;

    bool is_leaf() const { return left == nullptr && right == nullptr; }
};

struct BSPConfig {
    // 最小区域宽度
    int min_leaf_width = 12;

    // 最小区域高度
    int min_leaf_height = 10;

    // 最大分割深度
    int max_depth = 4;

    // 长宽比阈值
    double aspect_ratio_threshold = 1.25;
};

enum class SplitDirection { Vertical, Horizontal };

struct Room {
    int id = 0;
    Rect area;
};

struct RoomConfig {
    int min_room_width = 6;
    int max_room_width = 20;

    int min_room_height = 6;
    int max_room_height = 15;

    // 房间与 BSP 区域边界之间的最小间距
    int margin = 1;
};

// 房间中心用浮点坐标，宽或高为奇数时会落在半格上。
struct Point2D {
    double x = 0.0;
    double y = 0.0;
};

SplitDirection choose_split_direction(const Rect& area, const BSPConfig& config, Random& rng);

void split_node(BSPNode& node, const BSPConfig& config, Random& rng);

void collect_leaves(const BSPNode& node, std::vector<Rect>& leaves);

std::vector<Room> generate_rooms(const std::vector<Rect>& leaves, const RoomConfig& config,
                                 Random& rng);

Point2D get_room_center(const Room& room);

}  // namespace pcg::bsp
