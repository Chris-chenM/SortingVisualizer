#pragma once

#include <initializer_list>

#include "Types.h"

// 测试用的接收者：统计动作数，可选择把每一步和累计值打印出来
class Probe : public IStepSink {
public:
    explicit Probe(bool print) : print_(print) {}
    void onStep(const Step& step, const Items& a, const Stats& stats) override;
    int steps() const { return steps_; }

private:
    static const char* actionName(Action action);

    bool print_{false};
    int steps_{0};
};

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
