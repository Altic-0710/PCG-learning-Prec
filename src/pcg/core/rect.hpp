#pragma once

namespace pcg {

// 轴对齐矩形：左上角 (x, y)，向右宽 width，向下高 height。
// BSP 的分区和房间都用这个类型，避免每个算法各自定义一套矩形。
struct Rect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

}  // namespace pcg
