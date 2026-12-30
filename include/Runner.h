#pragma once 

#include "Algorithms.h" 
#include "Types.h"  
#include "Verifier.h"  

// 播放
class Runner {  
public:  
    RunResult animate(const Sample& sample, const RunConfig& cfg, IStepSink& sink);  // 接收原始样本、算法配置和动作接收者，返回整次结果

private:  
    Algorithms algorithms_;  // 调用具体排序算法
    Verifier verifier_;  // 核对排序后的记录
};  
