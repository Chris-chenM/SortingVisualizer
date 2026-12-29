#pragma once 

#include "Types.h"  
// 排序结果校验器
class Verifier {  
public:  
    // 排序之前的原始数据、	排序之后的工作数组、当前算法是否承诺稳定
    Check verify(const Items& original, const Items& output, bool guaranteed) const; 
};  
