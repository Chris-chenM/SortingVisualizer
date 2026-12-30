#include "Player.h"  

#include "Console.h" 

#include <chrono>  
#include <algorithm>  
#include <thread>  

Player::Player(Console& io) : io_(io) {}  

// 动画初始化
void Player::begin(const Items& original) { 
    state_ = Playback{};  
    auto& levels = state_.levels;  
    for (const auto& item : original) {  
        auto pos = levels.begin();  // 从最低等级开始找位置
        while (pos != levels.end() && *pos < item.key) ++pos;  // 停在首个不小于当前值的元素处
        if (pos == levels.end() || *pos != item.key) levels.insert(pos, item.key);  // 只插入新值，保证相等的数具有相同柱高
    } 
    state_.paused = io_.interactive();  
}  

// 速率设置
void Player::setSpeed(int tenths) { 
    state_.speedTenths = std::clamp(tenths, 5, 20);  
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());  // 从当前帧开始时刻重新计算截止时间
} 

void Player::handle(int key) {  // 处理一个输入事件
    if (key >= Console::sliderEvent) {  // 滑块事件的编号高于按钮事件
        setSpeed(key - Console::sliderEvent);  // 减去事件基值得到目标倍速
        return;  // 提前结束本次函数调用
    } 
    if (key == 'b') throw Cancelled{};  // 点击返回，中断当前演示
    if (key == ' ') {  // 点击开始或暂停
        state_.paused = !state_.paused;
        if (!state_.paused) {
            frameStart_ = std::chrono::steady_clock::now();
            deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());
        }
    }
}  

// 画一帧，然后处理输入。暂停时留在本帧，完成后一直等到点击返回。
void Player::onStep(const Step& step, const Items& a, const Stats& stats) {  // 排序同步调用此函数，返回后才继续下一步
    frameStart_ = std::chrono::steady_clock::now();  // 用单调时钟记录当前帧开始时刻
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());  // 根据倍速确定本帧结束时间
    const bool done = step.action == Action::Done;  // 完成帧需要等待用户返回
    auto size = io_.measure();  // 记住绘制时的窗口尺寸
    io_.present(io_.format(step, a, stats, state_));  // 先拼出画面字符串，再写入控制台
    if (!io_.interactive()) return;  // 非交互模式画完即可继续

    while (done || state_.paused || std::chrono::steady_clock::now() < deadline_) {  // 已完成、暂停中或尚未到时，都停留在本帧
        const bool paused = state_.paused;  // 保留处理输入前的暂停状态
        const int speed = state_.speedTenths;  // 保留调整前的速度
        if (const auto key = io_.pollKey(done)) {  // 有输入值才进入处理分支
            if (done) {  
                if (*key == 'b') return;  // 结束完成帧，正常回到调用方
            } else {  
                handle(*key);  // 普通帧允许暂停、调速或取消
            }  
        } else {  
            std::this_thread::sleep_for(std::chrono::milliseconds(10));  // 没有输入时休眠 10 毫秒，避免空转占用 CPU
        } 
        const auto next = io_.measure();  // 检查用户是否调整了窗口
        bool controlsChanged = paused != state_.paused || speed != state_.speedTenths;  // 比较前后状态判断控制栏是否变化
        bool resized = size.cols != next.cols || size.rows != next.rows;  // 任一维度变化都需要重新排版
        if (controlsChanged || resized) {  // 只有显示内容变化时才重画
            size = next;  // 更新已知的窗口尺寸
            io_.present(io_.format(step, a, stats, state_));  // 使用同一次排序动作重画，统计值不会增加
        } 
    }  
}  
