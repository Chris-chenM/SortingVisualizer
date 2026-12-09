#include "Console.h"

#include <windows.h> // Windows 头只在这里出现，符合项目的包含约定

Console::Console() {
    // 先记下原来的代码页（通常是 936），退出时还原，避免影响调用者的终端
    oldOutput_ = GetConsoleOutputCP();
    oldInput_ = GetConsoleCP();

    // 输出切 UTF-8：std::cout 写出的 UTF-8 字节不再被按 GBK 解释
    SetConsoleOutputCP(CP_UTF8);
    // 输入也切：后面用 getline 读中文菜单输入时不会乱码
    SetConsoleCP(CP_UTF8);
}

Console::~Console() {
    // 返回 0 表示没有控制台（输出被重定向到文件或管道），此时不需要恢复
    if (oldOutput_ != 0) {
        SetConsoleOutputCP(oldOutput_);
    }
    if (oldInput_ != 0) {
        SetConsoleCP(oldInput_);
    }
}
