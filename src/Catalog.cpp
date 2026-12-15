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
    // A2 直接插入：稳定，暂存键不计记录槽
    {L"A2 插入", L"O(n²)", L"O(1)", true, 2,
     {L"暂存 key = a[i]", L"比较 key 与 a[j]", L"若 a[j] 较大则右移", L"写回 key 到 a[j+1]", nullptr, nullptr}},
    // A3 直接选择：不稳定，远距交换可跨过同键
    {L"A3 选择", L"O(n²)", L"O(1)", false, 2,
     {L"本轮最小值位置 min = i", L"比较 a[j] 与 a[min]", L"若更小则更新 min", L"把 min 换到 i", nullptr, nullptr}},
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
