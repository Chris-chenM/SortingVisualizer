#pragma once  // 同一编译单元只包含本头文件一次

#include "Types.h"  // 引入各模块共用的记录和配置类型
// 排序结果校验器
class Verifier {  // 集中检查输出是否符合排序要求
public:  // 以下接口可由类外调用
    // 排序之前的原始数据、	排序之后的工作数组、当前算法是否承诺稳定
    Check verify(const Items& original, const Items& output, bool guaranteed) const;  // 只读检查两份数组，稳定性承诺决定同键失序是否判错
};  // 结束Verifier 类型定义
