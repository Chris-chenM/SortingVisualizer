#include "Ops.h"
#include <utility>

// 每轮重新设置统计和动画开关，避免上轮数据影响本轮。
void Ops::reset(bool detailed, IStepSink* receiver, Algo requested) {
    stats_ = Stats{};
    count_ = detailed;
    sink_ = receiver;
    active_ = requested;
}

// 记录循环体实际执行的次数，包括嵌套循环中每次单独的执行。
void Ops::loop() {
    if (count_) {
        ++stats_.loops;
    }
}

// 只比较关键字。小于、相等、大于分别返回 -1、0、1，每次调用只记一次比较。
int Ops::cmp(const Items& a, Ref x, Ref y, int line) {
    int order = 0;
    if (x.value.key < y.value.key) order = -1;
    if (x.value.key > y.value.key) order = 1;
    if (count_) {
        ++stats_.comparisons;
    }
    notify(a, Action::Compare, line, x, y);
    return order;
}

// 跳过原地交换。交换整条记录时，原始编号会跟着关键字一起移动。
void Ops::swapAt(Items& a, int i, int j, int line) {
    if (i == j) {
        return;
    }

    std::swap(a[i], a[j]);

    // 一次交换改写两个数组位置，因此记一次交换、两次主数组写入。
    if (count_) {
        ++stats_.swaps;
        stats_.mainWrites += 2;
    }

    notify(a, Action::Swap, line, Ref::at(a, i), Ref::at(a, j));
}

// target 是实际写入的数组，a 始终是播放器展示的主数组。
void Ops::put(Items& a, Items& target, Area area, int i, Item value, int line) {
    target[i] = value;
    Action action;
    if (area == Area::Temp) action = Action::Temp;
    else action = Action::Write;

    // 主数组和临时数组分别计数，两者的写入次数相加就是移动次数。
    if (count_) {
        if (area == Area::Main) {
            ++stats_.mainWrites;
        } else if (area == Area::Temp) {
            ++stats_.tempWrites;
        }
    }

    notify(a, action, line, Ref{area, i, value}, Ref{});
}

// 只通知播放器排序阶段发生变化，不修改数据或增加操作次数。
void Ops::mark(const Items& a, Action kind, int line) {
    notify(a, kind, line, Ref{}, Ref{});
}

// 每次登记函数入口都计一次调用，只有标为递归的调用才增加当前深度。
void Ops::enter(bool recursive) {
    if (!count_) {
        return;
    }

    ++stats_.calls;

    if (!recursive) {
        return;
    }

    ++stats_.activeDepth;
    if (stats_.activeDepth > stats_.maxDepth) {
        stats_.maxDepth = stats_.activeDepth;
    }
}

// 递归返回时只减当前深度，最大深度保留到本轮结束。
void Ops::leave(bool recursive) {
    if (!count_ || !recursive) {
        return;
    }

    if (stats_.activeDepth > 0) {
        --stats_.activeDepth;
    }
}

// 峰值取同时占用的辅助空间最大值，只统计算法主动登记的字节。
void Ops::acquire(Count bytes) {
    if (!count_) {
        return;
    }

    stats_.liveBytes += bytes;
    if (stats_.liveBytes > stats_.peakBytes) {
        stats_.peakBytes = stats_.liveBytes;
    }
}

// 这里只扣除统计值，实际内存由容器释放。
void Ops::release(Count bytes) {
    if (!count_) {
        return;
    }

    if (stats_.liveBytes >= bytes) {
        stats_.liveBytes -= bytes;
    } else {
        stats_.liveBytes = 0;
    }
}

// 没有接收者时跳过构帧，减少性能测试中与动画相关的开销。
void Ops::notify(const Items& a, Action action, int line, const Ref& left, const Ref& right) {
    if (sink_ == nullptr) {
        return;
    }

    Step s;
    s.action = action;
    s.active = active_;
    s.line = line;
    s.left = left;
    s.right = right;

    // 同步通知让播放器可以在当前操作处暂停，返回后排序才继续。
    sink_->onStep(s, a, stats_);
}

// 两种构造函数分别登记函数调用和辅助缓冲区占用。
Scope::Scope(Ops& ops, bool recursive)
    : ops_(ops), kind_(Kind::Function), recursive_(recursive) {
    ops_.enter(recursive_);
}

Scope::Scope(Ops& ops, Count bytes) : ops_(ops), kind_(Kind::Buffer), bytes_(bytes) {
    ops_.acquire(bytes_);
}

// 根据构造时记录的类型，执行对应的退出操作。
Scope::~Scope() noexcept {
    if (kind_ == Kind::Function) {
        ops_.leave(recursive_);
    } else {
        ops_.release(bytes_);
    }
}
