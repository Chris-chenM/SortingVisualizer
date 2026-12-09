#pragma once

#include "Types.h"

class Verifier {
public:
    // 检查记录完整性、非降序和同键顺序；guaranteed 表示算法是否承诺稳定
    Check verify(const Items& original, const Items& output, bool guaranteed) const;
};
