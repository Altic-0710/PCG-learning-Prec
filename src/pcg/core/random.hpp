#pragma once

#include <random>

namespace pcg {

// 可复现的随机数。构造时传入的种子相同，后面得到的序列就相同。
class Random {
public:
    explicit Random(unsigned seed) : engine_(seed) {}

    // 闭区间 [lo, hi]。调用方保证 lo <= hi。
    int range(int lo, int hi) {
        return std::uniform_int_distribution<int>(lo, hi)(engine_);
    }

private:
    std::mt19937 engine_;
};

}  // namespace pcg
