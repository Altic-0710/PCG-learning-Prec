#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "pcg/bsp/bsp.hpp"
#include "pcg/core/random.hpp"
#include "pcg/core/rect.hpp"

#include <stdexcept>
#include <vector>

namespace {

bool rects_overlap(const pcg::Rect& a, const pcg::Rect& b) {
    const bool separated = a.x + a.width <= b.x || b.x + b.width <= a.x ||
                           a.y + a.height <= b.y || b.y + b.height <= a.y;
    return !separated;
}

bool rect_contains(const pcg::Rect& outer, const pcg::Rect& inner) {
    return inner.x >= outer.x && inner.y >= outer.y &&
           inner.x + inner.width <= outer.x + outer.width &&
           inner.y + inner.height <= outer.y + outer.height;
}

int covered_area(const std::vector<pcg::Rect>& leaves) {
    int area = 0;
    for (const pcg::Rect& leaf : leaves) {
        area += leaf.width * leaf.height;
    }
    return area;
}

pcg::bsp::BSPNode make_root(const pcg::Rect& area) {
    pcg::bsp::BSPNode root;
    root.area = area;
    root.depth = 0;
    return root;
}

}  // namespace

TEST_CASE("BSP 划分一块矩形区域") {
    pcg::bsp::BSPConfig config;
    pcg::Random rng(20261120);
    pcg::bsp::BSPNode root = make_root({0, 0, 60, 30});

    pcg::bsp::split_node(root, config, rng);

    std::vector<pcg::Rect> leaves;
    pcg::bsp::collect_leaves(root, leaves);

    REQUIRE(leaves.size() > 1);
    CHECK(covered_area(leaves) == root.area.width * root.area.height);

    for (std::size_t i = 0; i < leaves.size(); ++i) {
        CHECK(rect_contains(root.area, leaves[i]));
        CHECK(leaves[i].width >= config.min_leaf_width);
        CHECK(leaves[i].height >= config.min_leaf_height);
        for (std::size_t j = i + 1; j < leaves.size(); ++j) {
            CHECK_FALSE(rects_overlap(leaves[i], leaves[j]));
        }
    }
}

TEST_CASE("过宽的区域选择竖切") {
    pcg::bsp::BSPConfig config;
    pcg::Random rng(1);
    const pcg::Rect wide{0, 0, 60, 20};

    CHECK(pcg::bsp::choose_split_direction(wide, config, rng) ==
          pcg::bsp::SplitDirection::Vertical);
}

TEST_CASE("过高的区域选择横切") {
    pcg::bsp::BSPConfig config;
    pcg::Random rng(1);
    const pcg::Rect tall{0, 0, 20, 40};

    CHECK(pcg::bsp::choose_split_direction(tall, config, rng) ==
          pcg::bsp::SplitDirection::Horizontal);
}

TEST_CASE("无法再切的区域会报错") {
    pcg::bsp::BSPConfig config;
    pcg::Random rng(1);
    const pcg::Rect tiny{0, 0, 10, 8};

    CHECK_THROWS_AS(pcg::bsp::choose_split_direction(tiny, config, rng), std::runtime_error);
}

TEST_CASE("达到最大深度后停止划分") {
    pcg::bsp::BSPConfig config;
    config.max_depth = 0;
    pcg::Random rng(7);
    pcg::bsp::BSPNode root = make_root({0, 0, 60, 30});

    pcg::bsp::split_node(root, config, rng);

    CHECK(root.is_leaf());
    std::vector<pcg::Rect> leaves;
    pcg::bsp::collect_leaves(root, leaves);
    REQUIRE(leaves.size() == 1);
    CHECK(leaves[0].width == 60);
    CHECK(leaves[0].height == 30);
}

TEST_CASE("相同种子得到相同的叶子") {
    pcg::bsp::BSPConfig config;
    pcg::bsp::BSPNode first = make_root({0, 0, 60, 30});
    pcg::bsp::BSPNode second = make_root({0, 0, 60, 30});
    pcg::Random rng_a(20261120);
    pcg::Random rng_b(20261120);

    pcg::bsp::split_node(first, config, rng_a);
    pcg::bsp::split_node(second, config, rng_b);

    std::vector<pcg::Rect> leaves_a;
    std::vector<pcg::Rect> leaves_b;
    pcg::bsp::collect_leaves(first, leaves_a);
    pcg::bsp::collect_leaves(second, leaves_b);

    REQUIRE(leaves_a.size() == leaves_b.size());
    for (std::size_t i = 0; i < leaves_a.size(); ++i) {
        CHECK(leaves_a[i].x == leaves_b[i].x);
        CHECK(leaves_a[i].y == leaves_b[i].y);
        CHECK(leaves_a[i].width == leaves_b[i].width);
        CHECK(leaves_a[i].height == leaves_b[i].height);
    }
}

TEST_CASE("房间落在叶子区域内并留下边距") {
    pcg::bsp::BSPConfig bsp_config;
    pcg::bsp::RoomConfig room_config;
    pcg::Random rng(20261120);
    pcg::bsp::BSPNode root = make_root({0, 0, 60, 30});

    pcg::bsp::split_node(root, bsp_config, rng);

    std::vector<pcg::Rect> leaves;
    pcg::bsp::collect_leaves(root, leaves);
    const std::vector<pcg::bsp::Room> rooms =
        pcg::bsp::generate_rooms(leaves, room_config, rng);

    REQUIRE_FALSE(rooms.empty());
    CHECK(rooms.size() <= leaves.size());

    for (std::size_t i = 0; i < rooms.size(); ++i) {
        const pcg::bsp::Room& room = rooms[i];
        CHECK(room.id == static_cast<int>(i));
        CHECK(room.area.width >= room_config.min_room_width);
        CHECK(room.area.width <= room_config.max_room_width);
        CHECK(room.area.height >= room_config.min_room_height);
        CHECK(room.area.height <= room_config.max_room_height);

        bool inside_some_leaf = false;
        for (const pcg::Rect& leaf : leaves) {
            const pcg::Rect padded{leaf.x + room_config.margin, leaf.y + room_config.margin,
                                   leaf.width - room_config.margin * 2,
                                   leaf.height - room_config.margin * 2};
            if (rect_contains(padded, room.area)) {
                inside_some_leaf = true;
                break;
            }
        }
        CHECK(inside_some_leaf);
    }
}

TEST_CASE("太小的叶子不会生成房间") {
    pcg::bsp::RoomConfig room_config;
    pcg::Random rng(3);
    const std::vector<pcg::Rect> leaves{{0, 0, 6, 6}};

    const std::vector<pcg::bsp::Room> rooms =
        pcg::bsp::generate_rooms(leaves, room_config, rng);

    CHECK(rooms.empty());
}

TEST_CASE("房间中心落在矩形中点") {
    pcg::bsp::Room room;
    room.id = 0;
    room.area = {2, 4, 6, 8};

    const pcg::bsp::Point2D center = pcg::bsp::get_room_center(room);

    CHECK(center.x == doctest::Approx(5.0));
    CHECK(center.y == doctest::Approx(8.0));
}
