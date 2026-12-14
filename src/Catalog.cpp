#include "Catalog.h"

namespace {

// 尚未实现算法的占位条目，保证 info() 永远能返回一个有效引用
const Info kUnknown = {L"未登记", L"O(?)", L"O(?)", false, 0, {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}};

// 按菜单编号排列：下标 0 是 A1，下标 8 是 AUTO。
// 只登记 A1，其余先用占位，后面每实现一个算法就替换一条。
const Info kTable[] = {
    // A1 冒泡：两轮循环，稳定，无辅助缓冲
    {L"A1 冒泡", L"O(n²)", L"O(1)", true, 2,
     {L"准备工作副本", L"比较 a[j] 与 a[j+1]", L"若左大则交换", L"缩短右界，无交换则结束", nullptr, nullptr}},
    kUnknown, // A2 插入
    kUnknown, // A3 选择
    kUnknown, // A4 快排
    kUnknown, // A5 归并
    kUnknown, // A6 堆
    kUnknown, // A7 基数
    kUnknown, // A8 复合
    kUnknown  // 9 AUTO
};

} // namespace

const Info& Catalog::info(Algo id) {
    const int index = static_cast<int>(id) - 1;
    if (index < 0 || index >= static_cast<int>(sizeof(kTable) / sizeof(kTable[0]))) {
        return kUnknown;
    }
    return kTable[index];
}

const wchar_t* Catalog::codeLine(Algo id, int line) {
    if (line < 0 || line >= 6) {
        return L"";
    }
    const wchar_t* text = info(id).code[line];
    return text != nullptr ? text : L"";
}

bool Catalog::guaranteed(Algo id) {
    return info(id).stable;
}
