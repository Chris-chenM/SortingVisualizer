#include "App.h"  
#include <algorithm>  

// 创建菜单时接收标题和最小宽度
Menu::Menu(Console& console, const std::wstring& title, int minWidth)  
    : io(console), size(io.measure()), contentWidth(minWidth) {  
    lines.emplace_back();  // 建立首行，后面才能安全调用 back
    if (io.color()) lines.back() += L"\x1b[96m";  // 亮青色
    label(title); 
    if (io.color()) lines.back() += L"\x1b[0m";  // 白色
    if (!title.empty()) next(2);  
} 

// 拼接文本      
void Menu::label(const std::wstring& text) {  
    lines.back() += text;  // 把文字拼接到最后一行
    x += Console::textWidth(text);  
    contentWidth = std::max(contentWidth, x);  
}  

// 向下移动指定行数，并回到行首
void Menu::next(int count) {  
    y += count;  
    lines.resize(y + 1); 
    x = 0;  
}  

void Menu::button(int id, const std::wstring& title, bool selected, int width) {  // 生成按钮文字并保存点击范围
    std::wstring text;
    if (width) {  // 指定宽度时采用紧凑样式
        if (selected) text = L"*" + title;
        else text = L" " + title;
        text.append(std::max(0,width-1-Console::textWidth(text)), L' ');  // 留一列间距，文字过长时不补空格
    } else {
        if (selected) text = L"[* " + title + L" ]";
        else text = L"[  " + title + L" ]";
    }
    hits.push_back({id,x,y,Console::textWidth(text)});  // 移动光标前记录按钮左上角和宽度
    if (io.color()) {
        if (selected) lines.back() += L"\x1b[30;106m";
        else lines.back() += L"\x1b[97;44m";
    }
    label(text); 
    if (io.color()) lines.back() += L"\x1b[0m"; 
    label(L" ");  
}  

// 显示菜单 -> 等待用户点击按钮 -> 然后返回被点击的按钮编号
int Menu::wait(Align align) {  
    // 计算菜单显示位置
    const int left = std::max(0, (size.cols - contentWidth) / 2);  // 将剩余列数平分，内容过宽时从左边开始
    int top = 0;  // 置顶模式不需要上边距
    if (align == Align::Center) {  // 仅居中模式需要计算垂直偏移
        top = std::max(0, (size.rows - (y + 1)) / 2); 
    }  

    // 拼接菜单内容
    std::wstring centered; 
    if (io.color()) centered = L"\x1b[0m\x1b[2J\x1b[H";  // 重置样式、清屏并把光标移到左上角
    for (int i = 0; i < top; ++i) centered += L"\r\n"; 
    for (int i = 0; i <= y; ++i) {  
        if (i > 0) centered += L"\r\n";  
        if (!lines[i].empty()) centered.append(left, L' ');  // 只给非空行添加左边距
        centered += lines[i];  
    } 

    // 检查窗口大小并显示菜单
    const bool fits = size.cols >= 76 && size.rows > y;  // 检查最小列数和页面所需行数
    if (fits) io.present(centered);
    else io.present(L"请放大控制台窗口");
    
    // 等待鼠标点击
    if (!io.interactive()) return 0;  // 没有交互输入时直接返回，避免无限等待
    while (true) {
        auto p = io.click();  // 读取事件
        if (p.x == -2) return 0;  // 输入不可用时按返回处理
        auto current = io.measure();  // 重新读取当前窗口大小
        if (p.x < 0 || current.cols != size.cols || current.rows != size.rows) return -1;  // 窗口变化时返回特殊值，让调用方重新布局
        if (!fits) continue;  
    
        // 转换鼠标坐标
        p.x -= left; 
        p.y -= top;  

    // 判断点击了哪个按钮
        for (const Hit& hit : hits) { 
            if (hit.y == p.y && p.x >= hit.x && p.x < hit.x + hit.width) { 
				return hit.id; // 返回被点击按钮的编号
            } 
        }  
    } 
}  
