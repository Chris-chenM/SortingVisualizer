#pragma once

#include "Types.h"

// 排序算法通过 Ops 操作记录，同一套算法可以用于动画演示和性能测试。
class Ops {
public:
    // 每轮清零统计。detailed 控制计数，receiver 决定是否发送动画帧。
    void reset(bool detailed, IStepSink* receiver, Algo requested);

    const Stats& totals() const { return stats_; }  // 读取本轮累计统计

    void loop();  // 每进入一次循环体就调用一次

    // 比较主数组元素时传下标，比较暂存值或快排基准时传 Ref。
    int cmp(const Items& a, int i, int j, int line) {
        return cmp(a, Ref::at(a, i), Ref::at(a, j), line);
    }
    int cmp(const Items& a, Ref x, Ref y, int line);

    void swapAt(Items& a, int i, int j, int line);  // 交换两条完整记录

    // put 可写主数组或辅助数组，write 专门写回主数组。
    void put(Items& a, Items& target, Area area, int i, Item value, int line);
    void write(Items& a, int i, Item value, int line) {
        put(a, a, Area::Main, i, value, line);
    }

    void mark(const Items& a, Action kind, int line);  // 标记局部有序或元素就位

    // 配对记录函数调用和递归深度。
    void enter(bool recursive);
    void leave(bool recursive);

    // 配对登记和扣除辅助存储占用的字节数。
    void acquire(Count bytes);
    void release(Count bytes);

private:
    // 把操作类型、源码行号和操作对象打包成一帧。
    void notify(const Items& a, Action action, int line, const Ref& left, const Ref& right);

    Stats stats_{};
    bool count_{false};
    IStepSink* sink_{nullptr};
    Algo active_{Algo::Bubble};
};

// Scope 用对象的生命周期配对统计，即使中途取消排序，析构时也会扣回深度或空间。
class Scope {
public:
    enum class Kind { Function, Buffer };

    Scope(Ops& ops, bool recursive);  // 跟踪函数调用
    Scope(Ops& ops, Count bytes);  // 跟踪辅助空间

    // 禁止复制，避免同一次登记在析构时被扣除两次。
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    ~Scope() noexcept;

private:
    Ops& ops_;
    Kind kind_{Kind::Function};
    bool recursive_{false};
    Count bytes_{0};
};
