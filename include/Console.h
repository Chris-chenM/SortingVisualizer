#pragma once

// 终端初始化：构造时把控制台输入/输出代码页切到 UTF-8，析构时恢复原值。
// 这样程序输出 UTF-8 字符串时，控制台不会按 GBK 解释成乱码。
class Console {
public:
    Console();
    ~Console();

    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

private:
    unsigned int oldOutput_{0};
    unsigned int oldInput_{0};
};
