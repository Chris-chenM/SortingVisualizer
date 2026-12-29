#pragma once  // 同一编译单元只包含本头文件一次

#include "Algorithms.h"  // 引入排序算法类
#include "Types.h"  // 引入各模块共用的记录和配置类型
#include "Verifier.h"  // 引入结果校验接口

// 一次播放的组织者：复制原件、发初始帧、跑算法、校验、发完成帧
class Runner {  // 组织一次可视化演示
public:  // 以下接口可由类外调用
    RunResult animate(const Sample& sample, const RunConfig& cfg, IStepSink& sink);  // 接收原始样本、算法配置和动作接收者，返回整次结果

private:  // 以下成员只供类内部使用
    Algorithms algorithms_;  // 调用具体排序算法
    Verifier verifier_;  // 核对排序后的记录
};  // 结束Runner 类型定义
