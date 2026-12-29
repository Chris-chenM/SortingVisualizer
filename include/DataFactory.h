#pragma once  // 同一编译单元只包含本头文件一次
#include "Types.h"  // 引入各模块共用的记录和配置类型

struct GenerateOptions {  // 集中保存生成样本的参数
    int size{15};  // 默认生成十五项
    int distribution{1};  // 一号表示随机分布
    int low{-99};  // 默认允许的最小关键字
    int high{99};  // 默认允许的最大关键字
    long long seed{42};  // 固定种子便于重复生成相同输入
    int percent{90};  // 大量重复模式默认目标为百分之九十
};  // 结束GenerateOptions 类型定义

class DataFactory {  // 不需要创建对象即可调用的样本工具
public:  // 以下接口可由类外调用
    static std::wstring validate(const GenerateOptions& g, bool comparison);  // 检查参数，空字符串表示合法
    static Sample make(const GenerateOptions& g, bool comparison, Count id);  // 根据参数和样本编号生成原始数据
    static std::wstring summary(const Sample& sample);  // 汇总实际重复率并预览部分内容
};  // 结束DataFactory 类型定义
