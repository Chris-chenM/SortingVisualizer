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

    // 菜单用：读一整行（去掉行尾 \r），读到 EOF 返回空串
    std::string readLine();
    // 上一次 readLine 是否遇到了输入结束（EOF）
    bool inputEof() const { return eof_; }
    // 播放用：无按键立即返回空；方向键等扩展键整体消费掉
    std::optional<int> pollKey();
    // 输出是不是真正的控制台（重定向/管道时为 false，播放时不等待按键）
    bool interactive() const;

    // 拼出一帧完整画面，不直接输出；present 负责真正写屏幕
    std::wstring format(const Step& step, const Items& a, const Stats& stats,
                        const Playback& pb) const;

private:
    // 显示宽度：汉字和全角符号算 2 列，其余算 1 列
    static int textWidth(const std::wstring& s);
    // 按显示宽度右补空格 / 居中
    static std::wstring padRight(const std::wstring& s, int width);
    static std::wstring padCenter(const std::wstring& s, int width);
    static std::wstring spaces(int count);

    unsigned int oldOutput_{0}; // 原输出代码页
    unsigned int oldInput_{0};  // 原输入代码页
    bool cursorVisible_{true};  // 原光标可见性
    bool eof_{false};           // 输入是否已到 EOF
};
