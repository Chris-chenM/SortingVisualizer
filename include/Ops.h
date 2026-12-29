#pragma once  // 同一编译单元只包含本头文件一次

#include "Types.h"  // 引入各模块共用的记录和配置类型

// 封装所有统计、计数、通知的操作
class Ops {  // 排序算法通过该类统一操作记录
public:  // 以下接口可由类外调用
    // 每轮开始调用：清零统计、设定是否计数、接收者和当前算法
    // 每次排序之前初始化运行状态
    void reset(bool detailed, IStepSink* receiver, Algo requested);  // 初始化计数开关、接收者和算法编号

    // 返回引用而不是副本，避免每轮复制整个 Stats
    const Stats& totals() const { return stats_; }  // 以只读引用提供当前累计值
    // 当前是否在计数（纯计时轮为 false）
    bool detailed() const { return count_; }  // 查询是否启用详细统计
    // 接收者为空时关闭动画，计数由 count_ 独立控制
    bool observing() const { return sink_ != nullptr; }  // 判断是否需要发送帧
    // 记录当前作用区间，通知时会带上 [lo, hi)
    void setRange(int lo, int hi) { lo_ = lo; hi_ = hi; }  // 保存区间，下一次通知时使用

    // 循环体入口：每进入一次循环体调用一次
    void loop();  // 登记循环体执行一次

    // 比较只看键，返回 -1 / 0 / +1；相等也算一次比较
    // 常用形式：传两个下标。暂存键和快排基准不在数组中，才需要传 Ref。
    int cmp(const Items& a, int i, int j, int line) {  // 重载一接受两个主数组下标
        return cmp(a, Ref::at(a, i), Ref::at(a, j), line);  // 把下标包装成记录描述，转给另一个重载
    }  // 结束cmp 函数
    int cmp(const Items& a, Ref x, Ref y, int line);  // 重载二也能比较暂存记录和基准

    // 交换两个不同下标：记 1 次交换、2 次主写入；自交换直接跳过
    void swapAt(Items& a, int i, int j, int line);  // 按下标交换并传递源码行号

    // 写一格：按区域记主写入或临时写入
    void put(Items& a, Items& target, Area area, int i, Item value, int line);  // 指定实际写入的容器和区域
    void write(Items& a, int i, Item value, int line) {  // 主数组写入的简化入口
        put(a, a, Area::Main, i, value, line);  // 主数组同时用于显示和保存结果
    }  // 结束write 函数

    // 只标阶段变化（局部有序、已就位等），不改记录也不计数
    void mark(const Items& a, Action kind, int lo, int hi, int line);  // 发送区间状态而不修改数据

    // 函数进入 / 退出：调用数、递归深度
    void enter(bool recursive);  // 进入函数时登记调用和深度
    void leave(bool recursive);  // 退出递归函数时扣减当前深度

    // 辅助缓冲存活字节与峰值
    void acquire(Count bytes);  // 登记辅助存储占用
    void release(Count bytes);  // 从当前占用中扣除相应字节

private:  // 以下成员只供类内部使用
    // 计时轮跳过帧构造和绘制，仍会经过 Ops 接口
    void notify(const Items& a, Action action, int line, const Ref& left, const Ref& right);  // 将操作、位置和统计发送给接收对象

    Stats stats_{};             // 全部统计，{} 表示清零
    bool count_{false};         // 详细轮才计数，纯计时轮关闭
    IStepSink* sink_{nullptr};  // 借用接收者，空指针表示不发送动画帧
    Algo active_{Algo::Bubble}; // 当前算法编号，写进每个 Step
    int lo_{-1};                // 当前区间起点，-1 表示没有区间
    int hi_{-1};                // 当前区间终点（不含）
};  // 结束Ops 类型定义

// RAII 守卫：构造时进入，析构时退出，中途 return 或抛异常也能归零
class Scope {  // 利用局部对象生命周期配对统计操作
public:  // 以下接口可由类外调用
    // 传 bool 统计函数调用，传 Count 统计辅助空间。离开作用域时自动配对。
    enum class Kind { Function, Buffer };  // 区分函数调用统计和缓冲区统计

    Scope(Ops& ops, bool recursive); // 函数型：构造时 enter
    Scope(Ops& ops, Count bytes);    // 缓冲型：构造时 acquire

    Scope(const Scope&) = delete;            // 禁止复制，否则会重复 enter / release
    Scope& operator=(const Scope&) = delete; // 禁止赋值，同上

    ~Scope() noexcept; // 析构负责配对退出，不抛异常

private:  // 以下成员只供类内部使用
    Ops& ops_;                  // 引用，不拥有 Ops
    Kind kind_{Kind::Function}; // 决定析构走哪条路
    bool recursive_{false};     // 只有函数型用得到
    Count bytes_{0};            // 只有缓冲型用得到
};  // 结束Scope 类型定义
