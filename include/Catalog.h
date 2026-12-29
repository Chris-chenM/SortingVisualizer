#pragma once  // 同一编译单元只包含本头文件一次

#include "Types.h"  // 引入各模块共用的记录和配置类型

// 一个算法的全部元数据：界面、校验、排名都从这里读，避免各写一份字符串
struct Info {  // 一条算法目录信息
    const wchar_t* title;      // 例如 L"A1 冒泡"
    const wchar_t* typical;    // 典型时间复杂度
    const wchar_t* space;      // 辅助空间
    bool stable;               // 是否理论稳定
    int staticLoops;           // 静态循环嵌套层数
    const wchar_t* function;  // 保存实现函数的名称，用于定位源码
};  // 结束Info 类型定义

class Catalog {  // 按算法编号提供元数据和源码
public:  // 以下接口可由类外调用
    // 按编号取元数据；越界编号返回占位条目，不抛异常
    static const Info& info(Algo id);  // 返回目录中的只读条目，无需复制

    struct SourceLine {  // 将展示文字和真实行号一起保存
        int number;  // 在 Algorithms.cpp 中的行号
        std::wstring text;  // 去掉行尾注释后的显示内容
    };  // 结束SourceLine 类型定义
    static const std::vector<SourceLine>& source(Algo id);  // 按编号读取该算法及辅助函数的源码

    // 该算法是否承诺稳定（供 Verifier 使用）
    static bool guaranteed(Algo id);  // 查询该算法是否保证同键保序
};  // 结束Catalog 类型定义
