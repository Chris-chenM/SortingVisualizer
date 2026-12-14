#pragma once

#include "Types.h"

class Console;

// 播放器：Ops 每发来一步，就更新标记并重画一帧。
// 播放控制（暂停、单步、调速）在 D05 接入，这里先保证画面顺序正确。
class Player : public IStepSink {
public:
    explicit Player(Console& io);

    // 每次播放开始：清空标记、复位暂停和速度
    void begin(const RunConfig& cfg, int n);

    // IStepSink 接口：收到一帧动作就画出来
    void onStep(const Step& step, const Items& a, const Stats& stats) override;

    // 播放中的即时按键：D05 实现，先留空壳
    void handle(int key);

    int speedMs() const { return state_.speedMs; }

private:
    // 只给主数组上的下标打标记
    void markSlot(const Ref& r, char mark);

    Console& io_;
    Playback state_;
};
