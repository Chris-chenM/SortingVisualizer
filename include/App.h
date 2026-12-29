#pragma once  
#include "Console.h" 
#include "Runner.h"  
#include "Benchmark.h" 
#include "DataFactory.h" 

// 菜单负责排版、绘制和识别点击
class Menu {  
public:  
    Menu(Console& console, const std::wstring& title, int minWidth = 0);  // 构造时绑定控制台，默认不额外限制宽度
    void label(const std::wstring& text);  // 向当前行追加文字
    void next(int count = 1);  // 默认向下移动一行
    void button(int id, const std::wstring& title, bool selected = false, int width = 0);  // 登记按钮编号、标题、选中状态和可选宽度
    enum class Align { Center, Top };  // 垂直居中 or 顶部对齐
    int wait(Align align = Align::Center);  // 显示菜单并返回点击编号，默认居中
private: 
    struct Hit { int id, x, y, width; };  // 保存一个按钮的点击区域信息
    Console& io; 
    Console::Size size;  // 保存布局时测得的行列数
    int contentWidth, x = 0, y = 0;  // 记录内容宽度和当前写入位置
    std::vector<std::wstring> lines; // 每个元素保存一行，包括颜色控制码
    std::vector<Hit> hits;  // 按钮群
}; 

// App 是程序的顶层控制器，负责菜单、演示和性能测试的调度 
class App {  
public:  
    int run();  
private:  
    Console io;  
    void chooseDemo();  // 进入单算法演示选择页
    std::vector<Algo> chooseAlgorithms(bool comparison, std::vector<Algo> selected);  // 按模式单选或多选，返回选中的算法列表
    void compare(const GenerateOptions& options, int workers);  // 按数据配置和线程数运行性能测试
    void generate();  // 让用户选择规模、分布及线程数
    void play(Algo algo);  // 用固定样本演示一个算法
    void ranking(const std::vector<Measurement>& results, int workers);  // 用已有测试结果生成排名页
}; 
