#pragma once

#include <string>

#include "Types.h"

// 终端初始化与整屏刷新：构造时把代码页切到 UTF-8、隐藏光标，析构时恢复。
// 只在 .cpp 里包含 <windows.h>，头文件里不暴露任何 Windows 类型。
class Console {
public:
    struct Size {
        int cols{0};
        int rows{0};
    };

    Console();
    ~Console();

    // 禁止复制：否则会重复切换、重复恢复代码页和光标
    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

    // 当前窗口的可显示宽高（按窗口区域算，不是缓冲区大小）
    Size measure() const;

    // 把一整帧写到左上角；调用方负责每行等宽并用空格擦掉旧内容
    void present(const std::wstring& screen) const;

    struct Point { int x, y; };
    Point click() const;
    bool color() const { return color_; }
    static int textWidth(const std::wstring& s);
    class PlaybackInput {
    public:
        PlaybackInput();
        ~PlaybackInput();
        PlaybackInput(const PlaybackInput&) = delete;
        PlaybackInput& operator=(const PlaybackInput&) = delete;
    private:
        unsigned long original_{};
        bool changed_{};
    };
    static constexpr int sliderEvent = 0x10000; // 与键盘字符区分
    static int buttonKey(int x, int y, Size size, bool done = false);
    std::optional<int> pollKey(bool done = false);
    // 输出是不是真正的控制台（重定向/管道时为 false，播放时不等待按键）
    bool interactive() const;

    // 拼出一帧完整画面，不直接输出；present 负责真正写屏幕
    std::wstring format(const Step& step, const Items& a, const Stats& stats,
                        const Playback& pb) const;

    static std::wstring formatFrame(const Step& step, const Items& a, const Stats& stats,
                                    const Playback& pb, Size size, bool color);

private:
    bool draggingSpeed_{};
    static std::wstring highlight(const std::wstring& text);
    static int trackWidth(int cols);
    unsigned long outputMode_{};
    bool color_{};
    // 按显示宽度右补空格 / 居中
    static std::wstring padRight(const std::wstring& s, int width);
    static std::wstring padCenter(const std::wstring& s, int width);
    static std::wstring spaces(int count);

    unsigned int oldOutput_{0}; // 原输出代码页
    unsigned int oldInput_{0};  // 原输入代码页
    bool cursorVisible_{true};  // 原光标可见性
};
