#include "Player.h"

#include "Console.h"

#include <algorithm>
#include <chrono>
#include <thread>

Player::Player(Console& io) : io_(io) {}

void Player::begin(const RunConfig& cfg, int n) {
    (void)cfg;
    // D04 是自动播放；D05 接入 Space/N 后，这里改为 true（进入即暂停）
    state_.paused = false;
    state_.speedMs = 150; // 中速，D05 再从用户设置读
    state_.marks.assign(static_cast<std::size_t>(n), '.');
}

void Player::markSlot(const Ref& r, char mark) {
    if (r.area != Area::Main) {
        return;
    }
    if (r.index < 0 || static_cast<std::size_t>(r.index) >= state_.marks.size()) {
        return;
    }
    state_.marks[static_cast<std::size_t>(r.index)] = mark;
}

void Player::onStep(const Step& step, const Items& a, const Stats& stats) {
    // 长度变化（换样本）时重建标记，避免越界
    if (state_.marks.size() != a.size()) {
        state_.marks.assign(a.size(), '.');
    }

    // 每帧先清掉上一帧的高亮
    std::fill(state_.marks.begin(), state_.marks.end(), '.');

    switch (step.action) {
    case Action::Done:
        // 完成帧：所有位置标成就位
        std::fill(state_.marks.begin(), state_.marks.end(), '!');
        break;
    case Action::Compare:
        markSlot(step.left, '?');
        markSlot(step.right, '?');
        break;
    case Action::Swap:
        markSlot(step.left, 'X');
        markSlot(step.right, 'X');
        break;
    case Action::Write:
        markSlot(step.left, 'W');
        break;
    case Action::Temp:
        // 临时槽的显示后面再接
        break;
    case Action::Fixed:
        markSlot(step.left, '!');
        break;
    default:
        break;
    }

    io_.present(io_.format(step, a, stats, state_));

    // 每个可见动作停留一下；D05 再换成可暂停/可调速的等待循环
    std::this_thread::sleep_for(std::chrono::milliseconds(state_.speedMs));
}

void Player::handle(int key) {
    (void)key; // D05 再处理 Space / N / B / + / -
}
