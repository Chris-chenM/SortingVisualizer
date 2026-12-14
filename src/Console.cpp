#include "Console.h"

#include "Catalog.h"

#include <windows.h>
#include <conio.h>

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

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

std::string Console::readLine() {
    // 输入时临时显示光标，读完再恢复隐藏状态
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci{};
    const bool hasCursor = GetConsoleCursorInfo(out, &ci) != 0;
    if (hasCursor) {
        ci.bVisible = TRUE;
        SetConsoleCursorInfo(out, &ci);
    }

    std::string line;
    const bool got = static_cast<bool>(std::getline(std::cin, line));

    if (hasCursor) {
        ci.bVisible = FALSE;
        SetConsoleCursorInfo(out, &ci);
    }
    if (!got) {
        return std::string();
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

std::optional<int> Console::pollKey() {
    if (!_kbhit()) {
        return std::nullopt;
    }
    const int key = _getch();
    if (key == 0 || key == 224) { // 方向键等扩展键：把后一个码一起吃掉
        (void)_getch();
        return std::nullopt;
    }
    return key;
}

bool Console::interactive() const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    return GetConsoleMode(out, &mode) != 0;
}

void Console::present(const std::wstring& screen) const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) {
        // 控制台：先擦掉可见窗口（上一帧更长的行会留下尾部），再定位到左上角整帧覆盖
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        if (GetConsoleScreenBufferInfo(out, &csbi)) {
            const COORD origin{csbi.srWindow.Left, csbi.srWindow.Top};
            const int cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            const int rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            DWORD filled = 0;
            FillConsoleOutputCharacterW(out, L' ', static_cast<DWORD>(cols * rows), origin, &filled);
            SetConsoleCursorPosition(out, origin);
        }
        // 帧占满窗口时，末尾换行会把画面向上滚一行；写屏时去掉末尾的 \r\n
        std::size_t length = screen.size();
        while (length >= 2 && screen[length - 2] == L'\r' && screen[length - 1] == L'\n') {
            length -= 2;
        }
        DWORD written = 0;
        WriteConsoleW(out, screen.c_str(), static_cast<DWORD>(length), &written, nullptr);
        return;
    }

    // 输出被重定向（管道/文件）：按 UTF-8 原样写出，便于留证据。
    // 注意：stdout 处于文本模式，会把每个 '\n' 自动变成 "\r\n"，
    // 所以这里先去掉帧里的 '\r'，否则每行会变成 "\r\r\n" 多出空行。
    const int size = static_cast<int>(screen.size());
    const int need = WideCharToMultiByte(CP_UTF8, 0, screen.c_str(), size, nullptr, 0, nullptr, nullptr);
    if (need > 0) {
        std::string utf8(static_cast<std::size_t>(need), '\0');
        WideCharToMultiByte(CP_UTF8, 0, screen.c_str(), size, &utf8[0], need, nullptr, nullptr);
        std::string fixed;
        fixed.reserve(utf8.size());
        for (char ch : utf8) {
            if (ch != '\r') {
                fixed.push_back(ch);
            }
        }
        std::fwrite(fixed.data(), 1, fixed.size(), stdout);
    }
}

std::wstring Console::format(const Step& step, const Items& a, const Stats& stats,
                             const Playback& pb) const {
    const Size size = measure();
    const int rows = size.rows > 0 ? size.rows : 25;
    const int n = static_cast<int>(a.size());

    const int leftWidth = 40;   // 左栏（信息 + 伪代码）宽度
    const int slotWidth = 5;    // 每根柱子占的列数
    const int labelWidth = 4;   // 左侧刻度标签宽度

    // 固定行：顶部 5 行 + 零轴 1 行 + 下标/数值/标记 3 行 + 图例/操作 2 行
    int barRows = rows - 11;
    if (barRows < 3) {
        barRows = 3;
    }

    // 以最大绝对值定比例；全零时保持 1，避免除零
    long long maxAbs = 1;
    for (const Item& it : a) {
        long long v = it.key;
        if (v < 0) {
            v = -v;
        }
        if (v > maxAbs) {
            maxAbs = v;
        }
    }

    std::vector<int> height(static_cast<std::size_t>(n), 0);
    for (int i = 0; i < n; ++i) {
        long long v = a[static_cast<std::size_t>(i)].key;
        if (v < 0) {
            v = -v;
        }
        if (v == 0) {
            height[static_cast<std::size_t>(i)] = 0;
        } else {
            const long long h = (barRows * v + maxAbs / 2) / maxAbs;
            height[static_cast<std::size_t>(i)] = static_cast<int>(h < 1 ? 1 : h);
        }
    }

    // 已就位个数：标记为 '!' 的下标数
    int fixedCount = 0;
    for (std::size_t i = 0; i < pb.marks.size() && i < static_cast<std::size_t>(n); ++i) {
        if (pb.marks[i] == '!') {
            ++fixedCount;
        }
    }

    // 数组预览：[5,2,4,1]，太长时截断
    std::wstring values = L"[";
    for (int i = 0; i < n && i < 12; ++i) {
        if (i > 0) {
            values += L",";
        }
        values += std::to_wstring(a[static_cast<std::size_t>(i)].key);
    }
    if (n > 12) {
        values += L",…";
    }
    values += L"]";

    const Info& info = Catalog::info(step.active);

    std::wstring title = info.title;
    title += L"  典型 ";
    title += info.typical;
    title += L"  空间 ";
    title += info.space;

    std::wstring state = pb.paused ? L"暂停" : L"播放";
    const wchar_t* phase = L"";
    switch (step.action) {
    case Action::Start:
        phase = L"初始";
        break;
    case Action::Compare:
        phase = L"比较";
        break;
    case Action::Swap:
        phase = L"交换";
        break;
    case Action::Done:
        phase = L"完成";
        break;
    default:
        break;
    }
    state += L"  ";
    state += phase;
    state += L"  ";
    state += values;

    std::wstring statsLine = L"C=" + std::to_wstring(stats.comparisons);
    statsLine += L" S=" + std::to_wstring(stats.swaps);
    statsLine += L" W=" + std::to_wstring(stats.mainWrites);
    statsLine += L" L=" + std::to_wstring(stats.loops);
    statsLine += L" F=" + std::to_wstring(stats.calls);
    statsLine += L" Dpt=";
    statsLine += (stats.maxDepth == 0) ? L"N/A" : std::to_wstring(stats.maxDepth);

    std::wstring auxLine = L"辅助峰值 " + std::to_wstring(stats.peakBytes) + L" B    已就位 " +
                           std::to_wstring(fixedCount) + L"/" + std::to_wstring(n);

    // 右侧伪代码：> 表示当前教学行号
    std::wstring code[5];
    for (int i = 0; i < 5; ++i) {
        const wchar_t* text = Catalog::codeLine(step.active, i);
        if (text[0] == 0) {
            continue;
        }
        const wchar_t mark = (i == step.line) ? L'>' : L' ';
        code[i] = std::wstring(1, mark) + std::to_wstring(i) + L" " + text;
    }

    // 左栏 5 行 + 右侧伪代码，用「|」分栏；用加宽对齐
    std::wstring out;
    out += padRight(title, leftWidth) + L"| 伪代码\r\n";
    out += padRight(state, leftWidth) + L"| " + code[0] + L"\r\n";
    out += padRight(statsLine, leftWidth) + L"| " + code[1] + L"\r\n";
    out += padRight(auxLine, leftWidth) + L"| " + code[2] + L"\r\n";
    out += padRight(L"", leftWidth) + L"| " + code[3] + L"\r\n";

    // 柱区：从上到下逐行画；每根柱子够高就画 '#'
    int lastLabel = -1;
    for (int r = barRows; r >= 1; --r) {
        int label = static_cast<int>((maxAbs * r + barRows / 2) / barRows);
        if (label < 1) {
            label = 1; // 最底层刻度至少为 1，0 留给零轴那一行
        }
        std::wstring line;
        if (label != lastLabel) {
            line += padRight(std::to_wstring(label), labelWidth);
            lastLabel = label;
        } else {
            line += spaces(labelWidth);
        }
        line += L"  ";

        for (int i = 0; i < n; ++i) {
            std::wstring cell = (height[static_cast<std::size_t>(i)] >= r) ? L"#" : L" ";
            line += padCenter(cell, slotWidth);
        }
        out += line + L"\r\n";
    }

    // 零轴
    out += padRight(L"0", labelWidth) + L"  " + std::wstring(static_cast<std::size_t>(n * slotWidth), L'-') +
           L"\r\n";

    // 下标 / 数值 / 标记 三行
    std::wstring idxLine = padRight(L"下标", labelWidth) + L"  ";
    std::wstring valLine = padRight(L"数值", labelWidth) + L"  ";
    std::wstring markLine = padRight(L"标记", labelWidth) + L"  ";
    for (int i = 0; i < n; ++i) {
        idxLine += padCenter(std::to_wstring(i), slotWidth);
        valLine += padCenter(std::to_wstring(a[static_cast<std::size_t>(i)].key), slotWidth);
        const wchar_t mark =
            (static_cast<std::size_t>(i) < pb.marks.size()) ? static_cast<wchar_t>(pb.marks[i]) : L'.';
        markLine += padCenter(std::wstring(1, mark), slotWidth);
    }
    out += idxLine + L"\r\n";
    out += valLine + L"\r\n";
    out += markLine + L"\r\n";

    // 图例与操作栏：完成帧只提示 Enter
    out += L"?比较  X交换  W写回  P基准  ~局部有序  !就位  .普通\r\n";
    if (step.action == Action::Done) {
        out += L"[Enter 查看结果]";
    } else {
        out += L"[Space 播放/暂停] [N 单步] [B 取消]    [- 慢  *中  快 +] " +
               std::to_wstring(pb.speedMs) + L" ms";
    }
    out += L"\r\n";

    return out;
}

int Console::textWidth(const std::wstring& s) {
    int width = 0;
    for (wchar_t c : s) {
        width += (c >= 0x2E80) ? 2 : 1;
    }
    return width;
}

std::wstring Console::padRight(const std::wstring& s, int width) {
    const int w = textWidth(s);
    if (w >= width) {
        return s;
    }
    return s + spaces(width - w);
}

std::wstring Console::padCenter(const std::wstring& s, int width) {
    const int w = textWidth(s);
    if (w >= width) {
        return s;
    }
    const int left = (width - w) / 2;
    return spaces(left) + s + spaces(width - w - left);
}

std::wstring Console::spaces(int count) {
    return std::wstring(count > 0 ? static_cast<std::size_t>(count) : 0, L' ');
}
