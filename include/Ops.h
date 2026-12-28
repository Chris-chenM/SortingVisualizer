#pragma once

#include "Types.h"

// 封装所有统计、计数、通知的操作
class Ops {
public:
    // 每轮开始调用：清零统计、设定是否计数、接收者和当前算法
    // 每次排序之前初始化运行状态
    void reset(bool detailed, IStepSink* receiver, Algo requested);

    // 返回引用而不是副本，避免每轮复制整个 Stats
    const Stats& totals() const { return stats_; }
    // 当前是否在计数（纯计时轮为 false）
    bool detailed() const { return count_; }
    // 有没有接收者：空表示无动画、纯计时
    bool observing() const { return sink_ != nullptr; }
    // 记录当前作用区间，通知时会带上 [lo, hi)
    void setRange(int lo, int hi) { lo_ = lo; hi_ = hi; }

    // 循环体入口：每进入一次循环体调用一次
    void loop();

    // 比较只看键，返回 -1 / 0 / +1；相等也算一次比较
    int cmp(const Items& a, Ref x, Ref y, int line);

    // 交换两个不同下标：记 1 次交换、2 次主写入；自交换直接跳过
    void swapAt(Items& a, int i, int j, int line);

    // 写一格：按区域记主写入或临时写入
    void put(Items& a, Items& target, Area area, int i, Item value, int line);
    // 同上，但动作类型由调用方指定（例如归并写回用 Temp）
    void put(Items& a, Items& target, Area area, int i, Item value, int line, Action action);

    // 只标阶段变化（局部有序、已就位等），不改记录也不计数
    void mark(const Items& a, Action kind, int lo, int hi, int line);

    // 函数进入 / 退出：调用数、递归深度
    void enter(bool recursive);
    void leave(bool recursive);

    // 辅助缓冲存活字节与峰值
    void acquire(Count bytes);
    void release(Count bytes);

private:
    // 只有接收者存在时才构造 Step，保证纯计时路径零开销
    void notify(const Items& a, Action action, int line, const Ref& left, const Ref& right);

    Stats stats_{};             // 全部统计，{} 表示清零
    bool count_{false};         // 详细轮才计数，纯计时轮关闭
    IStepSink* sink_{nullptr};  // 接收者，可空；空 = 不产生任何动画开销
    Algo active_{Algo::Bubble}; // 当前算法编号，写进每个 Step
    int lo_{-1};                // 当前区间起点，-1 表示没有区间
    int hi_{-1};                // 当前区间终点（不含）
};

// RAII 守卫：构造时进入，析构时退出，中途 return 或抛异常也能归零
class Scope {
public:
    // 区分“函数作用域”和“缓冲作用域”，避免两个构造函数的 bool/Count 重载歧义
    enum class Kind { Function, Buffer };

    Scope(Ops& ops, bool recursive); // 函数型：构造时 enter
    Scope(Ops& ops, Count bytes);    // 缓冲型：构造时 acquire

    Scope(const Scope&) = delete;            // 禁止复制，否则会重复 enter / release
    Scope& operator=(const Scope&) = delete; // 禁止赋值，同上

    ~Scope() noexcept; // 析构负责配对退出，不抛异常

private:
    Ops& ops_;                  // 引用，不拥有 Ops
    Kind kind_{Kind::Function}; // 决定析构走哪条路
    bool recursive_{false};     // 只有函数型用得到
    Count bytes_{0};            // 只有缓冲型用得到
};
