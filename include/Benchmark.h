#pragma once
#include "Types.h"
#include <array>
#include <functional>

// 每个算法对应一份测量结果，耗时和操作次数分轮采集。
struct Measurement {
    Row row;
    std::array<Count, 5> nanos{};  // 五轮计时的原始值，单位为纳秒
    std::optional<Count> median;  // 测试成功后才有中位数
    std::wstring error;
};

// 排名只保存原结果的下标，切换指标时不用移动测量数据。
struct RankEntry {
    std::size_t index;
    std::optional<Count> value;
    int place{};  // 同值并列，0 表示未参与排名
};

class Benchmark {
public:
    // 一个任务对应某个算法的一轮测试。
    struct Task { Algo algo; int round; };
    struct Status {
        int finished = 0;
        std::vector<std::optional<Task>> active;  // 每个工作线程占一格，空值表示空闲
    };
    // Monitor 报告整体进度，Progress 仅在串行模式下提示即将执行的任务。
    using Monitor = std::function<void(const Status&)>;
    using Progress = std::function<void(int, Algo)>;
    // 按指定线程数运行整批测试，所有算法使用同一份原始样本。
    static std::vector<Measurement> run(const Sample& sample, const std::vector<Algo>& candidates,
                                        const Progress& progress = {}, int workers = 1,
                                        const Monitor& monitor = {});
    static Count median5(std::array<Count, 5> times);  // 取五次耗时的中位数
    static std::vector<RankEntry> rank(const std::vector<Measurement>& results, char metric);  // 按选定指标从小到大排名
private:
    static std::optional<Count> value(const Measurement& m, char metric);
};
