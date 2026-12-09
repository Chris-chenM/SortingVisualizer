#pragma once

// 终端初始化：构造时把控制台输入/输出代码页切到 UTF-8，析构时恢复原值。
// 这样程序输出 UTF-8 字符串时，控制台不会按 GBK 解释成乱码。
// 注意：这里不包含 <windows.h>，只用 unsigned int 表示代码页，
// 让所有包含本头文件的翻译单元不必看到 Windows 的类型。
class Console {
public:
    Console();  // 构造：记录原代码页，切到 UTF-8
    ~Console(); // 析构：恢复原代码页

    // 禁止复制：否则会重复切换、重复恢复，代码页状态会乱
    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

private:
    unsigned int oldOutput_{0}; // 原输出代码页（UINT 就是 unsigned int）
    unsigned int oldInput_{0};  // 原输入代码页
};
