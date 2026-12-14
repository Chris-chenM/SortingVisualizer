#pragma once

#include <chrono>

#include "Types.h"

class Console;

// 播放器：把 Ops 发来的每一步变成一帧画面，并处理即时按键。
class Player : public IStepSink {
public:
    explicit Player(Console& io);

    // 每次播放开始：清空标记、进入暂停状态
    void begin(const RunConfig& cfg, int n);

    // IStepSink 接口：收到一帧动作就画出来，并按当前状态等待放行
    void onStep(const Step& step, const Items& a, const Stats& stats) override;

    // 播放中的即时按键（也可由外部直接调用）
    void handle(int key);

    int speedMs() const { return state_.speedMs; }

private:
    // 只给主数组上的下标打标记
    void markSlot(const Ref& r, char mark);
    void handleKey(int key);
    void changeSpeed(bool faster);

    Console& io_;
    Playback state_;
    bool stepRequested_{false}; // 暂停时按 N：放行下一帧
    std::chrono::steady_clock::time_point frameStart_{};
    std::chrono::steady_clock::time_point deadline_{};
};
