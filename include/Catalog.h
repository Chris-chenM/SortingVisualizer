#pragma once

#include "Types.h"

// 一个算法的全部元数据：界面、校验、排名都从这里读，避免各写一份字符串
struct Info {
    const wchar_t* title;      // 例如 L"A1 冒泡"
    const wchar_t* typical;    // 典型时间复杂度
    const wchar_t* space;      // 辅助空间
    bool stable;               // 是否理论稳定
    int staticLoops;           // 静态循环嵌套层数
    const wchar_t* function;
};

class Catalog {
public:
    // 按编号取元数据；越界编号返回占位条目，不抛异常
    static const Info& info(Algo id);

    struct SourceLine {
        int number;
        std::wstring text;
    };
    static const std::vector<SourceLine>& source(Algo id);

    // 该算法是否承诺稳定（供 Verifier 使用）
    static bool guaranteed(Algo id);
};
