#include "QuickSort.h"
#include <utility>

// The panel shows the sorting statements, omitting the recording calls.
const std::vector<const wchar_t*> QuickSort::code = {
    L"void sort(int l, int r) {",
    L"  if (l >= r) return;",
    L"  int p = a[l + (r-l)/2];",
    L"  int i = l, j = r;",
    L"  while (i <= j) {",
    L"    while (a[i] < p) ++i;",
    L"    while (a[j] > p) --j;",
    L"    if (i <= j) {",
    L"      std::swap(a[i], a[j]);",
    L"      ++i; --j;",
    L"    }",
    L"  }",
    L"  sort(l, j);",
    L"  sort(i, r);",
    L"}"
};

QuickSort::QuickSort(std::vector<int> input) : a(std::move(input)) {
    if (!a.empty()) sort(0, static_cast<int>(a.size()) - 1);
}

void QuickSort::sort(int l, int r) {
    steps.push_back({2,l,r,-1,-1,false});
    if (l >= r) return;
    int mid = l + (r-l)/2;
    steps.push_back({3,l,r,mid,-1,false});
    int p = a[mid];
    int i = l, j = r;
    auto record = [&](int line) { steps.push_back({line,l,r,i,j,false}); };
    record(4);
    for (;;) {
        record(5);
        if (i > j) break;
        record(6);
        while (a[i] < p) { ++i; record(6); }
        record(7);
        while (a[j] > p) { --j; record(7); }
        record(8);
        if (i <= j) {
            steps.push_back({9,l,r,i,j,true});
            std::swap(a[i], a[j]);
            ++i; --j;
            record(10);
        }
    }
    record(13);
    sort(l,j);
    record(14);
    sort(i,r);
}
