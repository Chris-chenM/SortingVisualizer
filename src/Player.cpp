#include "Player.h"

#include "Console.h"

#include <algorithm>
#include <chrono>
#include <thread>

Player::Player(Console& io) : io_(io) {}

void Player::begin(const RunConfig& cfg, int n) {
    (void)cfg;
    // 交互终端里进入即暂停；重定向（留证据/自动化）时自动播放
    state_.paused = io_.interactive();
    state_.speedMs = 150;  // 中速：慢 500 / 中 150 / 快 30
    state_.marks.assign(static_cast<std::size_t>(n), '.');
    stepRequested_ = false;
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

void Player::changeSpeed(bool faster) {
    if (faster) {
        state_.speedMs = (state_.speedMs == 500) ? 150 : (state_.speedMs == 150 ? 30 : 30);
    } else {
        state_.speedMs = (state_.speedMs == 30) ? 150 : (state_.speedMs == 150 ? 500 : 500);
    }
    // 调速后用当前帧起点重新计算截止时间
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.speedMs);
}

void Player::handle(int key) {
    handleKey(key);
}

void Player::handleKey(int key) {
    switch (key) {
    case ' ':
        state_.paused = !state_.paused;
        if (!state_.paused) {
            // 恢复播放：从当前时刻重新等一档
            deadline_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(state_.speedMs);
        }
        break;
    case 'n':
    case 'N':
        if (state_.paused) {
            stepRequested_ = true;
        }
        break;
    case 'b':
    case 'B':
        throw Cancelled{};
    case '+':
    case '=':
        changeSpeed(true);
        break;
    case '-':
    case '_':
        changeSpeed(false);
        break;
    default:
        break;
    }
}

void Player::onStep(const Step& step, const Items& a, const Stats& stats) {
    if (state_.marks.size() != a.size()) {
        state_.marks.assign(a.size(), '.');
    }

    // 每帧先清掉上一帧的高亮
    std::fill(state_.marks.begin(), state_.marks.end(), '.');

    switch (step.action) {
    case Action::Done:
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
        break;
    case Action::Fixed:
        // 前缀范围标成已就位
        for (int i = step.lo < 0 ? 0 : step.lo;
             i < step.hi && static_cast<std::size_t>(i) < state_.marks.size(); ++i) {
            state_.marks[static_cast<std::size_t>(i)] = '!';
        }
        break;
    case Action::Local:
        // 前缀范围标成局部有序
        for (int i = step.lo < 0 ? 0 : step.lo;
             i < step.hi && static_cast<std::size_t>(i) < state_.marks.size(); ++i) {
            state_.marks[static_cast<std::size_t>(i)] = '~';
        }
        break;
    default:
        break;
    }

    frameStart_ = std::chrono::steady_clock::now();
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.speedMs);
    io_.present(io_.format(step, a, stats, state_));

    // 输出不是控制台（重定向、留证据）时不等待按键
    if (!io_.interactive()) {
        return;
    }

    if (step.action == Action::Done) {
        // 末帧停住，等 Enter 才返回；B 仍可取消
        for (;;) {
            while (const auto key = io_.pollKey()) {
                if (*key == '\r' || *key == '\n') {
                    return;
                }
                if (*key == 'b' || *key == 'B') {
                    throw Cancelled{};
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    // 一般帧：暂停时等 N / Space / B；播放时等到截止时间
    for (;;) {
        while (const auto key = io_.pollKey()) {
            handleKey(*key);
        }

        if (state_.paused) {
            if (stepRequested_) {
                stepRequested_ = false;
                return;
            }
        } else if (std::chrono::steady_clock::now() >= deadline_) {
            return;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
