#include "Algorithms.h"

#include "Ops.h"

#include <stdexcept>
#include <algorithm>

void Algorithms::run(Items& a, const RunConfig& cfg, Ops& op) {
    const int n = static_cast<int>(a.size());

    if (n < 2) {
        return;
    }

    op.setRange(0, n);
    switch (cfg.algo) {
    case Algo::Bubble:    bubble(a, op); break;
    case Algo::Insertion: insertion(a, 0, n, op); break;
    case Algo::Selection: selection(a, op); break;
    case Algo::Binary:    binary(a, 0, 1, n, op); break;
    case Algo::Shell:     shell(a, op); break;
    case Algo::Quick:     quick(a, 0, n, -1, op); break;
    case Algo::Heap:      heap(a, 0, n, op); break;
    case Algo::Intro:     intro(a, op); break;
    case Algo::Tim:       tim(a, op); break;
    case Algo::Hybrid:    hybrid(a, op, cfg.requireStable); break;
    case Algo::Merge: {
        Items temp(a.size());
        Scope buffer(op, static_cast<Count>(temp.size() * sizeof(Item)));
        mergeSort(a, temp, 0, n, op);
        break;
    }
    default:
        throw std::invalid_argument("该算法尚未实现");
    }
}

// 归并排序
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
        Item next;
        if (left == mid) next = a[right++];
        else if (right == hi) next = a[left++];
        else if (op.cmp(a, left, right, __LINE__) <= 0) next = a[left++];
        else next = a[right++];
        op.put(a, temp, Area::Temp, k, next, __LINE__);
    }
    for (int k = lo; k < hi; ++k) {
        op.loop();
        op.write(a, k, temp[k], __LINE__);
    }
    op.mark(a, Action::Local, lo, hi, __LINE__);
}

// 冒泡排序
void Algorithms::bubble(Items& a, Ops& op) {
    Scope fn(op, false);

    const int n = static_cast<int>(a.size());

    for (int end = n - 1; end > 0; --end) {
        op.loop();

        bool swapped = false;
        for (int j = 0; j < end; ++j) {
            op.loop();
            if (op.cmp(a, j, j + 1, __LINE__) > 0) {
                op.swapAt(a, j, j + 1, __LINE__);
                swapped = true;
            }
        }

        if (!swapped) {
            break;
        }
    }
}

// 直接插入排序
void Algorithms::insertion(Items& a, int lo, int hi, Ops& op) {
    Scope fn(op, false);

    for (int i = lo + 1; i < hi; ++i) {
        op.loop();

        const Item key = a[i];
        int j = i - 1;

        while (j >= lo) {
            op.loop();

            const Ref held{Area::Held, -1, key};
            const int r = op.cmp(a, held, Ref::at(a, j), __LINE__);
            if (r >= 0) {
                break;
            }

            op.write(a, j + 1, a[j], __LINE__);
            --j;
        }

        if (j + 1 != i) {
            op.write(a, j + 1, key, __LINE__);
        }

        op.mark(a, Action::Local, lo, i + 1, __LINE__);
    }
}

// 选择排序
void Algorithms::selection(Items& a, Ops& op) {
    Scope fn(op, false);

    const int n = static_cast<int>(a.size());

    for (int i = 0; i < n - 1; ++i) {
        op.loop();

        int minIndex = i;
        for (int j = i + 1; j < n; ++j) {
            op.loop();

            if (op.cmp(a, j, minIndex, __LINE__) < 0) {
                minIndex = j;
            }
        }

        if (minIndex != i) {
            op.swapAt(a, i, minIndex, __LINE__);
        }

        op.mark(a, Action::Fixed, 0, i + 1, __LINE__);
    }
}

// 折半插入排序
void Algorithms::binary(Items& a, int lo, int sorted, int hi, Ops& op) {
    Scope call(op, false);
    op.setRange(lo, hi);
    for (int i = sorted; i < hi; ++i) {
        op.loop();
        Ref held{Area::Held, -1, a[i]};
        int left = lo, right = i;
        while (left < right) {
            op.loop();
            int mid = (left + right) / 2;
            if (op.cmp(a, held, Ref::at(a, mid), __LINE__) < 0) right = mid;
            else left = mid + 1;
        }
        for (int j = i; j > left; --j) {
            op.loop();
            op.write(a, j, a[j - 1], __LINE__);
        }
        if (left != i) op.write(a, left, held.value, __LINE__);
    }
}

// 希尔排序
void Algorithms::shell(Items& a, Ops& op) {
    Scope call(op, false);
    int n = static_cast<int>(a.size());
    for (int gap = n / 2; gap; gap /= 2) {
        op.loop();
        for (int i = gap; i < n; ++i) {
            op.loop();
            for (int j = i; j >= gap; j -= gap) {
                op.loop();
                if (op.cmp(a, j - gap, j, __LINE__) <= 0) break;
                op.swapAt(a, j - gap, j, __LINE__);
            }
        }
    }
}

// 堆排序
void Algorithms::sift(Items& a, int lo, int root, int hi, Ops& op) {
    Scope call(op, false);
    while (2 * root - lo + 1 < hi) {
        op.loop();
        int child = 2 * root - lo + 1;
        if (child + 1 < hi && op.cmp(a, child, child + 1, __LINE__) < 0) ++child;
        if (op.cmp(a, root, child, __LINE__) >= 0) break;
        op.swapAt(a, root, child, __LINE__);
        root = child;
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

// 三路快速排序
void Algorithms::quick(Items& a, int lo, int hi, int budget, Ops& op) {
    Scope call(op, true);
    while (hi - lo > 1) {
        op.loop();
        op.setRange(lo, hi);
        if (budget >= 0 && hi - lo <= 8) {
            insertion(a, lo, hi, op);
            return;
        }
        if (budget == 0) {
            heap(a, lo, hi, op);
            return;
        }
        if (budget > 0) --budget;
        Ref pivot{Area::Pivot, -1, a[(lo+hi)/2]};
        int less = lo, scan = lo, greater = hi;
        while (scan < greater) {
            op.loop();
            int order = op.cmp(a, Ref::at(a,scan), pivot, __LINE__);
            if (order < 0) {
                if (less != scan) op.swapAt(a, less, scan, __LINE__);
                ++less;
                ++scan;
            } else if (order > 0) {
                --greater;
                if (scan != greater) op.swapAt(a, scan, greater, __LINE__);
            } else {
                ++scan;
            }
        }
        if (less - lo < hi - greater) {
            if (less - lo > 1) quick(a, lo, less, budget, op);
            lo = greater;
        } else {
            if (hi - greater > 1) quick(a, greater, hi, budget, op);
            hi = less;
        }
    }
}

// 内省排序
void Algorithms::intro(Items& a, Ops& op) {
    Scope call(op, false);
    int budget = 0;
    for (auto len = a.size(); len > 1; len /= 2) {
        op.loop();
        budget += 2;
    }
    quick(a, 0, static_cast<int>(a.size()), budget, op);
}

// 复合排序
void Algorithms::hybrid(Items& a, Ops& op, bool stable) {
    Scope call(op, false);
    const int n = static_cast<int>(a.size());
    int drops = 0;
    for (int i = 1; i < n; ++i) {
        op.loop();
        if (op.cmp(a, i - 1, i, __LINE__) > 0) ++drops;
    }
    if (drops == 0) return;
    bool nearlySorted = drops <= n / 10;
    bool nearlyReversed = drops >= n - 1 - n / 10;
    if (n <= 12) {
        insertion(a, 0, n, op);
    } else if (stable || nearlySorted || nearlyReversed) {
        tim(a, op);
    } else {
        intro(a, op);
    }
}

// 蒂姆排序（TimSort）
void Algorithms::tim(Items& a, Ops& op) {
    Scope call(op, false);
    const int n = static_cast<int>(a.size());
    int minRun = n, remainder = 0;
    while (minRun >= 64) {
        op.loop();
        if (minRun % 2 == 1) remainder = 1;
        minRun /= 2;
    }
    minRun += remainder;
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
            bool down = op.cmp(a, start, end, __LINE__) > 0;
            ++end;
            while (end < n) {
                op.loop();
                int cmp = op.cmp(a, end - 1, end, __LINE__);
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
        while (top > 1) {
            op.loop();
            int k = top-2;
            int z = edge[top]-edge[top-1];
            int y = edge[k+1]-edge[k];
            int x = 0;
            if (k > 0) x = edge[k] - edge[k - 1];
            bool topTooShort = k > 0 && x <= y + z;
            bool previousTooShort = k > 1 && edge[k-1] - edge[k-2] <= x + y;
            bool violates = topTooShort || previousTooShort;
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
