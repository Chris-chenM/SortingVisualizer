#include "Console.h"

#include "Catalog.h"

#include <windows.h>
#include <algorithm>

#include <cstdio>
#include <cwctype>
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
    color_ = GetConsoleMode(out, &outputMode_) &&
        SetConsoleMode(out, outputMode_ | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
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

    if (color_) SetConsoleMode(out, outputMode_);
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

Console::Point Console::click() const {
    INPUT_RECORD event{};
    DWORD count{};
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    while (ReadConsoleInputW(input, &event, 1, &count) && count) {
        if (event.EventType == WINDOW_BUFFER_SIZE_EVENT) return {-1,-1};
        if (event.EventType != MOUSE_EVENT) continue;
        const auto& m = event.Event.MouseEvent;
        if (m.dwEventFlags || !(m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) continue;
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
            return {m.dwMousePosition.X-info.srWindow.Left, m.dwMousePosition.Y-info.srWindow.Top};
    }
    return {-2,-2};
}

Console::PlaybackInput::PlaybackInput() {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if (GetConsoleMode(input, &original_)) {
        DWORD mode = (original_ | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT) & ~ENABLE_QUICK_EDIT_MODE;
        changed_ = SetConsoleMode(input, mode) != 0;
    }
}

Console::PlaybackInput::~PlaybackInput() {
    if (changed_) SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), original_ | ENABLE_EXTENDED_FLAGS);
}

// 按钮和倍速标签占 17 列，右侧留 6 列显示如 1.5x 的读数。
int Console::trackWidth(int cols) {
    return std::clamp(cols - 25, 2, 31);
}

int Console::buttonKey(int x, int y, Size size, bool done) {
    if (y != size.rows - 1) return 0;
    const int track = trackWidth(size.cols);
    x -= std::max(0, (size.cols - (done ? 16 : 23 + track)) / 2);
    if (done) return x >= 0 && x < 16 ? 'b' : 0;
    if (x >= 25 + track && x < 33 + track && size.cols >= 76) return 'b';
    if (x >= 0 && x < 8) return ' ';
    x -= 17;
    if (x < 0 || x >= track) return 0;
    return sliderEvent + 5 + (15 * x + (track - 1) / 2) / (track - 1);
}

std::optional<int> Console::pollKey(bool done) {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    INPUT_RECORD event{};
    DWORD count = 0;
    while (PeekConsoleInputW(input, &event, 1, &count) && count) {
        if (!ReadConsoleInputW(input, &event, 1, &count) || !count) break;
        if (event.EventType == MOUSE_EVENT) {
            const auto& mouse = event.Event.MouseEvent;
            if (!(mouse.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) {
                draggingSpeed_ = false;
                continue;
            }
            const bool moving = mouse.dwEventFlags == MOUSE_MOVED;
            if (moving && (!draggingSpeed_ || done)) continue;
            if (!moving && mouse.dwEventFlags != 0 && mouse.dwEventFlags != DOUBLE_CLICK) continue;
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
                const Size size = measure();
                int x = mouse.dwMousePosition.X - info.srWindow.Left;
                int y = mouse.dwMousePosition.Y - info.srWindow.Top;
                if (moving) {
                    const int track = trackWidth(size.cols);
                    const int left = std::max(0, (size.cols - 23 - track) / 2) + 17;
                    x = std::clamp(x, left, left + track - 1);
                    y = size.rows - 1;
                }
                const int key = buttonKey(x, y, size, done);
                draggingSpeed_ = key >= sliderEvent;
                if (key) return key;
            }
        }
    }
    return std::nullopt;
}

bool Console::interactive() const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    return GetConsoleMode(out, &mode) && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode);
}

void Console::present(const std::wstring& screen) const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) {
        // 彩色动画逐行覆盖。返回普通菜单时必须同时擦除字符和背景色。
        const bool menu = screen.find(L"\x1b[") == std::wstring::npos;
        if (color_ && menu) {
            constexpr wchar_t clear[] = L"\x1b[0m\x1b[2J\x1b[H";
            DWORD written = 0;
            WriteConsoleW(out, clear, static_cast<DWORD>(std::size(clear) - 1), &written, nullptr);
        }
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        if (GetConsoleScreenBufferInfo(out, &csbi)) {
            const COORD origin{csbi.srWindow.Left, csbi.srWindow.Top};
            if (!color_) {
                // 缓冲区可能比窗口宽，按可见行清理，避免漏掉底部。
                const DWORD cols = csbi.srWindow.Right - origin.X + 1;
                DWORD filled = 0;
                for (SHORT y = origin.Y; y <= csbi.srWindow.Bottom; ++y) {
                    const COORD row{origin.X, y};
                    FillConsoleOutputCharacterW(out, L' ', cols, row, &filled);
                    FillConsoleOutputAttribute(out, csbi.wAttributes, cols, row, &filled);
                }
            }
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
    return formatFrame(step, a, stats, pb, measure(), color_);
}

// 着色只切换前景色，当前执行行的背景贯穿整行。
std::wstring Console::highlight(const std::wstring& text) {
    std::wstring out;
    const wchar_t* normal = L"\x1b[38;2;212;224;240m";
    out += normal;
    for (std::size_t i = 0; i < text.size();) {
        if (!std::iswalnum(text[i]) && text[i] != L'_') {
            out += text[i++];
            continue;
        }
        const auto start = i++;
        while (i < text.size() && (std::iswalnum(text[i]) || text[i] == L'_')) ++i;
        const auto word = text.substr(start, i - start);
        const wchar_t* tint = nullptr;
        if (word == L"int" || word == L"bool" || word == L"void" || word == L"const" ||
            word == L"if" || word == L"for" || word == L"while" || word == L"break" ||
            word == L"return" || word == L"static_cast") tint = L"\x1b[38;2;218;152;255m";
        else if (std::iswdigit(word.front()) || word == L"true" || word == L"false" ||
                 word == L"__LINE__") tint = L"\x1b[38;2;250;170;95m";
        else if (i < text.size() && text[i] == L'(') tint = L"\x1b[38;2;99;191;255m";
        else if (std::iswupper(word.front())) tint = L"\x1b[38;2;86;216;207m";
        if (tint) out += tint;
        out += word;
        if (tint) out += normal;
    }
    return out;
}

std::wstring Console::formatFrame(const Step& step, const Items& a, const Stats& stats,
                                  const Playback& pb, Size size, bool color) {
    const int n = static_cast<int>(a.size());
    const auto& source = Catalog::source(step.active);
    const int lines = static_cast<int>(source.size());
    // 标题、上下间距和底部按钮共占四行。把柱区空余的行留给源码。
    const int codeRows = std::max(5, std::min(lines, size.rows - n - 4));
    const int visible = std::max(1, size.rows - codeRows - 4);
    const int active = std::max(0, step.left.index >= 0 ? step.left.index : step.right.index);
    const int first = std::clamp(active - visible / 2, 0, std::max(0, n - visible));
    const int count = std::min(n, visible);
    const bool done = step.action == Action::Done;
    const wchar_t* reset = color ? L"\x1b[0m" : L"";
    const wchar_t* orange = color ? L"\x1b[38;2;250;162;57m" : L"";
    const wchar_t* cyan = color ? L"\x1b[38;2;0;177;211m" : L"";
    const wchar_t* newline = color ? L"\x1b[K\r\n" : L"\r\n";
    std::wstring name = Catalog::info(step.active).title;

    const std::wstring summary[] = {
        name, L"", L"比较次数  " + std::to_wstring(stats.comparisons),
        L"交换次数  " + std::to_wstring(stats.swaps),
        L"移动次数  " + std::to_wstring(stats.moves())
    };
    std::wstring out;
    int desiredWidth = 94;
    for (const auto& line : source) {
        desiredWidth = std::max(desiredWidth, textWidth(line.text) + 7);
    }
    const int panel = std::clamp(size.cols - 21, 18, desiredWidth);
    const int codeColumn = std::max(0, size.cols - panel - 1);
    int focus = done ? lines - 1 : 0;
    for (int i = 0; i < lines; ++i) {
        if (source[i].number == step.line) focus = i;
    }
    const int top = std::clamp(focus - codeRows / 2, 0, std::max(0, lines - codeRows));
    for (int i = 0; i <= codeRows; ++i) {
        if (!i) out += cyan;
        out += padRight(i < 5 ? summary[i] : L"", codeColumn);
        if (!i) {
            if (color) out += L"\x1b[48;2;21;34;54m\x1b[38;2;154;191;222m";
            out += padRight(L"  Algorithms.cpp", panel);
        } else if (top + i - 1 < lines) {
            const auto& line = source[top + i - 1];
            const bool current = !done && top + i - 1 == focus;
            if (color) out += current ? L"\x1b[48;2;10;66;83m\x1b[38;2;70;226;255m"
                                      : L"\x1b[48;2;10;18;31m\x1b[38;2;116;140;169m";
            out += current ? L">" : L" ";
            const auto number = std::to_wstring(line.number);
            out += spaces(4 - textWidth(number)) + number + L"  ";
            auto text = line.text;
            const int limit = panel - 7;
            if (textWidth(text) > limit) {
                text.erase(0, text.find_first_not_of(L' '));
                if (textWidth(text) > limit) text = text.substr(0, limit - 3) + L"...";
            }
            out += color ? highlight(text) : text;
            out += spaces(limit - textWidth(text));
        }
        out += reset;
        out += newline;
    }
    out += newline;

    // 每个不同值占一档。整数步长保证相邻两档相差相同的字符列数。
    const int width = std::max(1, size.cols - 9);
    const int levels = std::max(1, static_cast<int>(pb.levels.size()));
    const int stride = width / levels;
    for (int i = first; i < n && i < first + visible; ++i) {
        const int value = a[i].key;
        int rank = 1;
        for (int level : pb.levels) {
            if (level >= value) break;
            ++rank;
        }
        const int len = stride ? rank * stride : std::max(1, rank * width / levels);
        const bool highlighted = i == step.left.index || i == step.right.index;
        // 用背景色铺满字符单元，柱体之间不会留下字形缝隙。
        const wchar_t* fill = highlighted ? L"\x1b[48;2;250;162;57m" : L"\x1b[48;2;0;177;211m";
        const auto bar = [&](int length) -> std::wstring {
            if (!length) return {};
            if (!color) return std::wstring(length, L'█');
            return fill + spaces(length) + reset;
        };
        if (highlighted) out += orange;
        const auto label = std::to_wstring(value);
        out += spaces(5 - textWidth(label)) + label + L" ";
        out += reset;
        out += L"│" + bar(len);
        out += newline;
    }
    for (int i = count; i < visible; ++i) out += newline;
    out += newline;
    if (color) out += L"\x1b[2K";
    if (done) {
        const std::wstring back = L"[ 返回算法选择 ]";
        out += spaces((size.cols - textWidth(back)) / 2) + back;
    } else {
        const int track = trackWidth(size.cols);
        const int pos = ((pb.speedTenths - 5) * (track - 1) + 7) / 15;
        out += spaces((size.cols - 23 - track) / 2);
        if (color) out += pb.paused ? L"\x1b[30;48;2;0;177;211m" : L"\x1b[30;48;2;250;162;57m";
        out += pb.paused ? L"[ 开始 ]" : L"[ 暂停 ]";
        out += reset;
        out += L"   倍速  ";
        if (color) {
            out += L"\x1b[48;2;0;177;211m" + spaces(pos);
            out += L"\x1b[48;2;250;162;57m ";
            out += L"\x1b[48;2;42;66;98m" + spaces(track - pos - 1) + reset;
        } else {
            out += std::wstring(pos, L'=') + L"o" + std::wstring(track - pos - 1, L'-');
        }
        out += L"  " + std::to_wstring(pb.speedTenths / 10) + L"." +
               std::to_wstring(pb.speedTenths % 10) + L"x";
        if (size.cols >= 76) out += L"  [ 返回 ]";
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
