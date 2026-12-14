#include "Console.h"

#include <windows.h>

Console::Console() {
    // 记下原来的代码页和光标状态，退出时还原，避免影响调用者的终端
    oldOutput_ = GetConsoleOutputCP();
    oldInput_ = GetConsoleCP();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci{};
    if (GetConsoleCursorInfo(out, &ci)) {
        cursorVisible_ = ci.bVisible != FALSE;
        ci.bVisible = FALSE;
        SetConsoleCursorInfo(out, &ci);
    }
}

Console::~Console() {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci{};
    if (GetConsoleCursorInfo(out, &ci)) {
        ci.bVisible = cursorVisible_ ? TRUE : FALSE;
        SetConsoleCursorInfo(out, &ci);
    }

    if (oldOutput_ != 0) {
        SetConsoleOutputCP(oldOutput_);
    }
    if (oldInput_ != 0) {
        SetConsoleCP(oldInput_);
    }
}

Console::Size Console::measure() const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(out, &csbi)) {
        return Size{80, 25}; // 没有控制台时给一个保守的默认值
    }
    return Size{csbi.srWindow.Right - csbi.srWindow.Left + 1,
                csbi.srWindow.Bottom - csbi.srWindow.Top + 1};
}

void Console::present(const std::wstring& screen) {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    const COORD origin{0, 0};
    SetConsoleCursorPosition(out, origin);

    DWORD written = 0;
    WriteConsoleW(out, screen.c_str(), static_cast<DWORD>(screen.size()), &written, nullptr);
}
