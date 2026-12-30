#include "Benchmark.h"
#include "Algorithms.h"
#include "Catalog.h"
#include "Ops.h"
#include "Verifier.h"
#include <chrono>
#include <future>
#include <mutex>
#include <stdexcept>

// 用插入排序排好五次耗时的副本，取中间值，减小单次异常耗时的影响。
Count Benchmark::median5(std::array<Count, 5> times) {
    for (std::size_t i = 1; i < times.size(); ++i) {
        for (auto j = i; j > 0 && times[j] < times[j - 1]; --j) {
            std::swap(times[j], times[j - 1]);
        }
    }
    return times[2];
}

// 每个算法跑七轮。第 0 轮预热，第 1～5 轮计时，第 6 轮单独统计操作次数。
static void runOne(const Sample& sample, Measurement& m, int round) {
    Algorithms algorithms;
    Verifier verifier;
    using Clock = std::chrono::steady_clock;
    auto& row = m.row;
    try {
        // 每轮从原始数据重新开始，避免上一轮排好的数组影响下一轮。
        Items work = sample.original;
        Ops op;
        op.reset(round == 6, nullptr, row.requested);
        RunConfig cfg{row.requested};
        // 只测排序过程，复制样本和校验结果都放在计时区间外。
        const auto start = Clock::now();
        algorithms.run(work, cfg, op);
        const auto end = Clock::now();
        row.check = verifier.verify(sample.original, work, row.guaranteed);
        if (!row.check.ok) {
            m.error = L"校验失败，首个异常下标 " + std::to_wstring(row.check.firstBad);
        } else if (round == 6) {
            row.stats = op.totals();
        } else if (round > 0) {
            m.nanos[round - 1] = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        }
    } catch (const std::bad_alloc&) {
        m.error = L"内存不足";
    } catch (const std::invalid_argument&) {
        m.error = L"算法不可用";
    }
    // 保留失败发生的轮次，方便在排名页定位问题。
    if (!m.error.empty()) {
        std::wstring stage;
        if (round == 0) stage = L"预热";
        else if (round == 6) stage = L"计数";
        else stage = L"计时第 " + std::to_wstring(round) + L" 轮";
        m.error = stage + L" " + m.error;
    }
}

// 串行模式按轮次执行，已经出错的算法跳过后续测试。
static void runSerial(const Sample& sample, std::vector<Measurement>& results,
                      const Benchmark::Progress& progress, const Benchmark::Monitor& monitor) {
    Benchmark::Status state;
    state.active.resize(1);
    for (int round = 0; round <= 6; ++round) {
        for (std::size_t i = 0; i < results.size(); ++i) {
            // 每轮轮换第一个执行的算法，减少固定出场顺序带来的偏差。
            Measurement& result = results[(i + round) % results.size()];
            if (result.error.empty()) {
                Algo algo = result.row.requested;
                if (progress) progress(round, algo);
                state.active[0] = Benchmark::Task{algo, round};
                if (monitor) monitor(state);
                runOne(sample, result, round);
            }
            ++state.finished;
        }
    }
    state.active[0].reset();
    if (monitor) monitor(state);
}

// 每个任务单独保存结果，同一算法的不同轮次也能并行执行。
struct Job {
    std::size_t algorithmIndex;
    int round;
    Measurement result;
};

// 工作线程共享任务列表，next 指向下一项尚未领取的任务。
struct WorkQueue {
    std::vector<Job> jobs;
    std::size_t next = 0;
    std::mutex mutex;
    Benchmark::Status state;
};

// 工作线程做完一项就继续领任务，直到队列中没有待领任务。
static void workerLoop(const Sample& sample, WorkQueue& queue, int id) {
    while (true) {
        std::size_t index;
        {
            // 加锁领取任务并登记进度，防止两个线程领到同一项。
            std::lock_guard<std::mutex> lock(queue.mutex);
            if (queue.next == queue.jobs.size()) return;
            index = queue.next++;
            const Job& job = queue.jobs[index];
            queue.state.active[id] = Benchmark::Task{job.result.row.requested, job.round};
        }

        // 排序在锁外进行，其他线程可以同时领取和执行任务。
        Job& job = queue.jobs[index];
        if (job.result.error.empty()) runOne(sample, job.result, job.round);

        {
            std::lock_guard<std::mutex> lock(queue.mutex);
            queue.state.active[id].reset();
            ++queue.state.finished;
        }
    }
}

// 启动工作线程，主线程等待任务完成并刷新进度。
static void executeJobs(const Sample& sample, WorkQueue& queue, const Benchmark::Monitor& monitor) {
    std::vector<std::future<void>> threads;
    int workers = static_cast<int>(queue.state.active.size());
    for (int id = 0; id < workers; ++id) {
        threads.push_back(std::async(std::launch::async, workerLoop, std::cref(sample), std::ref(queue), id));
    }

    for (auto& thread : threads) {
        while (thread.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready) {
            if (!monitor) continue;
            // 锁内复制进度，锁外更新界面，避免绘制过程阻塞工作线程。
            Benchmark::Status snapshot;
            {
                std::lock_guard<std::mutex> lock(queue.mutex);
                snapshot = queue.state;
            }
            monitor(snapshot);
        }
        thread.get();
    }
    if (monitor) monitor(queue.state);
}

// 线程全部结束后再按算法汇总，保留首次错误，计时轮和统计轮分别写入对应字段。
static void collectResults(const std::vector<Job>& jobs, std::vector<Measurement>& results) {
    for (const Job& job : jobs) {
        Measurement& result = results[job.algorithmIndex];
        if (!result.error.empty()) continue;
        if (!job.result.error.empty() || job.round == 0) {
            result = job.result;
        } else if (job.round <= 5) {
            int i = job.round - 1;
            result.nanos[i] = job.result.nanos[i];
        } else {
            result.row = job.result.row;
        }
    }
}

// 把指定轮次与所有算法组合成任务，整批执行后再合并结果。
static void runPhase(const Sample& sample, std::vector<Measurement>& results,
                     WorkQueue& queue, int first, int last, const Benchmark::Monitor& monitor) {
    queue.jobs.clear();
    queue.next = 0;
    for (int round = first; round <= last; ++round) {
        for (std::size_t i = 0; i < results.size(); ++i) {
            queue.jobs.push_back({i, round, results[i]});
        }
    }
    executeJobs(sample, queue, monitor);
    collectResults(queue.jobs, results);
}

// 批量测试入口。检查样本规模和算法选择，再决定串行或并行执行。
std::vector<Measurement> Benchmark::run(const Sample& sample, const std::vector<Algo>& candidates,
                                        const Progress& progress, int workers, const Monitor& monitor) {
    if (sample.original.size() < 10001 || sample.original.size() > 100000 || candidates.size() < 2)
        throw std::invalid_argument("invalid benchmark batch");
    std::vector<Measurement> results(candidates.size());
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j)
            if (candidates[j] == candidates[i]) throw std::invalid_argument("duplicate algorithm");
        results[i].row.requested = candidates[i];
        results[i].row.guaranteed = Catalog::guaranteed(candidates[i]);
    }
    if (workers == 1) {
        runSerial(sample, results, progress, monitor);
    } else {
        if (workers != 2 && workers != 4 && workers != 6 && workers != 8) {
            throw std::invalid_argument("invalid worker count");
        }
        WorkQueue queue;
        queue.state.active.resize(workers);
        // 先等所有预热任务结束，再把计时和统计任务放进同一批队列。
        runPhase(sample, results, queue, 0, 0, monitor);
        runPhase(sample, results, queue, 1, 6, monitor);
    }

    for (Measurement& result : results) {
        if (result.error.empty()) result.median = median5(result.nanos);
    }
    return results;
}

// 将表头对应的指标转换为排名用的数值，失败或缺测时返回空值。
std::optional<Count> Benchmark::value(const Measurement& m, char metric) {
    if (!m.error.empty() || !m.row.check.ok || !m.median) return {};
    const Stats& s = m.row.stats;
    switch (metric) {
    case '1': return m.median;
    case '2': return s.comparisons;
    case '3': return s.swaps;
    case '4': return s.peakBytes;
    // 稳定性按算法承诺排名，保证稳定的算法排在前面。
    case '5':
        if (m.row.guaranteed) return 0;
        return 1;
    case '6': return s.calls;
    case '7': return s.loops;
    case '8': return s.maxDepth;
    case 'W': return s.moves();
    default: return {};
    }
}

// 按指标升序插入，指标相同的算法保持原顺序，缺测项放在末尾。
std::vector<RankEntry> Benchmark::rank(const std::vector<Measurement>& results, char metric) {
    std::vector<RankEntry> entries;
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto key = value(results[i], metric);
        auto pos = entries.begin();
        if (!key) {
            entries.push_back({i, key});
            continue;
        }
        while (pos != entries.end() && pos->value && *pos->value <= *key) {
            ++pos;
        }
        entries.insert(pos, RankEntry{i, key});
    }
    // 同值共用名次，下一项按实际位置编号，例如 1、1、3。
    for (std::size_t i = 0; i < entries.size() && entries[i].value; ++i) {
        if (i > 0 && entries[i - 1].value == entries[i].value) {
            entries[i].place = entries[i - 1].place;
        } else {
            entries[i].place = static_cast<int>(i + 1);
        }
    }
    return entries;
}
