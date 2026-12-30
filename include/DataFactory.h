#pragma once  
#include "Types.h"  

// 样本的参数
struct GenerateOptions {  
    int size{15};  // 默认生成十五项
    int distribution{1};  // 一号表示随机分布
    int low{-99};  // 默认允许的最小关键字
    int high{99};  // 默认允许的最大关键字
    long long seed{42};  // 固定种子便于重复生成相同输入
    int percent{90};  // 大量重复模式默认目标为百分之九十
};  

class DataFactory {  // 不需要创建对象即可调用的样本工具
public: 
    static std::wstring validate(const GenerateOptions& g, bool comparison);  // 检查参数，空字符串表示合法
    static Sample make(const GenerateOptions& g, bool comparison);  // 根据参数生成原始数据
};  
