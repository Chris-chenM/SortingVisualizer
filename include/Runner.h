#pragma once

#include "Algorithms.h"
#include "Types.h"
#include "Verifier.h"

// 一次播放的组织者：复制原件、发初始帧、跑算法、校验、发完成帧
class Runner {
public:
    RunResult animate(const Sample& sample, const RunConfig& cfg, IStepSink& sink);

private:
    Algorithms algorithms_;
    Verifier verifier_;
};
