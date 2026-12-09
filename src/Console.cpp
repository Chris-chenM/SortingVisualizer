#include "Console.h"

#include <windows.h>

Console::Console() {
    // 记下原来的代码页，退出时还原，避免影响调用者的终端
    oldOutput_ = GetConsoleOutputCP();
    oldInput_ = GetConsoleCP();

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

Console::~Console() {
    if (oldOutput_ != 0) {
        SetConsoleOutputCP(oldOutput_);
    }
    if (oldInput_ != 0) {
        SetConsoleCP(oldInput_);
    }
}
