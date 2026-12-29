#include "Player.h"  // 引入动画播放器

#include "Console.h"  // 引入控制台绘图与输入接口

#include <chrono>  // 引入时钟和时间单位
#include <algorithm>  // 引入查找、比较和范围处理等标准算法
#include <thread>  // 引入线程与休眠操作

Player::Player(Console& io) : io_(io) {}  // 用初始化列表把成员引用绑定到传入的控制台

void Player::begin(const Items& original) {  // 为一轮新动画做准备
    state_ = Playback{};  // 恢复默认倍速并清空旧等级
    // 写回过程中某些值会暂时消失，整次播放共用初始样本的刻度。
    auto& levels = state_.levels;  // 引用等级表，下面的插入直接修改播放器状态
    for (const auto& item : original) {  // 逐个处理原始关键字
        auto pos = levels.begin();  // 从最低等级开始找位置
        while (pos != levels.end() && *pos < item.key) ++pos;  // 停在首个不小于当前值的元素处
        if (pos == levels.end() || *pos != item.key) levels.insert(pos, item.key);  // 只插入新值，保证相等的数具有相同柱高
    }  // 结束遍历循环
    state_.paused = io_.interactive();  // 交互窗口先暂停，非交互运行无需等待
}  // 结束Player::begin 函数

void Player::setSpeed(int tenths) {  // 倍速参数以十分之一倍为单位
    state_.speedTenths = std::clamp(tenths, 5, 20);  // 把倍速限制在 0.5 到 2.0 倍
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());  // 从当前帧开始时刻重新计算截止时间
}  // 结束Player::setSpeed 函数

void Player::handle(int key) {  // 处理一个输入事件
    if (key >= Console::sliderEvent) {  // 滑块事件的编号高于普通按键
        setSpeed(key - Console::sliderEvent);  // 减去事件基值得到目标倍速
        return;  // 提前结束本次函数调用
    }  // 结束条件分支
    switch (key) {  // 按字符选择播放命令
    case 'p':  // 小写 p 与大写 P 共用处理逻辑
    case 'P':  // 大写 P 也表示暂停
        state_.paused = true;  // 强制暂停，重复按仍然暂停
        break;  // 结束当前循环或分支选择
    case ' ':  // 空格键切换播放状态
        state_.paused = !state_.paused;  // 将暂停标志取反
        if (!state_.paused) {  // 仅在恢复播放时重新计时
            frameStart_ = std::chrono::steady_clock::now();  // 以恢复播放的时刻为新起点
            deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());  // 让当前帧按设置的时长继续显示
        }  // 结束条件分支
        break;  // 结束当前循环或分支选择
    case 'b':  // 小写 b 与大写 B 都可取消
    case 'B':  // 大写 B 同样进入取消分支
        throw Cancelled{};  // 通过异常退出多层排序调用，由 Runner 接住
    case '+':  // 加号对应加速
    case '=':  // 等号键也可加速
        setSpeed(state_.speedTenths + 1);  // 加快 0.1 倍
        break;  // 结束当前循环或分支选择
    case '-':  // 减号对应减速
    case '_':  // 下划线也可减速
        setSpeed(state_.speedTenths - 1);  // 减慢 0.1 倍
        break;  // 结束当前循环或分支选择
    }  // 结束分支选择
}  // 结束Player::handle 函数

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
            if (done) {  // 完成后只处理返回操作
                if (*key == 'b') return;  // 结束完成帧，正常回到调用方
            } else {  // 上面的条件不成立时走这里
                handle(*key);  // 普通帧允许暂停、调速或取消
            }  // 结束备选分支
        } else {  // 上面的条件不成立时走这里
            std::this_thread::sleep_for(std::chrono::milliseconds(10));  // 没有输入时休眠 10 毫秒，避免空转占用 CPU
        }  // 结束备选分支
        const auto next = io_.measure();  // 检查用户是否调整了窗口
        bool controlsChanged = paused != state_.paused || speed != state_.speedTenths;  // 比较前后状态判断控制栏是否变化
        bool resized = size.cols != next.cols || size.rows != next.rows;  // 任一维度变化都需要重新排版
        if (controlsChanged || resized) {  // 只有显示内容变化时才重画
            size = next;  // 更新已知的窗口尺寸
            io_.present(io_.format(step, a, stats, state_));  // 使用同一次排序动作重画，统计值不会增加
        }  // 结束条件分支
    }  // 结束循环
}  // 结束Player::onStep 函数
