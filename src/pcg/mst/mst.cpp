#include "pcg/mst/mst.hpp"

namespace pcg::mst {

// 空目标文件会让 MSVC 报 LNK4221。写出生树函数后可以删掉。
void keep_library_linked() {}

}  // namespace pcg::mst
