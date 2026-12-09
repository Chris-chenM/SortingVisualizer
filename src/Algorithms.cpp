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
