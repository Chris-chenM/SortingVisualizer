#pragma once

#include <string>

#include "Types.h"

// 封装 Windows 控制台。菜单和播放器通过它读取鼠标、测量窗口和显示画面。
class Console {
public:
    struct Size {
        int cols{0};
        int rows{0};
    };

    Console();
    ~Console();

    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

    Size measure() const;  // 获取可见窗口的列数和行数

    void present(const std::wstring& screen) const;  // 把排好版的整屏文字一次性写出

    struct Point { int x, y; };
    Point click() const;  // 菜单停在当前页，等待点击或窗口变化
    bool color() const { return color_; }
    static int textWidth(const std::wstring& s);  // 估算文字占用的字符格数

    // 进入应用时开启鼠标输入，离开时恢复输入设置。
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

    static constexpr int sliderEvent = 0x10000;  // 滑块事件码减去该值可得到倍速的十倍
    static int buttonKey(int x, int y, Size size, bool done = false);  // 把控制栏坐标转换为播放命令
    std::optional<int> pollKey(bool done = false);  // 动画每帧检查输入，没有操作时立即返回
    bool interactive() const;  // 判断输入和输出是否都连接到控制台

    // format 读取当前窗口参数，formatFrame 按指定尺寸排版，最后由 present 写屏。
    std::wstring format(const Step& step, const Items& a, const Stats& stats,
                        const Playback& pb) const;

    static std::wstring formatFrame(const Step& step, const Items& a, const Stats& stats,
                                    const Playback& pb, Size size, bool color);

private:
    bool draggingSpeed_{};  // 只有先按住滑块，移动鼠标才会调速
    // 绘制可见范围内的横条，并突出本帧涉及的下标。
    static std::wstring drawBars(const Step& step, const Items& a, const Playback& pb,
                                 int first, int count, int visible, int cols, bool color);
    static std::wstring highlight(const std::wstring& text);  // 为源码中的关键字、数字等着色
    static int trackWidth(int cols);
    unsigned long outputMode_{};
    bool color_{};
    static std::wstring padRight(const std::wstring& s, int width);
    static std::wstring spaces(int count);

    // 保存原始代码页和光标状态，退出程序时恢复。
    unsigned int oldOutput_{0};
    unsigned int oldInput_{0};
    bool cursorVisible_{true};
};
