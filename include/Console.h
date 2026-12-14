#pragma once

#include <string>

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
    void present(const std::wstring& screen);

private:
    unsigned int oldOutput_{0};   // 原输出代码页
    unsigned int oldInput_{0};    // 原输入代码页
    bool cursorVisible_{true};    // 原光标可见性
};
