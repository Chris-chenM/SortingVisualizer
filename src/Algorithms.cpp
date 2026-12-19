#include "Algorithms.h"

#include "Ops.h"

#include <stdexcept>
#include <algorithm>

void Algorithms::run(Items& a, const RunConfig& cfg, Ops& op) {
    const int n = static_cast<int>(a.size());

    // 公共出口：空数组和单项不进入任何算法，也不记函数调用
    if (n < 2) {
        return;
    }

    op.setRange(0, n);
    if (cfg.algo == Algo::Hybrid) hybrid(a, op, cfg.requireStable);
    else dispatch(cfg.algo, a, op);
}

void Algorithms::dispatch(Algo algo, Items& a, Ops& op) {
    const int n = static_cast<int>(a.size());
    switch (algo) {
    case Algo::Binary: binary(a, 0, 1, n, op); break;
    case Algo::Shell: shell(a, op); break;
    case Algo::Quick: quick(a, 0, n, -1, op); break;
    case Algo::Heap: heap(a, 0, n, op); break;
    case Algo::Intro: intro(a, op); break;
    case Algo::Tim: tim(a, op); break;
    case Algo::Bubble:
        bubble(a, op);
        break;
    case Algo::Insertion:
        insertion(a, 0, static_cast<int>(a.size()), op);
        break;
    case Algo::Selection:
        selection(a, op);
        break;
    case Algo::Merge: {
        Items temp(a.size());
        Scope buffer(op, static_cast<Count>(temp.size() * sizeof(Item)));
        mergeSort(a, temp, 0, static_cast<int>(a.size()), op);
        break;
    }
    default:
        throw std::invalid_argument("该算法尚未实现");
    }
}

void Algorithms::mergeSort(Items& a, Items& temp, int lo, int hi, Ops& op) {
    Scope call(op, true);
    if (hi - lo < 2) {
        return;
    }
    const int mid = lo + (hi - lo) / 2;
    mergeSort(a, temp, lo, mid, op);
    mergeSort(a, temp, mid, hi, op);
    merge(a, temp, lo, mid, hi, op);
}

void Algorithms::merge(Items& a, Items& temp, int lo, int mid, int hi, Ops& op) {
    Scope call(op, false);
    op.setRange(lo, hi);
    int left = lo;
    int right = mid;
    for (int k = lo; k < hi; ++k) {
        op.loop();
        // 一侧耗尽后直接取另一侧。相等时先取左段，保留原始顺序。
        const bool takeLeft = right == hi ||
            (left < mid && op.cmp(a, Ref::at(a, left), Ref::at(a, right), __LINE__) <= 0);
        const Item next = takeLeft ? a[left++] : a[right++];
        op.put(a, temp, Area::Temp, k, next, __LINE__);
    }
    // 两段都已读完，写回不会覆盖尚未读取的记录。
    for (int k = lo; k < hi; ++k) {
        op.loop();
        op.put(a, a, Area::Main, k, temp[k], __LINE__);
    }
    op.mark(a, Action::Local, lo, hi, __LINE__);
}

void Algorithms::bubble(Items& a, Ops& op) {
    Scope fn(op, false); // 记一次函数调用，冒泡不是递归

    const int n = static_cast<int>(a.size());

    for (int end = n - 1; end > 0; --end) {
        op.loop(); // 外层每开始一轮算一次循环

        bool swapped = false;
        for (int j = 0; j < end; ++j) {
            op.loop(); // 内层每比较一对算一次循环

            const int r = op.cmp(a, Ref::at(a, j), Ref::at(a, j + 1), __LINE__);
            if (r > 0) {
                op.swapAt(a, j, j + 1, __LINE__);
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

        const Item key = a[i]; // 暂存到 Held，不算记录槽
        int j = i - 1;

        while (j >= lo) {
            op.loop(); // 内层：每次与暂存键比较算一次循环

            const Ref held{Area::Held, -1, key};
            const int r = op.cmp(a, held, Ref::at(a, j), __LINE__);
            if (r >= 0) {
                break; // key 不小于左侧元素：位置找到了
            }

            // 左侧元素严格大于 key，右移一格
            op.put(a, a, Area::Main, j + 1, a[j], __LINE__);
            --j;
        }

        // 只有当 key 真的移动过（或需要回到原位）才写回
        if (j + 1 != i) {
            op.put(a, a, Area::Main, j + 1, key, __LINE__);
        }

        // 前缀 [lo, i+1) 已经局部有序
        op.mark(a, Action::Local, lo, i + 1, __LINE__);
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

            const int r = op.cmp(a, Ref::at(a, j), Ref::at(a, min), __LINE__);
            if (r < 0) {
                min = j; // 更小，更新最小值位置
            }
        }

        // 只有最小值不在当前位置时才交换（同一位置交换会被 Ops 跳过）
        if (min != i) {
            op.swapAt(a, i, min, __LINE__);
        }

        // 前缀 [0, i+1) 已经就位
        op.mark(a, Action::Fixed, 0, i + 1, __LINE__);
    }
}

void Algorithms::binary(Items& a, int lo, int sorted, int hi, Ops& op) {
    Scope call(op, false);
    op.setRange(lo, hi);
    for (int i = sorted; i < hi; ++i) {
        op.loop();
        Ref held{Area::Held, -1, a[i]};
        // 找第一个严格大于 held 的位置。相等时向右找，新记录排在旧记录之后。
        // 折半只减少比较次数，后面的逐项右移仍可能花线性时间。
        int l = lo, r = i;
        while (l < r) {
            op.loop();
            int m = (l + r) / 2;
            if (op.cmp(a, held, Ref::at(a, m), __LINE__) < 0) r = m;
            else l = m + 1;
        }
        for (int j = i; j > l; --j) {
            op.loop();
            op.put(a, a, Area::Main, j, a[j-1], __LINE__);
        }
        if (l != i) op.put(a, a, Area::Main, l, held.value, __LINE__);
    }
}

void Algorithms::shell(Items& a, Ops& op) {
    Scope call(op, false);
    int n = static_cast<int>(a.size());
    for (int gap = n / 2; gap; gap /= 2) {
        op.loop();
        for (int i = gap; i < n; ++i) {
            op.loop();
            for (int j = i; j >= gap; j -= gap) {
                op.loop();
                if (op.cmp(a, Ref::at(a,j-gap), Ref::at(a,j), __LINE__) <= 0) break;
                op.swapAt(a, j-gap, j, __LINE__);
            }
        }
    }
}

void Algorithms::sift(Items& a, int lo, int root, int hi, Ops& op) {
    Scope call(op, false);
    // 堆可能只是数组的一段。先转相对下标 root-lo，再套左孩子公式 2*i+1，
    // 加回 lo 得到 2*root-lo+1。每轮挑较大的孩子，交换后只需沿这一支继续。
    while (2 * root - lo + 1 < hi) {
        op.loop();
        int c = 2 * root - lo + 1;
        if (c+1 < hi && op.cmp(a, Ref::at(a,c), Ref::at(a,c+1), __LINE__) < 0) ++c;
        if (op.cmp(a, Ref::at(a,root), Ref::at(a,c), __LINE__) >= 0) break;
        op.swapAt(a, root, c, __LINE__);
        root = c;
    }
}

void Algorithms::heap(Items& a, int lo, int hi, Ops& op) {
    Scope call(op, false);
    op.setRange(lo, hi);
    for (int i = lo + (hi-lo)/2 - 1; i >= lo; --i) {
        op.loop();
        sift(a, lo, i, hi, op);
    }
    while (--hi > lo) {
        op.loop();
        op.swapAt(a, lo, hi, __LINE__);
        sift(a, lo, lo, hi, op);
    }
}

// budget 为负表示普通快排。只递归较短一侧，避免极端分区耗尽栈。
void Algorithms::quick(Items& a, int lo, int hi, int budget, Ops& op) {
    Scope call(op, true);
    while (hi - lo > 1) {
        op.loop();
        op.setRange(lo, hi);
        // 普通快排用 -1 跳过两条分支。内省排序先处理小段，再判断是否退回堆排。
        // 每次分区都消耗一次预算，包含用 while 继续处理的长段。
        if (budget >= 0 && hi-lo <= 8) return insertion(a, lo, hi, op);
        if (budget == 0) return heap(a, lo, hi, op);
        if (budget > 0) --budget;
        Ref pivot{Area::Pivot, -1, a[(lo+hi)/2]};
        // 四段始终为 [lo,l) 小于、[l,i) 等于、[i,r) 待查、[r,hi) 大于基准。
        // pivot 保存记录副本，所以中间位置被交换后，比较标准仍不变。
        int l = lo, i = lo, r = hi;
        while (i < r) {
            op.loop();
            int order = op.cmp(a, Ref::at(a,i), pivot, __LINE__);
            if (order < 0) {
                if (l != i) op.swapAt(a, l, i, __LINE__);
                ++l;
                ++i;
            } else if (order > 0) {
                // 从右端换来的记录还没检查，不能 ++i。即使不动 i，待查段也缩短了。
                --r;
                if (i != r) op.swapAt(a, i, r, __LINE__);
            } else ++i;
        }
        if (l-lo < hi-r) {
            if (l-lo > 1) quick(a, lo, l, budget, op);
            lo = r;
        } else {
            if (hi-r > 1) quick(a, r, hi, budget, op);
            hi = l;
        }
    }
}

void Algorithms::intro(Items& a, Ops& op) {
    Scope call(op, false);
    int budget = 0;
    for (auto len = a.size(); len > 1; len /= 2) {
        op.loop();
        budget += 2;
    }
    quick(a, 0, static_cast<int>(a.size()), budget, op);
}

void Algorithms::hybrid(Items& a, Ops& op, bool stable) {
    Scope call(op, false);
    const int n = static_cast<int>(a.size());
    // drops 只数相邻下降处。例如 [3,1,2] 有 1 处下降，却有 2 个逆序对。
    int drops = 0;
    for (int i = 1; i < n; ++i) {
        op.loop();
        if (op.cmp(a, Ref::at(a,i-1), Ref::at(a,i), __LINE__) > 0) ++drops;
    }
    if (!drops) return;
    if (n <= 12) insertion(a, 0, n, op);
    else if (stable || drops <= n/10 || drops >= n-1-n/10) tim(a, op);
    else intro(a, op);
}

void Algorithms::tim(Items& a, Ops& op) {
    Scope call(op, false);
    const int n = static_cast<int>(a.size());
    int minRun = n, remainder = 0;
    // 右移相当于除以 2。只要丢过一个 1，最后就向上取整，例如 65 得到 33。
    while (minRun >= 64) {
        op.loop();
        remainder |= minRun & 1;
        minRun >>= 1;
    }
    minRun += remainder;
    // 保存连续有序段的起点，末尾同时保存已处理区间的右边界。
    int edge[64]{};
    Scope stack(op, static_cast<Count>(sizeof edge));
    Items temp;
    int top = 0;
    while (edge[top] < n) {
        op.loop();
        const int start = edge[top];
        int end = start + 1;
        op.setRange(start, n);
        if (end < n) {
            // 只反转严格下降段。若把两个相等的键也一起反转，会破坏稳定性。
            bool down = op.cmp(a, Ref::at(a,start), Ref::at(a,end), __LINE__) > 0;
            ++end;
            while (end < n) {
                op.loop();
                int cmp = op.cmp(a, Ref::at(a,end-1), Ref::at(a,end), __LINE__);
                if ((cmp > 0) != down) break;
                ++end;
            }
            if (down) {
                for (int i=start, j=end-1; i<j; ++i, --j) {
                    op.loop();
                    op.swapAt(a, i, j, __LINE__);
                }
            }
        }
        int limit = std::min(n, start + minRun);
        if (end < limit) binary(a, start, end, limit, op);
        edge[++top] = std::max(end, limit);
        // 恢复 X > Y + Z、Y > Z，最后强制合并剩余各段。
        while (top > 1) {
            op.loop();
            // edge 是边界而非长度。例如 [0,40,75,110] 表示三段，长度为 40、35、35。
            // 默认合并最后两段 Y、Z；若 X 比 Z 短，改合并 X、Y，保留末段 Z。
            int k = top-2;
            int z = edge[top]-edge[top-1];
            int y = edge[k+1]-edge[k];
            int x = k ? edge[k]-edge[k-1] : 0;
            bool violates = (k && x <= y+z) || (k>1 && edge[k-1]-edge[k-2] <= x+y);
            if (edge[top] != n && !violates && y > z) break;
            if (k && x < z) --k;
            if (temp.empty()) temp.resize(n);
            Scope buffer(op, static_cast<Count>(temp.size()*sizeof(Item)));
            merge(a, temp, edge[k], edge[k+1], edge[k+2], op);
            edge[k+1] = edge[k+2];
            if (k+3 == top) edge[k+2] = edge[top];
            --top;
        }
    }
}
