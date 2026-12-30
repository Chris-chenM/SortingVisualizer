#include "Console.h"

#include "Catalog.h"

#include <windows.h>

#include <algorithm>

#include <cstdio>
#include <cwctype>
#include <iostream>
#include <string>
#include <vector>

// 保存原设置，切换到 UTF-8，尝试启用颜色控制序列，并隐藏光标以减少重绘闪烁。
Console::Console() {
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

// 退出时恢复光标、输出模式和代码页，避免影响后续控制台操作。
Console::~Console() {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci{};
    if (GetConsoleCursorInfo(out, &ci)) {
        if (cursorVisible_) ci.bVisible = TRUE;
        else ci.bVisible = FALSE;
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

// 按可见窗口计算行列数。左右、上下边界都包含在内，所以差值要加一。
Console::Size Console::measure() const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (!GetConsoleScreenBufferInfo(out, &csbi)) {
        return Size{80, 25};
    }
    return Size{csbi.srWindow.Right - csbi.srWindow.Left + 1,
                csbi.srWindow.Bottom - csbi.srWindow.Top + 1};
}

// 菜单阻塞等待左键点击。返回 (-1,-1) 表示需要重新排版，(-2,-2) 表示输入结束或不可用。
Console::Point Console::click() const {
    INPUT_RECORD event{};
    DWORD count{};
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    while (ReadConsoleInputW(input, &event, 1, &count) && count) {
        if (event.EventType == WINDOW_BUFFER_SIZE_EVENT) return {-1,-1};
        if (event.EventType != MOUSE_EVENT) continue;
        const auto& m = event.Event.MouseEvent;
        if (m.dwEventFlags || !(m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) continue;
        // 鼠标坐标以缓冲区为原点，减去可见窗口的偏移才能与按钮位置对齐。
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
            return {m.dwMousePosition.X-info.srWindow.Left, m.dwMousePosition.Y-info.srWindow.Top};
    }
    return {-2,-2};
}

// 开启鼠标和窗口事件，关闭快速编辑，避免点击被控制台当作选中文字。
Console::PlaybackInput::PlaybackInput() {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if (GetConsoleMode(input, &original_)) {
        DWORD mode = (original_ | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT) & ~ENABLE_QUICK_EDIT_MODE;
        changed_ = SetConsoleMode(input, mode) != 0;
    }
}

// 恢复原输入模式时保留扩展标志，让快速编辑设置生效。
Console::PlaybackInput::~PlaybackInput() {
    if (changed_) SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), original_ | ENABLE_EXTENDED_FLAGS);
}

// 给按钮和倍速文字留出空间，滑轨至少保留两个端点。
int Console::trackWidth(int cols) {
    return std::clamp(cols - 25, 2, 31);
}

// 只识别底行的点击。先扣除居中留白，再判断点中了哪个控件。
int Console::buttonKey(int x, int y, Size size, bool done) {
    if (y != size.rows - 1) return 0;
    const int track = trackWidth(size.cols);
    int controlWidth = 23 + track;
    if (done) controlWidth = 16;
    x -= std::max(0, (size.cols - controlWidth) / 2);
    if (done) {
        if (x >= 0 && x < 16) return 'b';
        return 0;
    }
    // 返回按钮用字符 b 表示，开始和暂停共用空格作为事件码。
    if (x >= 25 + track && x < 33 + track && size.cols >= 76) return 'b';
    if (x >= 0 && x < 8) return ' ';
    x -= 17;
    if (x < 0 || x >= track) return 0;
    // 把滑轨位置映射到 5～20，分别对应 0.5～2.0 倍速。
    return sliderEvent + 5 + (15 * x + (track - 1) / 2) / (track - 1);
}

// 播放时先查看输入队列，有事件才读取，避免等待鼠标操作时动画停住。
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
                // 拖动时只看横坐标，超出滑轨就取最近的端点。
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

// 输入和输出都连接到控制台时，播放器才等待用户操作。
bool Console::interactive() const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    return GetConsoleMode(out, &mode) && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode);
}

// 将画面从窗口左上角开始重绘，让下一帧覆盖上一帧。
void Console::present(const std::wstring& screen) const {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(out, &mode)) {
        const bool menu = screen.find(L"\x1b[") == std::wstring::npos;
        if (color_ && menu) {
            constexpr wchar_t clear[] = L"\x1b[0m\x1b[2J\x1b[H";
            DWORD written = 0;
            WriteConsoleW(out, clear, static_cast<DWORD>(std::size(clear) - 1), &written, nullptr);
        }
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        if (GetConsoleScreenBufferInfo(out, &csbi)) {
            const COORD origin{csbi.srWindow.Left, csbi.srWindow.Top};
            // 无法使用终端控制序列时，逐行填空格并重置显示属性。
            if (!color_) {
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
        // 去掉末尾换行，防止写到窗口底行时触发滚屏。
        std::size_t length = screen.size();
        while (length >= 2 && screen[length - 2] == L'\r' && screen[length - 1] == L'\n') {
            length -= 2;
        }
        DWORD written = 0;
        WriteConsoleW(out, screen.c_str(), static_cast<DWORD>(length), &written, nullptr);
        return;
    }

    // 输出重定向到文件或管道时，先计算所需字节数，再转换为 UTF-8。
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

// 读取实际窗口大小和颜色设置，再交给 formatFrame 排版。
std::wstring Console::format(const Step& step, const Items& a, const Stats& stats,
                             const Playback& pb) const {
    return formatFrame(step, a, stats, pb, measure(), color_);
}

// 按单词识别关键字、数字和函数名，插入颜色控制序列。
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

// 按数值在原始样本中的排名决定横条长度，相同值等长，写回数据时刻度保持不变。
std::wstring Console::drawBars(const Step& step, const Items& a, const Playback& pb,
                               int first, int count, int visible, int cols, bool color) {
    std::wstring out;
    const wchar_t* orange = L"";
    const wchar_t* reset = L"";
    const wchar_t* newline = L"\r\n";
    if (color) {
        orange = L"\x1b[38;2;250;162;57m";
        reset = L"\x1b[0m";
        newline = L"\x1b[K\r\n";
    }
    const int width = std::max(1, cols - 9);
    const int levels = std::max(1, static_cast<int>(pb.levels.size()));
    const int stride = width / levels;
    for (int i = first; i < first + count; ++i) {
        const int value = a[i].key;
        int rank = 1;
        for (int level : pb.levels) {
            if (level >= value) break;
            ++rank;
        }
        // 每级不足一列时按比例缩放，最短的横条也保留一列。
        int len;
        if (stride) len = rank * stride;
        else len = std::max(1, rank * width / levels);
        const bool highlighted = i == step.left.index || i == step.right.index;  // 突出当前操作涉及的位置
        const wchar_t* fill;
        if (highlighted) fill = L"\x1b[48;2;250;162;57m";
        else fill = L"\x1b[48;2;0;177;211m";
        std::wstring bar;
        if (color) bar = fill + spaces(len) + reset;
        else bar = std::wstring(len, L'█');
        if (highlighted) out += orange;
        const auto label = std::to_wstring(value);
        out += spaces(5 - textWidth(label)) + label + L" ";
        out += reset;
        out += L"│" + bar;
        out += newline;
    }
    for (int i = count; i < visible; ++i) out += newline;
    return out;
}

// 拼出一帧画面。上方并排显示统计和源码，下方显示数组横条，底行留给播放控件。
std::wstring Console::formatFrame(const Step& step, const Items& a, const Stats& stats,
                                  const Playback& pb, Size size, bool color) {
    const int n = static_cast<int>(a.size());
    const auto& source = Catalog::source(step.active);
    const int lines = static_cast<int>(source.size());
    // 分配源码和横条的可见行数，数组显示不全时让当前操作尽量靠近中间。
    const int codeRows = std::max(5, std::min(lines, size.rows - n - 4));
    const int visible = std::max(1, size.rows - codeRows - 4);
    int active = step.left.index;
    if (active < 0) active = std::max(0, step.right.index);
    const int first = std::clamp(active - visible / 2, 0, std::max(0, n - visible));
    const int count = std::min(n, visible);
    const bool done = step.action == Action::Done;
    const wchar_t* reset = L"";
    const wchar_t* cyan = L"";
    const wchar_t* newline = L"\r\n";
    if (color) {
        reset = L"\x1b[0m";
        cyan = L"\x1b[38;2;0;177;211m";
        newline = L"\x1b[K\r\n";
    }
    std::wstring name = Catalog::info(step.active).title;

    const std::wstring summary[] = {
        name, L"", L"比较次数  " + std::to_wstring(stats.comparisons),
        L"交换次数  " + std::to_wstring(stats.swaps),
        L"移动次数  " + std::to_wstring(stats.moves())
    };
    std::wstring out;
    // 根据最长源码行估算面板宽度，同时给左侧统计区留出空间。
    int desiredWidth = 94;
    for (const auto& line : source) {
        desiredWidth = std::max(desiredWidth, textWidth(line.text) + 7);
    }
    const int panel = std::clamp(size.cols - 21, 18, desiredWidth);
    const int codeColumn = std::max(0, size.cols - panel - 1);
    // 用 Step 携带的真实行号定位源码，再计算滚动起点，让高亮行尽量居中。
    int focus = 0;
    if (done) focus = lines - 1;
    for (int i = 0; i < lines; ++i) {
        if (source[i].number == step.line) focus = i;
    }
    const int top = std::clamp(focus - codeRows / 2, 0, std::max(0, lines - codeRows));
    for (int i = 0; i <= codeRows; ++i) {
        if (!i) out += cyan;
        if (i < 5) out += padRight(summary[i], codeColumn);
        else out += padRight(L"", codeColumn);
        if (!i) {
            if (color) out += L"\x1b[48;2;21;34;54m\x1b[38;2;154;191;222m";
            out += padRight(L"  Algorithms.cpp", panel);
        } else if (top + i - 1 < lines) {
            const auto& line = source[top + i - 1];
            const bool current = !done && top + i - 1 == focus;
            if (color) {
                if (current) out += L"\x1b[48;2;10;66;83m\x1b[38;2;70;226;255m";
                else out += L"\x1b[48;2;10;18;31m\x1b[38;2;116;140;169m";
            }
            if (current) out += L">";
            else out += L" ";
            const auto number = std::to_wstring(line.number);
            out += spaces(4 - textWidth(number)) + number + L"  ";
            auto text = line.text;
            const int limit = panel - 7;
            // 代码行过长时先去掉缩进，仍然放不下才截断。
            if (textWidth(text) > limit) {
                text.erase(0, text.find_first_not_of(L' '));
                if (textWidth(text) > limit) text = text.substr(0, limit - 3) + L"...";
            }
            if (color) out += highlight(text);
            else out += text;
            out += spaces(limit - textWidth(text));
        }
        out += reset;
        out += newline;
    }
    out += newline;

    out += drawBars(step, a, pb, first, count, visible, size.cols, color);
    out += newline;
    if (color) out += L"\x1b[2K";
    // 排序完成后只显示返回按钮，播放时滑块位置与 buttonKey 的坐标换算对应。
    if (done) {
        const std::wstring back = L"[ 返回算法选择 ]";
        out += spaces((size.cols - textWidth(back)) / 2) + back;
    } else {
        const int track = trackWidth(size.cols);
        const int pos = ((pb.speedTenths - 5) * (track - 1) + 7) / 15;
        out += spaces((size.cols - 23 - track) / 2);
        if (pb.paused) {
            if (color) out += L"\x1b[30;48;2;0;177;211m";
            out += L"[ 开始 ]";
        } else {
            if (color) out += L"\x1b[30;48;2;250;162;57m";
            out += L"[ 暂停 ]";
        }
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

// 估算显示宽度，常见汉字按两列计算，便于菜单和表格对齐。
int Console::textWidth(const std::wstring& s) {
    int width = 0;
    for (wchar_t c : s) {
        if (c >= 0x2E80) width += 2;
        else width += 1;
    }
    return width;
}

// 短文本在右侧补空格，长文本保持原样。
std::wstring Console::padRight(const std::wstring& s, int width) {
    const int w = textWidth(s);
    if (w >= width) {
        return s;
    }
    return s + spaces(width - w);
}

// 生成排版用的空格，剩余宽度不足时返回空串。
std::wstring Console::spaces(int count) {
    if (count <= 0) return L"";
    return std::wstring(static_cast<std::size_t>(count), L' ');
}
