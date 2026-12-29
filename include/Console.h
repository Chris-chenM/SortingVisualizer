#pragma once  

#include <string>  

#include "Types.h"  

// 终端初始化与整屏刷新
// Windows 控制台的显示和输入
class Console {  
public:  
    struct Size {  // 窗口大小
        int cols{0};  // 水平方向的列数
        int rows{0};  // 垂直方向的行数
    };  

    Console(); 
    ~Console();  

    
    Console(const Console&) = delete;  // 禁止拷贝构造
    Console& operator=(const Console&) = delete;  // 禁止拷贝赋值

    // 读取当前可见窗口的尺寸
    Size measure() const;  

    // 把一整帧写到左上角；调用方负责每行等宽并用空格擦掉旧内容
    void present(const std::wstring& screen) const;  // 将已拼好的画面一次提交给输出端

    struct Point { int x, y; };  // 保存点击的列号和行号
    Point click() const;  // 阻塞等待菜单输入，负坐标表示特殊事件
    bool color() const { return color_; }  // 查询能否输出颜色控制序列
    static int textWidth(const std::wstring& s);  // 估算字符串占用的屏幕列数
    class PlaybackInput {  // 嵌套类，负责在对象存活期间管理输入模式
    public:  // 以下接口可由类外调用
        PlaybackInput();  // 构造时保存输入模式并尝试启用鼠标事件
        ~PlaybackInput();  // 析构时恢复之前的输入配置
        PlaybackInput(const PlaybackInput&) = delete;  // 禁止复制这份输入模式管理权
        PlaybackInput& operator=(const PlaybackInput&) = delete;  // 禁止赋值覆盖原先保存的配置
    private:  // 以下成员只供类内部使用
        unsigned long original_{};  // 保存修改前的控制台输入标志位
        bool changed_{};  // 仅在设置成功后才需要恢复
    };  // 结束PlaybackInput 类型定义
    static constexpr int sliderEvent = 0x10000; // 与键盘字符区分
    static int buttonKey(int x, int y, Size size, bool done = false);  // 将控制栏坐标翻译成按键或滑块事件
    std::optional<int> pollKey(bool done = false);  // 非阻塞检查输入，没有操作时返回空值
    // 输出是不是真正的控制台（重定向/管道时为 false，播放时不等待按键）
    bool interactive() const;  // 检查输入端和输出端是否都连接到控制台

    // 拼出一帧完整画面，不直接输出；present 负责真正写屏幕
    std::wstring format(const Step& step, const Items& a, const Stats& stats,  // 结合当前动作、数组和统计生成画面
                        const Playback& pb) const;  // 读取播放状态，不修改控制台成员

    static std::wstring formatFrame(const Step& step, const Items& a, const Stats& stats,  // 静态排版函数，测试时可以直接指定窗口参数
                                    const Playback& pb, Size size, bool color);  // 指定播放状态、窗口尺寸和颜色开关

private:  // 以下成员只供类内部使用
    bool draggingSpeed_{};  // 记录鼠标是否正在拖动倍速滑块
    static std::wstring drawBars(const Step& step, const Items& a, const Playback& pb,  // 根据数值等级和当前操作绘制横向条形图
                                 int first, int count, int visible, int cols, bool color);  // 指定首项、条数、可见行数、列数和颜色
    static std::wstring highlight(const std::wstring& text);  // 为代码单词添加颜色控制序列
    static int trackWidth(int cols);  // 按可用列数计算滑动条长度
    unsigned long outputMode_{};  // 缓存原始输出模式，退出时恢复
    bool color_{};  // 记录是否成功开启终端颜色支持
    // 按显示宽度右补空格 / 居中
    static std::wstring padRight(const std::wstring& s, int width);  // 在文字右边补空格对齐列宽
    static std::wstring padCenter(const std::wstring& s, int width);  // 在文字左右分配空白用于居中
    static std::wstring spaces(int count);  // 生成指定列数的空格

    unsigned int oldOutput_{0}; // 原输出代码页
    unsigned int oldInput_{0};  // 原输入代码页
    bool cursorVisible_{true};  // 原光标可见性
};  // 结束Console 类型定义
