#pragma once  // 同一编译单元只包含本头文件一次
#include "Types.h"  // 引入各模块共用的记录和配置类型
#include <array>  // 引入定长数组
#include <functional>  // 引入回调函数包装和引用工具

struct Measurement {  // 保存一个算法完成所有轮次后的测量结果
    Row row;  // 保存算法编号、详细统计和校验结果
    std::array<Count, 5> nanos{};  // 固定五个槽位，单位为纳秒
    std::optional<Count> median;  // 未取得有效结果时中位数可以为空
    std::wstring error;  // 非空时记录失败阶段及原因
};  // 结束Measurement 类型定义

struct RankEntry {  // 一条排名记录，用下标关联原结果
    std::size_t index;  // 指回原结果数组的位置
    std::optional<Count> value;  // 本次排名指标值，缺测时为空
    int place{};  // 排名从一开始，零表示暂无名次
};  // 结束RankEntry 类型定义

class Benchmark {  // 统一提供批量测量和排名功能
public:  // 以下接口可由类外调用
    struct Task { Algo algo; int round; };  // 用算法和轮次唯一描述一项工作
    struct Status {  // 供界面读取的进度信息
        int finished = 0;  // 已处理的任务总数
        std::vector<std::optional<Task>> active;  // 每个线程一个槽位，空值表示空闲
    };  // 结束Status 类型定义
    using Monitor = std::function<void(const Status&)>;  // 接收只读进度快照的回调类型
    using Progress = std::function<void(int, Algo)>;  // 报告轮次和算法的回调类型
    static std::vector<Measurement> run(const Sample& sample, const std::vector<Algo>& candidates,  // 对同一样本测试多种算法
                                        const Progress& progress = {}, int workers = 1,  // 允许省略进度回调，默认串行执行
                                        const Monitor& monitor = {});  // 监视整个任务状态的回调也可省略
    static Count median5(std::array<Count, 5> times);  // 把五次测量的副本排序后取中间值
    static std::vector<RankEntry> rank(const std::vector<Measurement>& results, char metric);  // 按指标编号返回排序后的名次表
private:  // 以下成员只供类内部使用
    static std::optional<Count> value(const Measurement& m, char metric);  // 从一份测量中提取指定指标，可能缺测
};  // 结束Benchmark 类型定义
