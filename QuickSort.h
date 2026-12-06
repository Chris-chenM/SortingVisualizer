#pragma once
#include <vector>

struct SortStep {
    int line;
    int left, right;
    int i, j;
    bool swap;
};

class QuickSort {
public:
    explicit QuickSort(std::vector<int> input);
    std::vector<SortStep> steps;
    static const std::vector<const wchar_t*> code;
private:
    std::vector<int> a;
    void sort(int l, int r);
};
