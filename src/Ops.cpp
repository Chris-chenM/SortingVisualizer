#include "Ops.h"

void Ops::reset(bool detailed, IStepSink* receiver, Algo requested) {
    stats_ = Stats{};    // 整体覆盖清零，峰值和深度也一起清
    count_ = detailed;   // 是否计数（纯计时轮传 false）
    sink_ = receiver;    // 可空：空表示无动画
    active_ = requested; // 之后每个 Step 都带这个算法编号
    lo_ = -1;            // 区间重置，避免沿用上一轮
    hi_ = -1;
}

void Ops::loop() {
    if (count_) {
        ++stats_.loops; // 不计数时连加法都不做
    }
}

int Ops::cmp(const Items& a, Ref x, Ref y, int line) {
    // 两次比较拼三向结果：比“相减”安全，32 位键不会溢出
    const int r = (x.value.key > y.value.key ? 1 : 0) - (x.value.key < y.value.key ? 1 : 0);
    if (count_) {
        ++stats_.comparisons; // 相等也算一次比较
    }
    notify(a, Action::Compare, line, x, y); // 先计数、后通知，累计值已含本次
    return r;
}

void Ops::swapAt(Items& a, int i, int j, int line) {
    if (i == j) {
        return; // 自交换：不记交换、不记写入、不发通知
    }

    const Item t = a[static_cast<std::size_t>(i)]; // 临时保存一条记录（key 和 origin 整体）
    a[static_cast<std::size_t>(i)] = a[static_cast<std::size_t>(j)];
    a[static_cast<std::size_t>(j)] = t;

    if (count_) {
        ++stats_.swaps;         // 一次交换
        stats_.mainWrites += 2; // 两次赋值 = 两次主写入
    }

    // 两处都写完再通知，播放器只画一帧“交换后”
    notify(a, Action::Swap, line, Ref{Area::Main, i, a[static_cast<std::size_t>(i)]},
           Ref{Area::Main, j, a[static_cast<std::size_t>(j)]});
}

void Ops::put(Items& a, Items& target, Area area, int i, Item value, int line) {
    // 基础版：按区域自动选动作（临时数组 -> Temp，其余 -> Write）
    put(a, target, area, i, value, line, area == Area::Temp ? Action::Temp : Action::Write);
}

void Ops::put(Items& a, Items& target, Area area, int i, Item value, int line, Action action) {
    target[static_cast<std::size_t>(i)] = value; // 真正的写入

    if (count_) {
        if (area == Area::Main) {
            ++stats_.mainWrites; // 写主数组
        } else if (area == Area::Temp) {
            ++stats_.tempWrites; // 写临时数组
        }
        // 其他区域（Held / Pivot / Bucket）不计入这两项
    }

    notify(a, action, line, Ref{area, i, value}, Ref{}); // 目标带新值；右操作数留空
}

void Ops::mark(const Items& a, Action kind, int lo, int hi, int line) {
    // 临时替换区间，通知完恢复，避免影响后续操作
    const int oldLo = lo_;
    const int oldHi = hi_;
    lo_ = lo;
    hi_ = hi;
    notify(a, kind, line, Ref{}, Ref{});
    lo_ = oldLo;
    hi_ = oldHi;
}

void Ops::enter(bool recursive) {
    if (!count_) {
        return;
    }

    ++stats_.calls; // 不管递归与否，进入函数就 +1

    if (!recursive) {
        return; // 非递归函数不占深度
    }

    ++stats_.activeDepth; // 递归：当前层数 +1
    if (stats_.activeDepth > stats_.maxDepth) {
        stats_.maxDepth = stats_.activeDepth; // 记录峰值
    }
}

void Ops::leave(bool recursive) {
    if (!count_ || !recursive) {
        return; // 只处理递归函数的退出
    }

    if (stats_.activeDepth > 0) {
        --stats_.activeDepth; // 防御：不会减成负数
    }
}

void Ops::acquire(Count bytes) {
    if (!count_) {
        return;
    }

    stats_.liveBytes += bytes; // 当前存活的辅助缓冲
    if (stats_.liveBytes > stats_.peakBytes) {
        stats_.peakBytes = stats_.liveBytes; // 取峰值
    }
}

void Ops::release(Count bytes) {
    if (!count_) {
        return;
    }

    if (stats_.liveBytes >= bytes) {
        stats_.liveBytes -= bytes; // 正常释放
    } else {
        stats_.liveBytes = 0; // 防御下溢：无符号减法不会变成天文数字
    }
}

void Ops::notify(const Items& a, Action action, int line, const Ref& left, const Ref& right) {
    if (sink_ == nullptr) {
        return; // 第一句就返回：无动画时连 Step 都不构造
    }

    Step s; // 只有存在接收者时才创建这一帧
    s.action = action;
    s.active = active_;
    s.line = line;
    s.left = left;
    s.right = right;
    s.lo = lo_;
    s.hi = hi_;

    sink_->onStep(s, a, stats_); // 同步调用，返回后排序才继续
}

Scope::Scope(Ops& ops, bool recursive)
    : ops_(ops), kind_(Kind::Function), recursive_(recursive) { // 初始化列表按成员顺序
    ops_.enter(recursive_); // 构造即进入
}

Scope::Scope(Ops& ops, Count bytes) : ops_(ops), kind_(Kind::Buffer), bytes_(bytes) {
    ops_.acquire(bytes_); // 构造即记账
}

Scope::~Scope() noexcept { // 析构：配对退出，不能抛
    if (kind_ == Kind::Function) {
        ops_.leave(recursive_); // 函数作用域：退深度
    } else {
        ops_.release(bytes_); // 缓冲作用域：释放字节
    }
}
