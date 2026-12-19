#include "pcg/flood_fill/flood_fill.hpp"

namespace pcg::flood_fill {

// 空目标文件会让 MSVC 报 LNK4221。写出填充函数后可以删掉。
void keep_library_linked() {}

}  // namespace pcg::flood_fill
