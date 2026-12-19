#include "pcg/bsp/bsp.hpp"

#include <algorithm>
#include <stdexcept>

namespace pcg::bsp {

SplitDirection choose_split_direction(const Rect& area, const BSPConfig& config, Random& rng) {
    const bool can_horizontal = area.height >= config.min_leaf_height * 2;
    const bool can_vertical = area.width >= config.min_leaf_width * 2;

    // 无法再横切或竖切
    if (!can_horizontal && !can_vertical) {
        throw std::runtime_error("Cannot split this area!");
    }

    // 可以横切
    if (can_horizontal && !can_vertical) {
        return SplitDirection::Horizontal;
    }

    // 可以竖切
    if (!can_horizontal && can_vertical) {
        return SplitDirection::Vertical;
    }

    // 如果既可以横切也可以竖切，那么就通过长宽比来判断怎么切
    const double ratio = static_cast<double>(area.width) / area.height;

    // 过宽，应该竖切
    if (ratio > config.aspect_ratio_threshold) {
        return SplitDirection::Vertical;
    }

    // 过高，应该横着切
    if (ratio < 1.0 / config.aspect_ratio_threshold) {
        return SplitDirection::Horizontal;
    }

    // 如果长宽接近，就通过随机来决定
    if (rng.range(0, 1) == 0) {
        return SplitDirection::Vertical;
    }
    return SplitDirection::Horizontal;
}

void split_node(BSPNode& node, const BSPConfig& config, Random& rng) {
    // 终止判断，超过最大深度以及无法再进行分割都停止
    if (node.depth >= config.max_depth) {
        return;
    }
    const bool can_vertical = node.area.width >= config.min_leaf_width * 2;
    const bool can_horizontal = node.area.height >= config.min_leaf_height * 2;
    if (!can_horizontal && !can_vertical) {
        return;
    }

    // 进行切割
    Rect first_area;
    Rect second_area;
    const SplitDirection direction = choose_split_direction(node.area, config, rng);
    if (direction == SplitDirection::Vertical) {
        const int split_position =
            rng.range(config.min_leaf_width, node.area.width - config.min_leaf_width);

        first_area = {node.area.x, node.area.y, split_position, node.area.height};
        second_area = {node.area.x + split_position, node.area.y,
                       node.area.width - split_position, node.area.height};
    } else {
        const int split_position =
            rng.range(config.min_leaf_height, node.area.height - config.min_leaf_height);

        first_area = {node.area.x, node.area.y, node.area.width, split_position};
        second_area = {node.area.x, node.area.y + split_position, node.area.width,
                       node.area.height - split_position};
    }

    // 切割完后分出左右节点
    node.left = std::make_unique<BSPNode>();
    node.right = std::make_unique<BSPNode>();

    node.left->area = first_area;
    node.right->area = second_area;
    node.left->depth = node.depth + 1;
    node.right->depth = node.depth + 1;

    // 递归调用切分函数，直到不能再切
    split_node(*node.left, config, rng);
    split_node(*node.right, config, rng);
}

void collect_leaves(const BSPNode& node, std::vector<Rect>& leaves) {
    if (node.is_leaf()) {
        leaves.push_back(node.area);
        return;
    }
    if (node.left != nullptr) {
        collect_leaves(*node.left, leaves);
    }
    if (node.right != nullptr) {
        collect_leaves(*node.right, leaves);
    }
}

std::vector<Room> generate_rooms(const std::vector<Rect>& leaves, const RoomConfig& config,
                                 Random& rng) {
    std::vector<Room> rooms;
    for (const Rect& leaf : leaves) {
        // 计算叶子区域内允许的最大房间尺寸
        const int max_room_width = std::min(config.max_room_width, leaf.width - config.margin * 2);
        const int max_room_height =
            std::min(config.max_room_height, leaf.height - config.margin * 2);

        if (max_room_height < config.min_room_height || max_room_width < config.min_room_width) {
            continue;  // 若最大尺寸都小于规定的最小房间尺寸，那么跳过该叶子节点
        }

        const int room_width = rng.range(config.min_room_width, max_room_width);
        const int room_height = rng.range(config.min_room_height, max_room_height);

        const int room_x =
            rng.range(leaf.x + config.margin, leaf.x + leaf.width - config.margin - room_width);
        const int room_y =
            rng.range(leaf.y + config.margin, leaf.y + leaf.height - config.margin - room_height);

        Room room;
        room.id = static_cast<int>(rooms.size());
        room.area = {room_x, room_y, room_width, room_height};
        rooms.push_back(room);
    }
    return rooms;
}

Point2D get_room_center(const Room& room) {
    Point2D center;
    center.x = room.area.x + room.area.width / 2.0;
    center.y = room.area.y + room.area.height / 2.0;
    return center;
}

}  // namespace pcg::bsp
