#pragma once  // 同一编译单元只包含本头文件一次

#include <cstdint>  // 引入固定宽度整数类型
#include <optional>  // 引入可以没有值的返回类型
#include <string>  // 引入普通字符串和宽字符串
#include <vector>  // 引入可动态增长的数组

using Count = std::uint64_t;  // 用 64 位无符号整数保存计数和纳秒数

// 核心数据结构
// 单条记录
struct Item {  // 一条记录同时保存排序关键字和原始位置
    std::int32_t key{};  // 排序的关键字
    int origin{};  // 初始编号，排序过程中跟随 key 移动
};  // 结束Item 类型定义

// 记录集合
using Items = std::vector<Item>;  // 用简短类型名表示动态记录数组

// 枚举值从 1 起，对应 Catalog 的表下标加一。菜单显示顺序另见 App.cpp 中的 algorithms。
enum class Algo {  // 强类型枚举，算法编号与目录顺序一致
    Bubble = 1,  // 冒泡编号从 1 开始，0 留给未知项
    Insertion,  // 直接插入，后续编号自动递增
    Selection,  // 简单选择
    Quick,  // 快速排序
    Merge,  // 归并排序
    Heap,  // 堆排序
    Binary,  // 折半插入
    Hybrid,  // 自适应复合排序
    Shell,  // 希尔排序
    Intro,  // 内省排序
    Tim  // 项目中的蒂姆排序
};  // 结束Algo 类型定义

// 排序运行配置
struct RunConfig {  // 封装一次排序的选择条件
    Algo algo{Algo::Bubble};  // 未指定算法时默认冒泡
    bool requireStable{false};  // 默认不强制要求稳定
};  // 结束RunConfig 类型定义

// 动作里的值来自哪个区域：主数组、临时数组、暂存键、基准、桶
enum class Area { Main, Temp, Held, Pivot, Bucket, None };  // 区分主数组、临时区、暂存值、基准等来源

enum class Action { Start, Compare, Swap, Temp, Write, Pivot, Local, Fixed, Decide, Done };  // 标识当前帧的操作类型，供绘图分支使用

// 动作中的操作数：类型、下标和值
struct Ref {  // 描述一次操作涉及的记录及其位置
    static Ref at(const Items& a, int i) {  // 静态工具函数，可以直接用 Ref::at 调用
        Ref ref;  // 建立一个操作数描述
        ref.area = Area::Main;  // 标明记录来自主数组
        ref.index = i;  // 保存记录所在下标
        ref.value = a[i];  // 复制当时的值，后续数组变化不影响它
        return ref;  // 返回完整的操作数信息
    }  // 结束at 函数
    Area area{Area::None};  // 默认没有指定来源
    int index{-1};  // 负一表示没有有效下标
    Item value{};  // 保存记录快照
};  // 结束Ref 类型定义

// 多算法比较中的排行榜特征
struct Stats {  // 集中保存一次排序的各项统计
    Count comparisons{};  // 比较次数
    Count swaps{};  // 交换次数
    Count mainWrites{};  // 主数组写入次数
    Count tempWrites{};  // 临时数组写入次数
    // 每写入一个数组元素算一次移动，交换写两次，局部变量暂存不计。
    Count moves() const { return mainWrites + tempWrites; }  // 项目把主数组和临时数组写入之和算作移动次数
    Count calls{};  // 函数调用次数
    Count loops{};  // 循环体执行次数
    Count liveBytes{};  // 当前登记的辅助空间
    Count peakBytes{};  // 辅助空间峰值
    int activeDepth{};  // 当前递归深度
    int maxDepth{};  // 最大递归深度
};  // 结束Stats 类型定义

// 描述当前发生的动作
// 通知给播放器的一帧动作：做什么、哪个算法、教学行号、两个操作数和作用区间
struct Step {  // 一次动画通知携带的动作信息
    Action action{Action::Start};  // 默认构造的帧表示开始
    Algo active{Algo::Bubble};  // 记录当前执行的算法
    int line{ 0 };  // Algorithms.cpp 实际行号
    Ref left{};  // 第一个操作数，默认无来源
    Ref right{};  // 第二个操作数，单目操作可以留空
    int lo{-1};  // 当前区间起点，负一表示未指定
    int hi{-1};  // 当前区间右边界，不含该位置
};  // 结束Step 类型定义

// 保存一次校验的结果
struct Check {  // 记录校验结果和错误位置
    bool ordered{};  // 是否已确认有序
    bool sameRecords{};  // 是否已确认记录完整
    bool ok{};  // 最终是否校验通过
    // 空表示没有同键、无法观察；true 表示本次保序；false 表示本次失序
    std::optional<bool> observedStable;  // 本次实际观察到的稳定性
    int firstBad{-1};  // 发现的第一个异常位置
    std::string message;  // 校验结果说明
};  // 结束Check 类型定义

// 待排序的样本
struct Sample { 
    Count id{0};  // 标记这批样本的编号
    Items original;  // 保存待排序的原始数据
    std::wstring description;  // 待排序数据的特点
}; 

// 一次运行的汇总：请求的算法、计数、校验结论、是否承诺稳定
struct Row {  // 汇总一种算法的统计和检验结果
    Algo requested{ Algo::Bubble };  // 本次请求执行的算法
    Stats stats{};  // 本次运行的统计结果
    Check check{};  // 本次运行的校验结论
    bool guaranteed{false};  // 算法是否承诺稳定
    std::string failure;  // 运行失败的说明
};  // 结束Row 类型定义

// 排序运行结果
struct RunResult {  // 一次演示结束后交给上层的信息
    Items output;  // 排序完成后的数组
    Row row;  // 本次算法运行汇总
    bool cancelled{false};  // 是否被用户取消
};  // 结束RunResult 类型定义

// 用户在播放中按 B 取消时抛出，由 Runner 捕获后把结果标记为 cancelled
struct Cancelled {};  // 空类型用作取消信号，便于单独捕获

// 基类：排序动作接收接口
class IStepSink {  // 动画接收者的抽象接口
public:  // 以下接口可由类外调用
    virtual ~IStepSink();  // 使派生对象能通过基类指针正确析构
    virtual void onStep(const Step& step, const Items& a, const Stats& stats) = 0;  // 纯虚函数，接收者必须实现如何处理一帧
};  // 结束IStepSink 类型定义

// 播放器的显示状态，Console 只读
struct Playback {  // 绘制和控制动画所需的播放状态
    std::vector<int> levels;  // 原始样本中互不重复的数值，按升序排列
    bool paused{true};  // 默认先显示初始帧，等待开始
    int speedTenths{10};  // 以 0.1 倍为一档
    int delayMs() const { return (1500 + speedTenths / 2) / speedTenths; }  // 以一倍速 150 毫秒为基准，整数除法前加半个除数做四舍五入
};  // 结束Playback 类型定义
