#include "pcg/astar/astar.hpp"

namespace pcg::astar {

// 空目标文件会让 MSVC 报 LNK4221。写出寻路函数后可以删掉。
void keep_library_linked() {}

}  // namespace pcg::astar
