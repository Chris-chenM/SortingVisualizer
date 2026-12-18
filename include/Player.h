#pragma once

#include <chrono>

#include "Types.h"

class Console;

// 播放器：把 Ops 发来的每一步变成一帧画面，并处理即时按键。
class Player : public IStepSink {
public:
    explicit Player(Console& io);

    void begin(const Items& original);

    // IStepSink 接口：收到一帧动作就画出来，并按当前状态等待放行
    void onStep(const Step& step, const Items& a, const Stats& stats) override;

    // 播放中的即时按键（也可由外部直接调用）
    void handle(int key);

    const Playback& state() const { return state_; }

private:
    void setSpeed(int tenths);

    Console& io_;
    Playback state_;
    std::chrono::steady_clock::time_point frameStart_{};
    std::chrono::steady_clock::time_point deadline_{};
};
