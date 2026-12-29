#include "Console.h"  

#include "Catalog.h" 

#include <windows.h> 

#include <algorithm> 

#include <cstdio>  
#include <cwctype> 
#include <iostream> 
#include <string>  
#include <vector>  

// 创建控制台对象时配置显示环境
Console::Console() {  
    oldOutput_ = GetConsoleOutputCP();  // 备份原输出代码页
    oldInput_ = GetConsoleCP();  // 备份原输入代码页
    SetConsoleOutputCP(CP_UTF8);  // 把输出编码切换到 UTF-8
    SetConsoleCP(CP_UTF8);  // 输入端也使用 UTF-8

    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);  // 取得标准输出的 Windows 句柄
    color_ = GetConsoleMode(out, &outputMode_) &&  // 先保存当前输出模式，成功才尝试下一步
        SetConsoleMode(out, outputMode_ | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);  // 启用输出控制字符和终端转义序列，记录是否成功
    CONSOLE_CURSOR_INFO ci{};  // 准备存放光标大小和可见性
    if (GetConsoleCursorInfo(out, &ci)) {  // 读到光标信息后才修改
        cursorVisible_ = ci.bVisible != FALSE;  // 保存原来的可见状态
        ci.bVisible = FALSE;  // 把光标标记为隐藏，减少重画时的闪烁
        SetConsoleCursorInfo(out, &ci);  // 提交新的光标配置
    } 
} 

Console::~Console() {  // 控制台对象销毁时恢复显示环境
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);  // 重新获取标准输出句柄
    CONSOLE_CURSOR_INFO ci{};  // 准备光标信息结构体
    if (GetConsoleCursorInfo(out, &ci)) {  // 保留光标其他属性，只恢复可见性
        ci.bVisible = cursorVisible_ ? TRUE : FALSE;  // 将保存的布尔值转为 Windows 使用的标志
        SetConsoleCursorInfo(out, &ci);  // 应用恢复后的光标设置
    }  // 结束条件分支

    if (color_) SetConsoleMode(out, outputMode_);  // 仅在成功修改过输出模式时恢复
    if (oldOutput_ != 0) {  // 原输出代码页有效才恢复
        SetConsoleOutputCP(oldOutput_);  // 还原输出编码
    }  // 结束条件分支
    if (oldInput_ != 0) {  // 检查是否成功读取过输入代码页
        SetConsoleCP(oldInput_);  // 还原输入编码
    }  // 结束条件分支
}  // 结束Console::~Console 函数

// 读取可见窗口的列数和行数
Console::Size Console::measure() const {  
    // STD_OUTPUT_HANDLE:指定标准输出设备
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);  // 查询标准输出对应的屏幕缓冲区 
    CONSOLE_SCREEN_BUFFER_INFO csbi{};  // 用于接收系统返回的窗口边界
    if (!GetConsoleScreenBufferInfo(out, &csbi)) {  // 读取失败时走默认尺寸分支
        return Size{80, 25}; // 没有控制台时给一个保守的默认值
    } 
    return Size{csbi.srWindow.Right - csbi.srWindow.Left + 1,  // 左右端点都包含在窗口内，所以列数加一
                csbi.srWindow.Bottom - csbi.srWindow.Top + 1};  // 同理，由底行和顶行计算可见高度
}

Console::Point Console::click() const {  // 菜单通过此函数等待一次有效点击
    INPUT_RECORD event{};  // 保存系统返回的一条输入记录
    DWORD count{};  // 保存实际读取的事件数
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);  // 取得标准输入句柄
    while (ReadConsoleInputW(input, &event, 1, &count) && count) {  // 每次阻塞读取一个事件，失败或读不到就退出
        if (event.EventType == WINDOW_BUFFER_SIZE_EVENT) return {-1,-1};  // 负一通知菜单重新测量窗口
        if (event.EventType != MOUSE_EVENT) continue;  // 忽略非鼠标消息
        const auto& m = event.Event.MouseEvent;  // 引用输入记录中的鼠标数据
        if (m.dwEventFlags || !(m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) continue;  // 仅接受普通左键按下，忽略移动、滚动等事件
        CONSOLE_SCREEN_BUFFER_INFO info{};  // 准备读取当前可见窗口原点
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))  // 成功读取窗口位置后才能换算坐标
            return {m.dwMousePosition.X-info.srWindow.Left, m.dwMousePosition.Y-info.srWindow.Top};  // 减去滚动偏移，将缓冲区坐标换成窗口内坐标
    }  // 结束循环
    return {-2,-2};  // 负二表示读取结束或输入不可用
}  // 结束Console::click 函数

Console::PlaybackInput::PlaybackInput() {  // 在 App::run 创建 mouse 时自动调用
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);  // 找到要配置的输入设备
    if (GetConsoleMode(input, &original_)) {  // 先保存原模式，读不到就不修改
        DWORD mode = (original_ | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT) & ~ENABLE_QUICK_EDIT_MODE;  // 按位或开启扩展、鼠标和窗口事件，按位与关闭快速编辑
        changed_ = SetConsoleMode(input, mode) != 0;  // 系统调用成功时记为已更改，供析构函数判断
    }  // 结束条件分支
}  // 结束Console::PlaybackInput::PlaybackInput 函数

Console::PlaybackInput::~PlaybackInput() {  // 离开 run 时自动销毁输入管理对象
    if (changed_) SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), original_ | ENABLE_EXTENDED_FLAGS);  // 恢复保存的标志，并保留扩展标志使快速编辑设置生效
}  // 结束Console::PlaybackInput::~PlaybackInput 函数

// 按钮和倍速标签占 17 列，右侧留 6 列显示如 1.5x 的读数。
int Console::trackWidth(int cols) {  // 计算滑块轨道占用的列数
    return std::clamp(cols - 25, 2, 31);  // 预留控件空间，把轨道宽度限制在 2 至 31 列
}  // 结束Console::trackWidth 函数

int Console::buttonKey(int x, int y, Size size, bool done) {  // 把一次点击换算为播放器可识别的操作
    if (y != size.rows - 1) return 0;  // 控制栏只占最底行
    const int track = trackWidth(size.cols);  // 按窗口宽度算出当前轨道长度
    x -= std::max(0, (size.cols - (done ? 16 : 23 + track)) / 2);  // 扣除控制栏左边空白，完成时只剩返回按钮
    if (done) return x >= 0 && x < 16 ? 'b' : 0;  // 完成页只响应返回区域
    if (x >= 25 + track && x < 33 + track && size.cols >= 76) return 'b';  // 窗口够宽时右侧按钮对应返回命令
    if (x >= 0 && x < 8) return ' ';  // 左侧开始或暂停按钮等价于空格
    x -= 17;  // 把坐标原点移到轨道左端
    if (x < 0 || x >= track) return 0;  // 轨道以外的点击没有对应操作
    return sliderEvent + 5 + (15 * x + (track - 1) / 2) / (track - 1);  // 按位置线性映射到 5 至 20，四舍五入后加事件基值
}  // 结束Console::buttonKey 函数

std::optional<int> Console::pollKey(bool done) {  // 非阻塞读取播放器控制事件
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);  // 取得输入缓冲区句柄
    INPUT_RECORD event{};  // 保存当前事件
    DWORD count = 0;  // 初始化待读事件数量
    while (PeekConsoleInputW(input, &event, 1, &count) && count) {  // 先查看队列，有事件时才调用读取函数
        if (!ReadConsoleInputW(input, &event, 1, &count) || !count) break;  // 取走一条记录，失败则停止本轮检查
        if (event.EventType == MOUSE_EVENT) {  // 仅把鼠标事件转换成播放器操作
            const auto& mouse = event.Event.MouseEvent;  // 取出按键状态和指针位置
            if (!(mouse.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) {  // 左键已松开时结束拖动
                draggingSpeed_ = false;  // 清除此前保存的拖动状态
                continue;  // 跳过后续语句，进入下一轮循环
            }  // 结束条件分支
            const bool moving = mouse.dwEventFlags == MOUSE_MOVED;  // 判断事件是否为指针移动
            if (moving && (!draggingSpeed_ || done)) continue;  // 没有拖动滑块或已播放完时忽略移动
            if (!moving && mouse.dwEventFlags != 0 && mouse.dwEventFlags != DOUBLE_CLICK) continue;  // 过滤滚轮等无关事件，保留单击、双击和拖动
            CONSOLE_SCREEN_BUFFER_INFO info{};  // 准备获取可见窗口的起点
            if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {  // 只有得到了窗口偏移才能准确定位控件
                const Size size = measure();  // 取得当前窗口大小
                int x = mouse.dwMousePosition.X - info.srWindow.Left;  // 换算为相对可见窗口的横坐标
                int y = mouse.dwMousePosition.Y - info.srWindow.Top;  // 换算为相对可见窗口的纵坐标
                if (moving) {  // 拖动时将指针投影到滑轨上
                    const int track = trackWidth(size.cols);  // 算出轨道占用列数
                    const int left = std::max(0, (size.cols - 23 - track) / 2) + 17;  // 居中留白加上前方按钮和文字的宽度
                    x = std::clamp(x, left, left + track - 1);  // 限制在滑轨左右端点之间
                    y = size.rows - 1;  // 允许拖动时鼠标离开底行
                }  // 结束条件分支
                const int key = buttonKey(x, y, size, done);  // 把换算后的坐标交给统一命中判断
                draggingSpeed_ = key >= sliderEvent;  // 本次命中滑块才允许后续拖动
                if (key) return key;  // 非零事件码交给播放器
            }  // 结束条件分支
        }  // 结束条件分支
    }  // 结束循环
    return std::nullopt;  // 没有有效控制操作时返回空值
}  // 结束Console::pollKey 函数

// 程序的输入和输出是否都连接到了控制台
bool Console::interactive() const {  
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);  // 取标准输出句柄
    DWORD mode = 0;  // 用来接收系统返回的设备模式
    return GetConsoleMode(out, &mode) && GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode);  // 输入和输出均可读取控制台模式时才允许交互
}  

void Console::present(const std::wstring& screen) const {  // 把一整帧写到控制台或重定向输出
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);  // 获取当前标准输出目标
    DWORD mode = 0;  // 准备接收输出模式
    if (GetConsoleMode(out, &mode)) {  // 直接连接控制台时使用宽字符接口
        // 彩色动画逐行覆盖。返回普通菜单时必须同时擦除字符和背景色。
        const bool menu = screen.find(L"\x1b[") == std::wstring::npos;  // 检查画面中是否已经包含终端转义序列
        if (color_ && menu) {  // 支持颜色且画面没有自带控制码时先清屏
            constexpr wchar_t clear[] = L"\x1b[0m\x1b[2J\x1b[H";  // 依次重置样式、擦屏和归位光标
            DWORD written = 0;  // 接收实际写入的字符数
            WriteConsoleW(out, clear, static_cast<DWORD>(std::size(clear) - 1), &written, nullptr);  // 写入清屏指令，不包含字符串末尾的空字符
        }  // 结束条件分支
        CONSOLE_SCREEN_BUFFER_INFO csbi{};  // 准备获取当前窗口区域和文字属性
        if (GetConsoleScreenBufferInfo(out, &csbi)) {  // 读到窗口范围后定位绘图原点
            const COORD origin{csbi.srWindow.Left, csbi.srWindow.Top};  // 使用可见区域左上角，兼容滚动后的窗口
            if (!color_) {  // 不能使用转义序列时手动清空各行
                // 缓冲区可能比窗口宽，按可见行清理，避免漏掉底部。
                const DWORD cols = csbi.srWindow.Right - origin.X + 1;  // 计算每行可见的字符格数
                DWORD filled = 0;  // 记录填充操作实际处理的格数
                for (SHORT y = origin.Y; y <= csbi.srWindow.Bottom; ++y) {  // 从可见顶行逐行处理到底行
                    const COORD row{origin.X, y};  // 确定本行第一个可见格的位置
                    FillConsoleOutputCharacterW(out, L' ', cols, row, &filled);  // 用空格覆盖旧文字
                    FillConsoleOutputAttribute(out, csbi.wAttributes, cols, row, &filled);  // 把本行的颜色属性恢复为当前默认值
                }  // 结束遍历循环
            }  // 结束条件分支
            SetConsoleCursorPosition(out, origin);  // 将写入起点移回窗口左上角
        }  // 结束条件分支
        // 帧占满窗口时，末尾换行会把画面向上滚一行；写屏时去掉末尾的 \r\n
        std::size_t length = screen.size();  // 记录准备写入的宽字符数
        while (length >= 2 && screen[length - 2] == L'\r' && screen[length - 1] == L'\n') {  // 检查末尾是否有完整回车换行对
            length -= 2;  // 排除末尾换行，避免最后一行触发滚屏
        }  // 结束循环
        DWORD written = 0;  // 接收实际输出长度
        WriteConsoleW(out, screen.c_str(), static_cast<DWORD>(length), &written, nullptr);  // 一次输出整帧有效内容
        return;  // 提前结束本次函数调用
    }  // 结束条件分支

    // 输出被重定向（管道/文件）：按 UTF-8 原样写出，便于留证据。
    // 注意：stdout 处于文本模式，会把每个 '\n' 自动变成 "\r\n"，
    // 所以这里先去掉帧里的 '\r'，否则每行会变成 "\r\r\n" 多出空行。
    const int size = static_cast<int>(screen.size());  // 重定向时先取待转换的宽字符长度
    const int need = WideCharToMultiByte(CP_UTF8, 0, screen.c_str(), size, nullptr, 0, nullptr, nullptr);  // 第一次调用只查询编码为 UTF-8 需要的字节数
    if (need > 0) {  // 转换长度有效才分配内存
        std::string utf8(static_cast<std::size_t>(need), '\0');  // 建立大小恰好够用的字节串
        WideCharToMultiByte(CP_UTF8, 0, screen.c_str(), size, &utf8[0], need, nullptr, nullptr);  // 第二次调用执行编码转换
        std::string fixed;  // 准备保存处理换行后的字节
        fixed.reserve(utf8.size());  // 提前预留容量，减少追加时扩容
        for (char ch : utf8) {  // 按字节扫描转换结果
            if (ch != '\r') {  // 去掉回车，避免文本模式输出时重复添加
                fixed.push_back(ch);  // 保留其他字节，包括换行符
            }  // 结束条件分支
        }  // 结束遍历循环
        std::fwrite(fixed.data(), 1, fixed.size(), stdout);  // 按实际字节数写入标准输出
    }  // 结束条件分支
}  // 结束Console::present 函数

std::wstring Console::format(const Step& step, const Items& a, const Stats& stats,  // 组合当前动作、数组和统计数据
                             const Playback& pb) const {  // 接收播放器的暂停和速度状态
    return formatFrame(step, a, stats, pb, measure(), color_);  // 把实时尺寸和颜色开关传给静态排版函数
}  // 结束 Console::format

// 着色只切换前景色，当前执行行的背景贯穿整行。
std::wstring Console::highlight(const std::wstring& text) {  // 为单行 C++ 源码添加简单语法着色
    std::wstring out;  // 保存插入控制序列后的源码
    const wchar_t* normal = L"\x1b[38;2;212;224;240m";  // 指定普通文字的浅色前景
    out += normal;  // 先应用默认前景色
    for (std::size_t i = 0; i < text.size();) {  // 按字符扫描，步长由当前单词长度决定
        if (!std::iswalnum(text[i]) && text[i] != L'_') {  // 遇到空格或标点等非单词字符
            out += text[i++];  // 原样输出该字符并前进一位
            continue;  // 跳过后续语句，进入下一轮循环
        }  // 结束条件分支
        const auto start = i++;  // 记录单词起点并跳过首字符
        while (i < text.size() && (std::iswalnum(text[i]) || text[i] == L'_')) ++i;  // 连续读取字母、数字和下划线
        const auto word = text.substr(start, i - start);  // 截取完整单词供分类
        const wchar_t* tint = nullptr;  // 空指针表示沿用默认色
        if (word == L"int" || word == L"bool" || word == L"void" || word == L"const" ||  // 判断基本类型和限定符
            word == L"if" || word == L"for" || word == L"while" || word == L"break" ||  // 继续识别条件、循环和跳转词
            word == L"return" || word == L"static_cast") tint = L"\x1b[38;2;218;152;255m";  // 这些关键字与显式转换使用紫色
        else if (std::iswdigit(word.front()) || word == L"true" || word == L"false" ||  // 数字和布尔字面量进入常量分支
                 word == L"__LINE__") tint = L"\x1b[38;2;250;170;95m";  // 源码行号宏也用橙色表示
        else if (i < text.size() && text[i] == L'(') tint = L"\x1b[38;2;99;191;255m";  // 紧跟左括号的单词按函数名着色
        else if (std::iswupper(word.front())) tint = L"\x1b[38;2;86;216;207m";  // 首字母大写的名称按类型着色
        if (tint) out += tint;  // 有特殊颜色时先输出颜色码
        out += word;  // 追加原始单词
        if (tint) out += normal;  // 结束该单词后恢复正常颜色
    }  // 结束遍历循环
    return out;  // 返回带着色指令的源码行
}  // 结束Console::highlight 函数

std::wstring Console::drawBars(const Step& step, const Items& a, const Playback& pb,  // 为当前可见的一段数组绘制横条
                               int first, int count, int visible, int cols, bool color) {  // 指定显示范围、窗口宽度和是否使用颜色
    std::wstring out;  // 按行累加条形图
    const wchar_t* orange = color ? L"\x1b[38;2;250;162;57m" : L"";  // 操作中的数值用橙色显示
    const wchar_t* reset = color ? L"\x1b[0m" : L"";  // 颜色关闭时不插入重置指令
    const wchar_t* newline = color ? L"\x1b[K\r\n" : L"\r\n";  // 彩色模式换行前清掉旧行尾
    // 每个不同值占一档。整数步长保证相邻两档相差相同的字符列数。
    const int width = std::max(1, cols - 9);  // 为数值和分隔符预留列数，至少保留一格
    const int levels = std::max(1, static_cast<int>(pb.levels.size()));  // 等级数至少取一，防止除零
    const int stride = width / levels;  // 计算相邻数值等级之间相差的列数
    for (int i = first; i < first + count; ++i) {  // 只处理当前能显示的记录
        const int value = a[i].key;  // 读取当前记录的排序关键字
        int rank = 1;  // 最小值对应第一级
        for (int level : pb.levels) {  // 扫描已升序去重的关键字表
            if (level >= value) break;  // 遇到当前值时停止累加
            ++rank;  // 每遇到一个更小值就提高一级
        }  // 结束遍历循环
        const int len = stride ? rank * stride : std::max(1, rank * width / levels);  // 能等距绘制就乘步长，否则按比例压缩且至少占一格
        const bool highlighted = i == step.left.index || i == step.right.index;  // 判断当前记录是否参与本次操作
        // 用背景色铺满字符单元，柱体之间不会留下字形缝隙。
        const wchar_t* fill = highlighted ? L"\x1b[48;2;250;162;57m" : L"\x1b[48;2;0;177;211m";  // 参与操作的条为橙色，其余为蓝色
        std::wstring bar;  // 暂存这一条的绘制结果
        if (color) bar = fill + spaces(len) + reset;  // 彩色模式用带背景色的空格组成横条
        else bar = std::wstring(len, L'█');  // 无颜色支持时改用实心方块字符
        if (highlighted) out += orange;  // 同时突出显示被操作的数值
        const auto label = std::to_wstring(value);  // 把整数转成宽字符串
        out += spaces(5 - textWidth(label)) + label + L" ";  // 左侧补空格，数值按五列右对齐
        out += reset;  // 数值标签结束后取消着色
        out += L"│" + bar;  // 添加竖线分隔数值与横条
        out += newline;  // 本条绘制完成，准备下一行
    }  // 结束遍历循环
    for (int i = count; i < visible; ++i) out += newline;  // 不足一屏的部分补空行，固定底部控制栏
    return out;  // 返回完整条形图
}  // 结束 Console::drawBars

std::wstring Console::formatFrame(const Step& step, const Items& a, const Stats& stats,  // 拼装完整动画画面，便于单独测试排版
                                  const Playback& pb, Size size, bool color) {  // 传入播放状态及指定的终端尺寸和颜色能力
    const int n = static_cast<int>(a.size());  // 计算记录总条数
    const auto& source = Catalog::source(step.active);  // 从目录取得当前算法的源码行表
    const int lines = static_cast<int>(source.size());  // 统计可以显示的源码行数
    // 标题、上下间距和底部按钮共占四行。把柱区空余的行留给源码。
    const int codeRows = std::max(5, std::min(lines, size.rows - n - 4));  // 给数组和控件预留空间后决定代码区高度，至少五行
    const int visible = std::max(1, size.rows - codeRows - 4);  // 分配条形图可见行数，至少一行
    const int active = std::max(0, step.left.index >= 0 ? step.left.index : step.right.index);  // 优先跟随左操作数，缺失时使用右操作数或零
    const int first = std::clamp(active - visible / 2, 0, std::max(0, n - visible));  // 让活动项尽量居中，滚动范围不超出数组
    const int count = std::min(n, visible);  // 实际绘制数量不能超过记录数
    const bool done = step.action == Action::Done;  // 判断是否切换为完成画面
    const wchar_t* reset = color ? L"\x1b[0m" : L"";  // 按颜色支持选择样式重置串
    const wchar_t* cyan = color ? L"\x1b[38;2;0;177;211m" : L"";  // 为算法名称等标题准备青色
    const wchar_t* newline = color ? L"\x1b[K\r\n" : L"\r\n";  // 换行时按需擦除旧画面残留
    std::wstring name = Catalog::info(step.active).title;  // 查找当前算法的显示名称

    const std::wstring summary[] = {  // 组装左侧统计面板的五行内容
        name, L"", L"比较次数  " + std::to_wstring(stats.comparisons),  // 算法名后空一行，再列累计比较次数
        L"交换次数  " + std::to_wstring(stats.swaps),  // 显示累计交换次数
        L"移动次数  " + std::to_wstring(stats.moves())  // 显示两类数组写入的总和
    };  // 结束初始化列表
    std::wstring out;  // 准备按显示顺序拼接整帧
    int desiredWidth = 94;  // 给源码面板预设期望宽度
    for (const auto& line : source) {  // 检查每行源码实际占用的屏幕列数
        desiredWidth = std::max(desiredWidth, textWidth(line.text) + 7);  // 为行号和标记另留七列，保留最大值
    }  // 结束遍历循环
    const int panel = std::clamp(size.cols - 21, 18, desiredWidth);  // 结合窗口剩余空间约束面板宽度
    const int codeColumn = std::max(0, size.cols - panel - 1);  // 计算右侧源码区的起始列
    int focus = done ? lines - 1 : 0;  // 初始帧看开头，完成帧看末尾
    for (int i = 0; i < lines; ++i) {  // 遍历源码索引以匹配真实文件行号
        if (source[i].number == step.line) focus = i;  // 将 __LINE__ 对应的行作为显示焦点
    }  // 结束遍历循环
    const int top = std::clamp(focus - codeRows / 2, 0, std::max(0, lines - codeRows));  // 在不越界的前提下把焦点放到面板中间
    for (int i = 0; i <= codeRows; ++i) {  // 第零行是标题，其余为源码行
        if (!i) out += cyan;  // 第一行算法名使用青色
        out += padRight(i < 5 ? summary[i] : L"", codeColumn);  // 左侧统计不足时用空白补齐到源码起始列
        if (!i) {  // 第一行显示源码文件名
            if (color) out += L"\x1b[48;2;21;34;54m\x1b[38;2;154;191;222m";  // 设置文件标题的背景和前景
            out += padRight(L"  Algorithms.cpp", panel);  // 在文件名右侧补齐整列
        } else if (top + i - 1 < lines) {  // 判断当前位置是否还有源码可显示
            const auto& line = source[top + i - 1];  // 减一扣除标题占用的一行
            const bool current = !done && top + i - 1 == focus;  // 完成帧不再高亮某个操作
            if (color) out += current ? L"\x1b[48;2;10;66;83m\x1b[38;2;70;226;255m"  // 当前行使用更亮的背景和文字
                                      : L"\x1b[48;2;10;18;31m\x1b[38;2;116;140;169m";  // 普通行使用较暗的配色
            out += current ? L">" : L" ";  // 用箭头标记当前执行行，纯文本模式也能看到
            const auto number = std::to_wstring(line.number);  // 把物理行号转换为文字
            out += spaces(4 - textWidth(number)) + number + L"  ";  // 将行号右对齐到四列再加间隔
            auto text = line.text;  // 复制源码文本，以免修改缓存中的原文
            const int limit = panel - 7;  // 减去行号、箭头和间隔的总宽度
            if (textWidth(text) > limit) {  // 行过长时先尝试节省缩进
                text.erase(0, text.find_first_not_of(L' '));  // 删除行首空格
                if (textWidth(text) > limit) text = text.substr(0, limit - 3) + L"...";  // 仍然放不下则截短并加省略号
            }  // 结束条件分支
            out += color ? highlight(text) : text;  // 支持颜色时为关键字着色，否则显示原文
            out += spaces(limit - textWidth(text));  // 补满源码区剩余列数
        }  // 结束备选分支
        out += reset;  // 取消本行样式，避免影响下一行
        out += newline;  // 结束本行
    }  // 结束遍历循环
    out += newline;  // 在上方面板和柱状图之间留空

    out += drawBars(step, a, pb, first, count, visible, size.cols, color);  // 把条形图接到上方信息区下面
    out += newline;  // 在图形和控制栏之间留出间距
    if (color) out += L"\x1b[2K";  // 绘制控件前擦除整行旧内容
    if (done) {  // 排序完成后只显示返回按钮
        const std::wstring back = L"[ 返回算法选择 ]";  // 设置结束页按钮文字
        out += spaces((size.cols - textWidth(back)) / 2) + back;  // 计算左边距，使按钮居中
    } else {  // 上面的条件不成立时走这里
        const int track = trackWidth(size.cols);  // 读取当前窗口对应的轨道宽度
        const int pos = ((pb.speedTenths - 5) * (track - 1) + 7) / 15;  // 将十分之一倍速映射到轨道位置，和点击换算对应
        out += spaces((size.cols - 23 - track) / 2);  // 为整组播放控件计算居中空白
        if (color) out += pb.paused ? L"\x1b[30;48;2;0;177;211m" : L"\x1b[30;48;2;250;162;57m";  // 用不同背景色提示可开始或暂停
        out += pb.paused ? L"[ 开始 ]" : L"[ 暂停 ]";  // 文字显示点击后会执行的操作
        out += reset;  // 按钮绘制后恢复正常颜色
        out += L"   倍速  ";  // 添加滑块前的文字标签
        if (color) {  // 支持颜色时使用背景色绘制轨道
            out += L"\x1b[48;2;0;177;211m" + spaces(pos);  // 用蓝色表示滑块左边的长度
            out += L"\x1b[48;2;250;162;57m ";  // 橙色单格代表滑块当前位置
            out += L"\x1b[48;2;42;66;98m" + spaces(track - pos - 1) + reset;  // 右侧剩余部分用暗色填满
        } else {  // 上面的条件不成立时走这里
            out += std::wstring(pos, L'=') + L"o" + std::wstring(track - pos - 1, L'-');  // 纯文本模式用等号、圆点和短横线绘制
        }  // 结束备选分支
        out += L"  " + std::to_wstring(pb.speedTenths / 10) + L"." +  // 除以十得到倍速整数部分
               std::to_wstring(pb.speedTenths % 10) + L"x";  // 取余得到小数位并追加倍速单位
        if (size.cols >= 76) out += L"  [ 返回 ]";  // 窗口足够宽才显示额外的返回按钮
    }  // 结束备选分支
    out += L"\r\n";  // 保留末尾换行供输出端处理
    return out;  // 返回整帧文字，交给 present 输出
}  // 结束 Console::formatFrame

int Console::textWidth(const std::wstring& s) {  // 估算文字在控制台占用的列数
    int width = 0;  // 从零开始累计宽度
    for (wchar_t c : s) {  // 依次读取每个宽字符
        width += (c >= 0x2E80) ? 2 : 1;  // 按码值粗略估计中文占两列，其余占一列
    }  // 结束遍历循环
    return width;  // 返回估算的显示宽度
}  // 结束Console::textWidth 函数

std::wstring Console::padRight(const std::wstring& s, int width) {  // 把文字左对齐到指定列宽
    const int w = textWidth(s);  // 先按可见列数测量
    if (w >= width) {  // 已经达到或超过目标宽度
        return s;  // 直接保留原文，不截断
    }  // 结束条件分支
    return s + spaces(width - w);  // 在右边补足差额
}  // 结束Console::padRight 函数

std::wstring Console::padCenter(const std::wstring& s, int width) {  // 让文本在目标宽度内居中
    const int w = textWidth(s);  // 取得文字实际占用的列数
    if (w >= width) {  // 没有可分配的空白时
        return s;  // 保留原字符串
    }  // 结束条件分支
    const int left = (width - w) / 2;  // 取剩余空间的一半作为左边距
    return spaces(left) + s + spaces(width - w - left);  // 左右补空格，多出的一列留在右侧
}  // 结束Console::padCenter 函数

std::wstring Console::spaces(int count) {  // 创建指定长度的空白串
    return std::wstring(count > 0 ? static_cast<std::size_t>(count) : 0, L' ');  // 负数先归零，避免转成巨大的无符号长度
}  // 结束Console::spaces 函数
