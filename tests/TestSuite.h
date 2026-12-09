#pragma once

#include <initializer_list>

#include "Types.h"

class TestSuite {
public:
    int runAll();

private:
    bool check(bool ok, const char* name);
    // 用一组输入/输出调用校验器，断言 ok 和稳定性观察是否符合预期
    bool expectVerify(const char* name, const Items& in, const Items& out, bool guaranteed,
                      bool wantOk, bool wantStableKnown, bool wantStable);
    // 按顺序生成记录，原编号从 0 开始
    static Items seq(std::initializer_list<int> keys);

    int failures_ = 0;
};
