#include "Catalog.h"
#include "AlgorithmSource.h"
#include <sstream>
#include <array>

namespace {

// 尚未实现算法的占位条目，保证 info() 永远能返回一个有效引用
const Info kUnknown = {L"未登记", L"O(?)", L"O(?)", false, 0, L""};

// 按菜单编号排列：下标 0 是 A1，下标 8 是 AUTO。
const Info kTable[] = {
    // A1 冒泡：两轮循环，稳定，无辅助缓冲
    {L"冒泡排序", L"O(n²)", L"O(1)", true, 2, L"bubble"},
    {L"直接插入排序", L"O(n²)", L"O(1)", true, 2, L"insertion"},
    {L"简单选择排序", L"O(n²)", L"O(1)", false, 2, L"selection"},
    {L"快速排序", L"O(n log n)", L"O(log n)", false, 1, L"quick"},
    {L"归并排序", L"O(n log n)", L"O(n)", true, 1, L"merge"},
    {L"堆排序", L"O(n log n)", L"O(1)", false, 1, L"heap"},
    {L"折半插入排序", L"O(n²)", L"O(1)", true, 2, L"binary"},
    {L"复合型排序", L"O(n log n)", L"O(n)", false, 1, L"hybrid"},
    {L"希尔排序", L"O(n²)", L"O(1)", false, 2, L"shell"},
    {L"内省排序", L"O(n log n)", L"O(log n)", false, 1, L"intro"},
    {L"蒂姆排序", L"O(n log n)", L"O(n)", true, 1, L"tim"}
};

} // namespace

const Info& Catalog::info(Algo id) {
    const int index = static_cast<int>(id) - 1;
    if (index < 0 || index >= static_cast<int>(sizeof(kTable) / sizeof(kTable[0]))) {
        return kUnknown;
    }
    return kTable[index];
}

const std::vector<Catalog::SourceLine>& Catalog::source(Algo id) {
    // 仅省略空行和注释，保留磁盘上的真实行号。
    static const auto snippets = [] {
        std::array<std::vector<SourceLine>, std::size(kTable) + 1> result;
        std::wistringstream input(algorithmSource);
        std::wstring line;
        int number = 0;
        std::size_t current = 0;
        while (std::getline(input, line)) {
            ++number;
            if (line.find(L"void Algorithms::") == 0) {
                current = line.find(L"::sift(") != std::wstring::npos
                    ? static_cast<std::size_t>(Algo::Heap) : 0;
                for (std::size_t i = 0; i < std::size(kTable); ++i) {
                    if (line.find(std::wstring(L"::") + kTable[i].function + L"(") != std::wstring::npos)
                        current = i + 1;
                }
            }
            if (!current) continue;
            line = line.substr(0, line.find(L"//"));
            line.erase(line.find_last_not_of(L" \t\r") + 1);
            if (line.empty()) continue;
            result[current].push_back({number, line});
            if (line == L"}") current = 0;
        }
        // 复合排序会进入其他函数，源码面板也要能跟随这些行号。
        auto append = [&](Algo target, Algo helper) {
            auto& dest = result[static_cast<int>(target)];
            const auto& src = result[static_cast<int>(helper)];
            dest.insert(dest.end(),src.begin(),src.end());
        };
        append(Algo::Tim,Algo::Binary);
        append(Algo::Tim,Algo::Merge);
        append(Algo::Intro,Algo::Quick);
        append(Algo::Intro,Algo::Heap);
        append(Algo::Intro,Algo::Insertion);
        append(Algo::Hybrid,Algo::Intro);
        append(Algo::Hybrid,Algo::Tim);
        return result;
    }();
    const auto index = static_cast<std::size_t>(id);
    return snippets[index < snippets.size() ? index : 0];
}

bool Catalog::guaranteed(Algo id) {
    return info(id).stable;
}
