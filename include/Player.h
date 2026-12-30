#pragma once  

#include <chrono>  

#include "Types.h"  

class Console;  
// 播放器：把 Ops 发来的每一步变成一帧画面
// 派生类播放器
class Player : public IStepSink {  // 实现动作接收接口，让排序过程能够驱动播放器
public:  
    // explicit 表示禁止隐式类型转换，必须明确地调用构造函数
    explicit Player(Console& io);  // 显式构造，必须提供控制台对象

    void begin(const Items& original);  // 开始演示前建立柱高等级

    // IStepSink 接口：收到一帧动作就画出来，并按当前状态等待放行
    void onStep(const Step& step, const Items& a, const Stats& stats) override;  // 重写接口方法，每收到一次动作就处理一帧

    void handle(int key);  // 把按钮或滑块事件转换为播放操作

    const Playback& state() const { return state_; }  // 提供只读的播放状态，供外部检查

private:  
    void setSpeed(int tenths);  // 调整倍速并更新当前帧截止时间

    Console& io_;  // 借用外部控制台
    Playback state_;  // 保存暂停状态、倍速和数值等级
    std::chrono::steady_clock::time_point frameStart_{};  // 当前帧开始的时间点
    std::chrono::steady_clock::time_point deadline_{};  // 正常播放时可以切换到下一帧的时间点
};  
