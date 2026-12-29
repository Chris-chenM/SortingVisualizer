#pragma once  

#include "Types.h" 

// 一个算法的全部元数据：界面、校验、排名都从这里读
struct Info { 
    const wchar_t* title;      // 例如 L"A1 冒泡"
    const wchar_t* typical;    // 典型时间复杂度
    const wchar_t* space;      // 辅助空间
    bool stable;               // 是否理论稳定
    int staticLoops;           // 静态循环嵌套层数
    const wchar_t* function;  // 保存实现函数的名称
};  

// 按算法编号提供元数据和源码
class Catalog {  
public:  
    static const Info& info(Algo id);  // 返回目录中的只读条目

    // 将展示文字和真实行号一起保存
    struct SourceLine {  
        int number;  // 在 Algorithms.cpp 中的行号
        std::wstring text; 
    };  
    static const std::vector<SourceLine>& source(Algo id);  // 按编号读取该算法及辅助函数的源码

    // 是否承诺稳定
    static bool guaranteed(Algo id);  // 查询该算法是否保证同键保序
};  
