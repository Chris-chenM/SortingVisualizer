#pragma once

#include "Types.h"

// 所有统计的唯一入口：算法只调这里的方法，不自己改计数。
class Ops {
public:
    // 每轮开始调用：清零统计、设定是否计数、接收者和当前算法
    void reset(bool detailed, IStepSink* receiver, Algo requested);

    const Stats& totals() const { return stats_; }
    bool detailed() const { return count_; }
    bool observing() const { return sink_ != nullptr; }
    void setRange(int lo, int hi) { lo_ = lo; hi_ = hi; }

    void loop();

    // 比较只看键，返回 -1 / 0 / +1；相等也算一次比较
    int cmp(const Items& a, Ref x, Ref y, int line);

    // 交换两个不同下标：记 1 次交换、2 次主写入；自交换直接跳过
    void swapAt(Items& a, int i, int j, int line);

    // 写一格：按区域记主写入或临时写入
    void put(Items& a, Items& target, Area area, int i, Item value, int line);
    void put(Items& a, Items& target, Area area, int i, Item value, int line, Action action);

    // 函数进入 / 退出：调用数、递归深度
    void enter(bool recursive);
    void leave(bool recursive);

    // 辅助缓冲存活字节与峰值
    void acquire(Count bytes);
    void release(Count bytes);

private:
    // 只有接收者存在时才构造 Step，保证纯计时路径零开销
    void notify(const Items& a, Action action, int line, const Ref& left, const Ref& right);

    Stats stats_{};
    bool count_{false};
    IStepSink* sink_{nullptr};
    Algo active_{Algo::Bubble};
    int lo_{-1};
    int hi_{-1};
};

// RAII 守卫：构造时进入，析构时退出，中途 return 或抛异常也能归零
class Scope {
public:
    enum class Kind { Function, Buffer };

    Scope(Ops& ops, bool recursive);
    Scope(Ops& ops, Count bytes);
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    ~Scope() noexcept;

private:
    Ops& ops_;
    Kind kind_{Kind::Function};
    bool recursive_{false};
    Count bytes_{0};
};
