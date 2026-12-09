#include "Ops.h"

void Ops::reset(bool detailed, IStepSink* receiver, Algo requested) {
    stats_ = Stats{};
    count_ = detailed;
    sink_ = receiver;
    active_ = requested;
    lo_ = -1;
    hi_ = -1;
}

void Ops::loop() {
    if (count_) {
        ++stats_.loops;
    }
}

int Ops::cmp(const Items& a, Ref x, Ref y, int line) {
    // 用两次大小比较求三向结果，避免两个 32 位键相减溢出
    const int r = (x.value.key > y.value.key ? 1 : 0) - (x.value.key < y.value.key ? 1 : 0);
    if (count_) {
        ++stats_.comparisons;
    }
    notify(a, Action::Compare, line, x, y);
    return r;
}

void Ops::swapAt(Items& a, int i, int j, int line) {
    if (i == j) {
        return;
    }
    const Item t = a[static_cast<std::size_t>(i)];
    a[static_cast<std::size_t>(i)] = a[static_cast<std::size_t>(j)];
    a[static_cast<std::size_t>(j)] = t;

    if (count_) {
        ++stats_.swaps;
        stats_.mainWrites += 2;
    }

    // 两处都写完再通知，画面只画一帧
    notify(a, Action::Swap, line, Ref{Area::Main, i, a[static_cast<std::size_t>(i)]},
           Ref{Area::Main, j, a[static_cast<std::size_t>(j)]});
}

void Ops::put(Items& a, Items& target, Area area, int i, Item value, int line) {
    put(a, target, area, i, value, line, area == Area::Temp ? Action::Temp : Action::Write);
}

void Ops::put(Items& a, Items& target, Area area, int i, Item value, int line, Action action) {
    target[static_cast<std::size_t>(i)] = value;

    if (count_) {
        if (area == Area::Main) {
            ++stats_.mainWrites;
        } else if (area == Area::Temp) {
            ++stats_.tempWrites;
        }
    }

    notify(a, action, line, Ref{area, i, value}, Ref{});
}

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

void Ops::leave(bool recursive) {
    if (!count_ || !recursive) {
        return;
    }
    if (stats_.activeDepth > 0) {
        --stats_.activeDepth;
    }
}

void Ops::acquire(Count bytes) {
    if (!count_) {
        return;
    }
    stats_.liveBytes += bytes;
    if (stats_.liveBytes > stats_.peakBytes) {
        stats_.peakBytes = stats_.liveBytes;
    }
}

void Ops::release(Count bytes) {
    if (!count_) {
        return;
    }
    // 先减后防下溢，取消路径也不会把 liveBytes 变成天文数字
    if (stats_.liveBytes >= bytes) {
        stats_.liveBytes -= bytes;
    } else {
        stats_.liveBytes = 0;
    }
}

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
    s.lo = lo_;
    s.hi = hi_;
    sink_->onStep(s, a, stats_);
}

Scope::Scope(Ops& ops, bool recursive)
    : ops_(ops), kind_(Kind::Function), recursive_(recursive) {
    ops_.enter(recursive_);
}

Scope::Scope(Ops& ops, Count bytes)
    : ops_(ops), kind_(Kind::Buffer), bytes_(bytes) {
    ops_.acquire(bytes_);
}

Scope::~Scope() noexcept {
    if (kind_ == Kind::Function) {
        ops_.leave(recursive_);
    } else {
        ops_.release(bytes_);
    }
}
