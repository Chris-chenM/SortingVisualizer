#include "Benchmark.h"  // 引入性能测量与排名接口
#include "Algorithms.h"  // 引入排序算法类
#include "Catalog.h"  // 引入算法目录和源码行信息
#include "Ops.h"  // 引入排序操作与作用域统计工具
#include "Verifier.h"  // 引入结果校验接口
#include <chrono>  // 引入时钟和时间单位
#include <future>  // 引入异步任务与完成状态
#include <mutex>  // 引入互斥锁和自动加锁工具
#include <stdexcept>  // 引入标准异常类型

Count Benchmark::median5(std::array<Count, 5> times) {  // 按值传入五次耗时，排序不改变原始轮次顺序
    for (std::size_t i = 1; i < times.size(); ++i) {  // 把下一项插入左侧已排好的前缀
        for (auto j = i; j > 0 && times[j] < times[j - 1]; --j) {  // 只要左边更大就继续向前交换
            std::swap(times[j], times[j - 1]);  // 交换相邻时间，使较小值前移
        }  // 结束遍历循环
    }  // 结束遍历循环
    return times[2];  // 下标二对应五个数中第三小的数，可降低极端耗时的影响
}  // 结束Benchmark::median5 函数

// 第 0 轮只预热，第 1～5 轮计时，第 6 轮单独统计操作次数。
static void runOne(const Sample& sample, Measurement& m, int round) {  // 一个任务只跑一个算法的一轮，结果写入 m
    Algorithms algorithms;  // 本轮独立创建算法对象
    Verifier verifier;  // 准备检查输出记录
    using Clock = std::chrono::steady_clock;  // 用单调时钟测量时间间隔
    auto& row = m.row;  // 通过引用直接更新本轮结果行
    try {  // 内存不足或算法无效时转到对应异常分支
        Items work = sample.original;  // 每轮从相同输入副本开始，复制不计时
        Ops op;  // 本轮的计数器独立于其他任务
        op.reset(round == 6, nullptr, row.requested);  // 第六轮才详细计数，空指针表示所有轮次都不播放动画
        RunConfig cfg{row.requested};  // 按任务指定的算法初始化配置
        const auto start = Clock::now();  // 在正式调用排序前取时间戳
        algorithms.run(work, cfg, op);  // 计时区间只包围算法入口
        const auto end = Clock::now();  // 在校验之前结束计时
        row.check = verifier.verify(sample.original, work, row.guaranteed);  // 预热、计时和统计轮都校验结果
        if (!row.check.ok) {  // 失败时不能把数据计入正常成绩
            m.error = L"校验失败，首个异常下标 " + std::to_wstring(row.check.firstBad);  // 指出最先出错的位置
        } else if (round == 6) {  // 第六轮只采集详细统计
            row.stats = op.totals();  // 复制操作次数、递归深度等数据
        } else if (round > 0) {  // 剩余正轮次为一到五，零号预热不会存入耗时
            m.nanos[round - 1] = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();  // 时间差转成纳秒数，轮次减一对齐数组下标
        }  // 结束备选分支
    } catch (const std::bad_alloc&) {  // 捕获分配工作数组或缓冲区失败的异常
        m.error = L"内存不足";  // 保留易读的失败原因
    } catch (const std::invalid_argument&) {  // 捕获无效参数异常
        m.error = L"算法不可用";  // 说明本算法不能执行
    }  // 结束异常处理
    if (!m.error.empty()) {  // 给所有失败信息加上具体阶段
        std::wstring stage;  // 准备阶段名称
        if (round == 0) stage = L"预热";  // 第零轮先预热，不参与排名
        else if (round == 6) stage = L"计数";  // 第六轮记录操作次数
        else stage = L"计时第 " + std::to_wstring(round) + L" 轮";  // 其余轮次标出计时序号
        m.error = stage + L" " + m.error;  // 将阶段与错误原因拼接
    }  // 结束条件分支
}  // 结束runOne 函数

static void runSerial(const Sample& sample, std::vector<Measurement>& results,  // 单线程依次运行各算法，结果直接写回对应位置
                      const Benchmark::Progress& progress, const Benchmark::Monitor& monitor) {  // 两个回调分别报告单项进度和整体状态
    Benchmark::Status state;  // 建立串行进度表
    state.active.resize(1);  // 串行只有一个活动槽位
    for (int round = 0; round <= 6; ++round) {  // 执行预热、五次计时和一次统计
        // 轮换起点，让不同算法都有机会先执行。
        for (std::size_t i = 0; i < results.size(); ++i) {  // 本轮访问每个算法一次
            Measurement& result = results[(i + round) % results.size()];  // 轮次偏移后取模，轮换先后顺序且不会越界
            if (result.error.empty()) {  // 之前失败的算法跳过余下实际计算
                Algo algo = result.row.requested;  // 取得当前要测的算法
                if (progress) progress(round, algo);  // 回调存在时报告即将执行的任务
                state.active[0] = Benchmark::Task{algo, round};  // 标记唯一工作槽正在执行哪一轮
                if (monitor) monitor(state);  // 通知界面刷新当前状态
                runOne(sample, result, round);  // 在当前线程完成本轮排序
            }  // 结束条件分支
            ++state.finished;  // 跳过的任务也算已处理，避免进度停滞
        }  // 结束遍历循环
    }  // 结束遍历循环
    state.active[0].reset();  // 清空活动任务，表示线程空闲
    if (monitor) monitor(state);  // 发送串行测试最终进度
}  // 结束串行测量 runSerial

// 例如“归并排序第 3 轮”是一项独立任务。每项任务只写自己的结果。
struct Job {  // 任务队列中的一个独立测试单元
    std::size_t algorithmIndex;  // 用于把本任务的结果归回对应算法
    int round;  // 零到六分别对应各测试阶段
    Measurement result;  // 每个任务独占一份结果，避免并发写同一对象
};  // 结束Job 类型定义

struct WorkQueue {  // 工作线程共用的任务表和进度
    std::vector<Job> jobs;  // 启动线程前一次性准备好任务，执行中不扩容
    std::size_t next = 0;  // 下一个尚未领取的任务下标
    std::mutex mutex; // 保护 next 和进度表，排序期间不用持锁
    Benchmark::Status state;  // 记录完成数和各线程手上的任务
};  // 结束WorkQueue 类型定义

static void workerLoop(const Sample& sample, WorkQueue& queue, int id) {  // 每个工作线程运行这段函数，id 指定自己的进度槽
    while (true) {  // 完成一项后继续领取，直到队列耗尽
        std::size_t index;  // 线程私有下标，离开锁的作用域后仍可使用
        {  // 缩小局部变量的作用域，离开时自动析构
            std::lock_guard<std::mutex> lock(queue.mutex);  // 同一时刻只允许一个线程检查并领取任务
            if (queue.next == queue.jobs.size()) return;  // 没有剩余任务就退出，局部锁随返回自动释放
            index = queue.next++;  // 后置自增先取旧下标，再推进共享游标
            const Job& job = queue.jobs[index];  // 只读查看刚领到的任务信息
            queue.state.active[id] = Benchmark::Task{job.result.row.requested, job.round};  // 在锁内更新该线程的活动状态
        } // 离开大括号就解锁，其他线程可以继续领取任务

        Job& job = queue.jobs[index];  // 用刚才的私有下标访问自己独占的任务
        if (job.result.error.empty()) runOne(sample, job.result, job.round);  // 锁外排序，其他线程可同时领取或执行不同任务

        {  // 缩小局部变量的作用域，离开时自动析构
            std::lock_guard<std::mutex> lock(queue.mutex);  // 再次加锁，保护共享进度表
            queue.state.active[id].reset();  // 清空本线程的活动槽，表示任务已经结束
            ++queue.state.finished;  // 在锁内递增共享完成数，避免并发写冲突
        }  // 离开此块时自动解锁，允许其他线程更新进度
    }  // 结束循环
}  // 结束workerLoop 函数

static void executeJobs(const Sample& sample, WorkQueue& queue, const Benchmark::Monitor& monitor) {  // 启动本阶段的工作线程并由主线程刷新进度
    std::vector<std::future<void>> threads;  // 保存异步任务的完成凭据，void 表示没有普通返回值
    int workers = static_cast<int>(queue.state.active.size());  // 活动槽位的数量就是计划启动的线程数
    for (int id = 0; id < workers; ++id) {  // 给每个工作线程分配独立编号
        threads.push_back(std::async(std::launch::async, workerLoop, std::cref(sample), std::ref(queue), id));  // 异步运行工作循环，样本按只读引用、队列按可写引用传递，编号按值复制
    }  // 结束遍历循环

    // 主线程负责刷新界面。只在复制进度时加锁，画面刷新不会阻塞排序。
    for (auto& thread : threads) {  // 所有工作线程已启动，主线程逐个检查完成状态
        while (thread.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready) {  // 每次最多等 50 毫秒，未完成时有机会刷新界面
            if (!monitor) continue;  // 没有界面回调就继续等待
            Benchmark::Status snapshot;  // 准备本地副本，避免绘图时占用共享锁
            {  // 缩小局部变量的作用域，离开时自动析构
                std::lock_guard<std::mutex> lock(queue.mutex);  // 与工作线程使用同一把锁，读取一致的进度
                snapshot = queue.state;  // 只复制状态，不复制任务数据
            }  // 复制完成后释放锁，绘图不占用队列锁
            monitor(snapshot);  // 释放锁以后用副本刷新界面
        }  // 结束循环
        thread.get(); // 取回线程中可能抛出的异常
    }  // 结束遍历循环
    if (monitor) monitor(queue.state);  // 所有任务函数均已结束，此时可直接读取最终状态
}  // 结束executeJobs 函数

static void collectResults(const std::vector<Job>& jobs, std::vector<Measurement>& results) {  // 线程结束后由主线程统一汇总，避免写入冲突
    // 按轮次汇总，先收齐五个时间，最后才能计算中位数。
    for (const Job& job : jobs) {  // 按建表顺序处理任务，无需依赖线程完成顺序
        Measurement& result = results[job.algorithmIndex];  // 回到该算法对应的总成绩
        if (!result.error.empty()) continue;  // 保留首次失败，后续轮次不能覆盖它
        if (!job.result.error.empty() || job.round == 0) {  // 预热用于初始化结果，失败时保留错误详情
            result = job.result;  // 复制完整任务结果
        } else if (job.round <= 5) {  // 一到五轮只提取各自的时间
            int i = job.round - 1;  // 把计时轮次换算为数组位置
            result.nanos[i] = job.result.nanos[i];  // 只写当前时间槽，保留其他轮次
        } else {  // 上面的条件不成立时走这里
            result.row = job.result.row;  // 统计轮只更新汇总行，不覆盖五个时间
        }  // 结束备选分支
    }  // 结束遍历循环
}  // 结束collectResults 函数

static void runPhase(const Sample& sample, std::vector<Measurement>& results,  // 把连续若干轮组织为一个并行阶段
                     WorkQueue& queue, int first, int last, const Benchmark::Monitor& monitor) {  // first 和 last 都包含在本阶段内
    queue.jobs.clear();  // 清掉前一阶段任务，保留累计进度
    queue.next = 0; // 进度表中的已完成数要跨阶段累加
    for (int round = first; round <= last; ++round) {  // 遍历此阶段的轮次
        for (std::size_t i = 0; i < results.size(); ++i) {  // 每一轮为每个算法各建一个任务
            queue.jobs.push_back({i, round, results[i]});  // 保存算法下标、轮次和独立结果副本
        }  // 结束遍历循环
    }  // 结束遍历循环
    executeJobs(sample, queue, monitor);  // 启动线程并等待整批任务完成
    collectResults(queue.jobs, results);  // 全部停止写入后再合并结果
}  // 本阶段所有任务已完成并汇总

std::vector<Measurement> Benchmark::run(const Sample& sample, const std::vector<Algo>& candidates,  // 批量测试入口，接收原始样本和候选算法
                                        const Progress& progress, int workers, const Monitor& monitor) {  // 指定进度通知、线程数和状态监视回调
    if (sample.original.size() < 10001 || sample.original.size() > 100000 || candidates.size() < 2)  // 检查数据量范围及至少两种算法的要求
        throw std::invalid_argument("invalid benchmark batch");  // 非法批次无法进行对比
    std::vector<Measurement> results(candidates.size());  // 按候选算法个数建立结果表
    for (std::size_t i = 0; i < candidates.size(); ++i) {  // 初始化每个算法的记录
        for (std::size_t j = 0; j < i; ++j)  // 与前面登记过的算法逐个核对
            if (candidates[j] == candidates[i]) throw std::invalid_argument("duplicate algorithm");  // 拒绝同一种算法重复参赛
        results[i].row.requested = candidates[i];  // 保存用户请求的算法
        results[i].row.guaranteed = Catalog::guaranteed(candidates[i]);  // 查询算法是否承诺稳定，用于校验和排名
    }  // 结束遍历循环
    if (workers == 1) {  // 单工作线程走串行流程
        runSerial(sample, results, progress, monitor);  // 逐轮测量，无需创建队列和互斥锁
    } else {  // 上面的条件不成立时走这里
        if (workers != 2 && workers != 4 && workers != 6 && workers != 8) {  // 并行模式只接受菜单支持的线程数
            throw std::invalid_argument("invalid worker count");  // 不支持的线程数直接报错
        }  // 结束条件分支
        WorkQueue queue;  // 为本批并行测量创建共享队列
        queue.state.active.resize(workers);  // 每个线程获得一个可显示的活动槽位
        runPhase(sample, results, queue, 0, 0, monitor); // 所有算法完成预热后才能计时
        runPhase(sample, results, queue, 1, 6, monitor);  // 预热结束后统一调度五轮计时及一轮统计
    }  // 结束备选分支

    for (Measurement& result : results) {  // 所有算法结束后逐项处理
        if (result.error.empty()) result.median = median5(result.nanos);  // 只对未出错的算法计算五次耗时中位数
    }  // 结束遍历循环
    return results;  // 返回原候选顺序对应的测量表
}  // 结束批量测量 Benchmark::run

std::optional<Count> Benchmark::value(const Measurement& m, char metric) {  // 把界面选择的指标转成可比较的值
    if (!m.error.empty() || !m.row.check.ok || !m.median) return {};  // 失败、校验未过或未计算中位数时返回空值
    const Stats& s = m.row.stats;  // 只读访问该算法的详细统计
    switch (metric) {  // 根据按键编号选择排名依据
    case '1': return m.median;  // 按五次耗时中位数比较
    case '2': return s.comparisons;  // 按关键字比较次数
    case '3': return s.swaps;  // 按交换次数
    case '4': return s.peakBytes;  // 按登记的辅助空间峰值
    case '5':
        if (m.row.guaranteed) return 0;
        return 1;
    case '6': return s.calls;  // 按已登记的函数调用次数
    case '7': return s.loops;  // 按循环体执行次数
    case '8': return s.maxDepth;  // 按最大递归层数
    case 'W': return s.moves();  // 按主数组和临时数组写入总数
    default: return {};  // 未知指标没有可用数值
    }  // 结束分支选择
}  // 结束Benchmark::value 函数

std::vector<RankEntry> Benchmark::rank(const std::vector<Measurement>& results, char metric) {  // 对已有结果排名，换指标无需重新排序样本
    std::vector<RankEntry> entries;  // 保存下标、指标和名次，不复制整份测试结果
    for (std::size_t i = 0; i < results.size(); ++i) {  // 按原始选择顺序逐项插入
        const auto key = value(results[i], metric);  // 提取该算法在所选指标下的值
        // 插入到第一个更大值之前。同值保持原来的先后顺序，缺测项放最后。
        auto pos = entries.begin();  // 从已有排名首项开始找位置
        if (!key) {  // 该项没有有效指标值
            entries.push_back({i, key});  // 缺测放在末尾，不参与名次计算
            continue;  // 跳过后续语句，进入下一轮循环
        }  // 结束条件分支
        while (pos != entries.end() && pos->value && *pos->value <= *key) {  // 越过所有更小或相同的有效值，遇到缺测也停止
            ++pos;  // 向后检查下一个候选位置
        }  // 结束循环
        entries.insert(pos, RankEntry{i, key});  // 在找到的位置插入新条目
    }  // 结束遍历循环
    for (std::size_t i = 0; i < entries.size() && entries[i].value; ++i) {  // 仅为前面连续的有效成绩编号
        if (i > 0 && entries[i - 1].value == entries[i].value) {  // 当前成绩与前一项相同
            entries[i].place = entries[i - 1].place;  // 并列时沿用上一项名次
        } else {  // 上面的条件不成立时走这里
            entries[i].place = static_cast<int>(i + 1);  // 否则位置加一作为名次，例如并列第一后是第三
        }  // 结束备选分支
    }  // 结束遍历循环
    return entries;  // 将名次表交给界面显示
}  // 结束Benchmark::rank 函数
