#include "Algorithms.h"

#include "Ops.h"

#include <stdexcept>

void Algorithms::run(Items& a, const RunConfig& cfg, Ops& op) {
    const int n = static_cast<int>(a.size());

    // 公共出口：空数组和单项不进入任何算法，也不记函数调用
    if (n < 2) {
        return;
    }

    op.setRange(0, n);
    dispatch(cfg.algo, a, op);
}

void Algorithms::dispatch(Algo algo, Items& a, Ops& op) {
    switch (algo) {
    case Algo::Bubble:
        bubble(a, op);
        break;
    case Algo::Insertion:
        insertion(a, 0, static_cast<int>(a.size()), op);
        break;
    case Algo::Selection:
        selection(a, op);
        break;
    default:
        throw std::invalid_argument("该算法尚未实现");
    }
}

void Algorithms::bubble(Items& a, Ops& op) {
    Scope fn(op, false); // 记一次函数调用，冒泡不是递归

    const int n = static_cast<int>(a.size());

    for (int end = n - 1; end > 0; --end) {
        op.loop(); // 外层每开始一轮算一次循环

        bool swapped = false;
        for (int j = 0; j < end; ++j) {
            op.loop(); // 内层每比较一对算一次循环

            const int r = op.cmp(a, Ref{Area::Main, j, a[static_cast<std::size_t>(j)]},
                                 Ref{Area::Main, j + 1, a[static_cast<std::size_t>(j + 1)]}, 1);
            if (r > 0) {
                op.swapAt(a, j, j + 1, 2);
                swapped = true;
            }
        }

        // 一整轮没有交换，说明已经有序，提前结束
        if (!swapped) {
            break;
        }
    }
}

void Algorithms::insertion(Items& a, int lo, int hi, Ops& op) {
    Scope fn(op, false); // 记一次函数调用，插入不是递归

    for (int i = lo + 1; i < hi; ++i) {
        op.loop(); // 外层：取第 i 个元素

        const Item key = a[static_cast<std::size_t>(i)]; // 暂存到 Held，不算记录槽
        int j = i - 1;

        while (j >= lo) {
            op.loop(); // 内层：每次与暂存键比较算一次循环

            const int r = op.cmp(a, Ref{Area::Held, -1, key},
                                 Ref{Area::Main, j, a[static_cast<std::size_t>(j)]}, 1);
            if (r >= 0) {
                break; // key 不小于左侧元素：位置找到了
            }

            // 左侧元素严格大于 key，右移一格
            op.put(a, a, Area::Main, j + 1, a[static_cast<std::size_t>(j)], 2);
            --j;
        }

        // 只有当 key 真的移动过（或需要回到原位）才写回
        if (j + 1 != i) {
            op.put(a, a, Area::Main, j + 1, key, 3);
        }

        // 前缀 [lo, i+1) 已经局部有序
        op.mark(a, Action::Local, lo, i + 1, 0);
    }
}

void Algorithms::selection(Items& a, Ops& op) {
    Scope fn(op, false); // 记一次函数调用，选择不是递归

    const int n = static_cast<int>(a.size());

    for (int i = 0; i < n - 1; ++i) {
        op.loop(); // 外层：选第 i 个位置的最小值

        int min = i;
        for (int j = i + 1; j < n; ++j) {
            op.loop(); // 内层：每比较一次算一次循环

            const int r = op.cmp(a, Ref{Area::Main, j, a[static_cast<std::size_t>(j)]},
                                 Ref{Area::Main, min, a[static_cast<std::size_t>(min)]}, 1);
            if (r < 0) {
                min = j; // 更小，更新最小值位置
            }
        }

        // 只有最小值不在当前位置时才交换（同一位置交换会被 Ops 跳过）
        if (min != i) {
            op.swapAt(a, i, min, 3);
        }

        // 前缀 [0, i+1) 已经就位
        op.mark(a, Action::Fixed, 0, i + 1, 3);
    }
}
