#include "Player.h"

#include "Console.h"

#include <chrono>
#include <algorithm>
#include <thread>

Player::Player(Console& io) : io_(io) {}

void Player::begin(const Items& original) {
    state_ = Playback{};
    // 写回过程中某些值会暂时消失，整次播放共用初始样本的刻度。
    auto& levels = state_.levels;
    for (const auto& item : original) {
        auto pos = levels.begin();
        while (pos != levels.end() && *pos < item.key) ++pos;
        if (pos == levels.end() || *pos != item.key) levels.insert(pos, item.key);
    }
    state_.paused = io_.interactive();
}

void Player::setSpeed(int tenths) {
    state_.speedTenths = std::clamp(tenths, 5, 20);
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());
}

void Player::handle(int key) {
    if (key >= Console::sliderEvent) {
        setSpeed(key - Console::sliderEvent);
        return;
    }
    switch (key) {
    case 'p':
    case 'P':
        state_.paused = true;
        break;
    case ' ':
        state_.paused = !state_.paused;
        if (!state_.paused) {
            frameStart_ = std::chrono::steady_clock::now();
            deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());
        }
        break;
    case 'b':
    case 'B':
        throw Cancelled{};
    case '+':
    case '=':
        setSpeed(state_.speedTenths + 1);
        break;
    case '-':
    case '_':
        setSpeed(state_.speedTenths - 1);
        break;
    }
}

// 三类数据传递给播放器
void Player::onStep(const Step& step, const Items& a, const Stats& stats) {
    frameStart_ = std::chrono::steady_clock::now();
    deadline_ = frameStart_ + std::chrono::milliseconds(state_.delayMs());
    const bool done = step.action == Action::Done;
    auto size = io_.measure();
    io_.present(io_.format(step, a, stats, state_));
    if (!io_.interactive()) return;

    while (done || state_.paused || std::chrono::steady_clock::now() < deadline_) {
        const bool paused = state_.paused;
        const int speed = state_.speedTenths;
        if (const auto key = io_.pollKey(done)) {
            if (done) {
                if (*key == 'b') return;
            } else {
                handle(*key);
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        const auto next = io_.measure();
        if (paused != state_.paused || speed != state_.speedTenths ||
            size.cols != next.cols || size.rows != next.rows) {
            size = next;
            io_.present(io_.format(step, a, stats, state_));
        }
    }
}
