#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using Count = std::uint64_t;

// 核心数据结构
// 单条记录
struct Item {
	std::int32_t key{};// 排序的关键字
	int origin{};// 初始编号，排序过程中跟随 key 移动
};

// 记录集合
using Items = std::vector<Item>;

// 枚举值从 1 起，对应 Catalog 的表下标加一。菜单显示顺序另见 App::choose 的 list。
enum class Algo {
    Bubble = 1,
    Insertion,
    Selection,
    Quick,
    Merge,
    Heap,
    Binary,
    Hybrid,
    Shell,
    Intro,
    Tim
};

// 排序运行配置
struct RunConfig {
    Algo algo{Algo::Bubble};
    bool requireStable{false};
};

// 动作里的值来自哪个区域：主数组、临时数组、暂存键、基准、桶
enum class Area { Main, Temp, Held, Pivot, Bucket, None };

enum class Action { Start, Compare, Swap, Temp, Write, Pivot, Local, Fixed, Decide, Done };

// 动作中的操作数：类型、下标和值
struct Ref {
    static Ref at(const Items& a, int i) { return {Area::Main, i, a[i]}; }
    Area area{Area::None};
    int index{-1};
    Item value{};
};

// 多算法比较中的排行榜特征
struct Stats {
    Count comparisons{};//  比较次数
    Count swaps{};//    交换次数
    Count mainWrites{};//   主数组写入次数
    Count tempWrites{};//	临时数组写入次数    
    // 每写入一个数组元素算一次移动，交换写两次，局部变量暂存不计。
    Count moves() const { return mainWrites + tempWrites; }
    Count calls{};//	函数调用次数
	Count loops{};//	循环体执行次数
    Count liveBytes{};//	当前登记的辅助空间
    Count peakBytes{};//	辅助空间峰值
    int activeDepth{};//	当前递归深度
    int maxDepth{};//	最大递归深度
};

// 描述当前发生的动作
// 通知给播放器的一帧动作：做什么、哪个算法、教学行号、两个操作数和作用区间
struct Step {
    Action action{Action::Start};
    Algo active{Algo::Bubble};
	int line{ 0 };// Algorithms.cpp 实际行号
    Ref left{};
    Ref right{};
    int lo{-1};
    int hi{-1};
};

// 保存一次校验的结果
struct Check {
    bool ordered{};//是否已确认有序
    bool sameRecords{};//	是否已确认记录完整
    bool ok{};//	最终是否校验通过
    // 空表示没有同键、无法观察；true 表示本次保序；false 表示本次失序
    std::optional<bool> observedStable;//本次实际观察到的稳定性
    int firstBad{-1};//	发现的第一个异常位置
    std::string message;//	校验结果说明
};

// 基类
// 待排序的样本
struct Sample {
    Count id{0};
    Items original;
    std::wstring description;
};

// 一次运行的汇总：请求的算法、计数、校验结论、是否承诺稳定
struct Row {
	Algo requested{ Algo::Bubble };//	本次请求执行的算法
    Stats stats{};//	本次运行的统计结果
    Check check{};//本次运行的校验结论
    bool guaranteed{false};//	算法是否承诺稳定
    std::string failure;//	运行失败的说明
};

// 排序运行结果
struct RunResult {
    Items output;//	排序完成后的数组
    Row row;//	本次算法运行汇总
    bool cancelled{false};//	是否被用户取消
};

// 程序页面：主菜单、数据、选算法、播放
enum class Page { Home, Data, Choose, Play, Exit };

// 用户在播放中按 B 取消时抛出，由 Runner 捕获后把结果标记为 cancelled
struct Cancelled {};

class IStepSink {
public:
    virtual ~IStepSink();
    virtual void onStep(const Step& step, const Items& a, const Stats& stats) = 0;
};

// 播放器的显示状态，Console 只读
struct Playback {
    std::vector<int> levels; // 原始样本中互不重复的数值，按升序排列
    bool paused{true};
    int speedTenths{10}; // 以 0.1 倍为一档
    int delayMs() const { return (1500 + speedTenths / 2) / speedTenths; }
};
