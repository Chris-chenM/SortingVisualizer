#pragma once  // 同一编译单元只包含本头文件一次

#include <chrono>  // 引入时钟和时间单位

#include "Types.h"  // 引入各模块共用的记录和配置类型

class Console;  // 前置声明，持有引用时不必在此展开整个控制台类

// 播放器：把 Ops 发来的每一步变成一帧画面，并处理即时按键。
// 派生类播放器
class Player : public IStepSink {  // 实现动作接收接口，让排序过程能够驱动播放器
public:  // 以下接口可由类外调用
    explicit Player(Console& io);  // 显式构造，必须提供控制台对象

    void begin(const Items& original);  // 开始演示前建立柱高等级

    // IStepSink 接口：收到一帧动作就画出来，并按当前状态等待放行
    void onStep(const Step& step, const Items& a, const Stats& stats) override;  // 重写接口方法，每收到一次动作就处理一帧

    // 播放中的即时按键（也可由外部直接调用）
    void handle(int key);  // 把按键或滑块事件转换为播放操作

    const Playback& state() const { return state_; }  // 提供只读的播放状态，供外部检查

private:  // 以下成员只供类内部使用
    void setSpeed(int tenths);  // 调整倍速并更新当前帧截止时间

    Console& io_;  // 借用外部控制台
    Playback state_;  // 保存暂停状态、倍速和数值等级
    std::chrono::steady_clock::time_point frameStart_{};  // 当前帧开始的时间点
    std::chrono::steady_clock::time_point deadline_{};  // 正常播放时可以切换到下一帧的时间点
};  // 结束Player 类型定义
