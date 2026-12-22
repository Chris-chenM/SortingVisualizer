#include "Benchmark.h"
#include "Algorithms.h"
#include "Catalog.h"
#include "Ops.h"
#include "Verifier.h"
#include <chrono>
#include <future>
#include <mutex>
#include <stdexcept>

Count Benchmark::median5(std::array<Count, 5> times) {
    for (std::size_t i = 1; i < times.size(); ++i) {
        for (auto j = i; j > 0 && times[j] < times[j - 1]; --j) {
            std::swap(times[j], times[j - 1]);
        }
    }
    return times[2];
}

static void runOne(const Sample& sample, Measurement& m, int round) {
    Algorithms algorithms;
    Verifier verifier;
    using Clock = std::chrono::steady_clock;
    auto& row = m.row;
    try {
        Items work = sample.original;
        Ops op;
        op.reset(round == 6, nullptr, row.requested);
        RunConfig cfg{row.requested};
        const auto start = Clock::now();
        algorithms.run(work, cfg, op);
        const auto end = Clock::now();
        row.check = verifier.verify(sample.original, work, row.guaranteed);
        if (!row.check.ok) {
            m.error = L"校验失败，首个异常下标 " + std::to_wstring(row.check.firstBad);
        } else if (round == 6) {
            row.stats = op.totals();
            m.median = Benchmark::median5(m.nanos);
        } else if (round > 0) {
            m.nanos[round - 1] = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        }
    } catch (const std::bad_alloc&) {
        m.error = L"内存不足";
    } catch (const std::invalid_argument&) {
        m.error = L"算法不可用";
    }
    if (!m.error.empty()) {
        std::wstring stage = round == 0 ? L"预热" : round == 6 ? L"计数" :
            L"计时第 " + std::to_wstring(round) + L" 轮";
        m.error = stage + L" " + m.error;
    }
}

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
        int finished = 0;
        for (int round = 0; round <= 6; ++round) {
            for (std::size_t i = 0; i < results.size(); ++i) {
                auto& m = results[(i + round) % results.size()];
                if (m.error.empty()) {
                    if (progress) progress(round, m.row.requested);
                    if (monitor) monitor(Status{finished, {Task{m.row.requested, round}}});
                    runOne(sample, m, round);
                }
                ++finished;
            }
        }
        if (monitor) monitor(Status{finished, {std::nullopt}});
        return results;
    }
    if (workers != 2 && workers != 4 && workers != 6 && workers != 8)
        throw std::invalid_argument("invalid worker count");

    // Each task owns its measurement. Only the caller merges results and draws the UI.
    Status state;
    state.active.resize(workers);
    const auto n = results.size();
    auto phase = [&](int first, int last) {
        std::vector<Measurement> slots;
        for (int round = first; round <= last; ++round)
            slots.insert(slots.end(), results.begin(), results.end());

        std::mutex mutex;
        std::size_t next = 0;
        auto worker = [&](int id) {
            for (;;) {
                std::size_t index;
                int round;
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    if (next == slots.size()) return;
                    index = next++;
                    round = first + static_cast<int>(index / n);
                    state.active[id] = Task{slots[index].row.requested, round};
                }
                auto& slot = slots[index];
                if (slot.error.empty()) runOne(sample, slot, round);
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    state.active[id].reset();
                    ++state.finished;
                }
            }
        };
        std::vector<std::future<void>> pool;
        for (int id = 0; id < workers; ++id)
            pool.push_back(std::async(std::launch::async, worker, id));
        for (auto& job : pool) {
            while (job.wait_for(std::chrono::milliseconds(50)) != std::future_status::ready) {
                if (monitor) {
                    Status snapshot;
                    {
                        std::lock_guard<std::mutex> lock(mutex);
                        snapshot = state;
                    }
                    monitor(snapshot);
                }
            }
            job.get();
        }
        if (monitor) monitor(state);
        for (std::size_t i = 0; i < slots.size(); ++i) {
            auto& dest = results[i % n];
            const auto& src = slots[i];
            if (!dest.error.empty()) continue;
            const int round = first + static_cast<int>(i / n);
            if (!src.error.empty() || round == 0) dest = src;
            else if (round < 6) dest.nanos[round-1] = src.nanos[round-1];
            else {
                dest.row = src.row;
                dest.median = median5(dest.nanos);
            }
        }
    };
    phase(0, 0);
    phase(1, 6);
    return results;
}

std::optional<Count> Benchmark::value(const Measurement& m, char metric) {
    if (!m.error.empty() || !m.row.check.ok || !m.median) return {};
    const Stats& s = m.row.stats;
    switch (metric) {
    case '1': return m.median;
    case '2': return s.comparisons;
    case '3': return s.swaps;
    case '4': return s.peakBytes;
    case '5': return m.row.guaranteed ? 0 : 1;
    case '6': return s.calls;
    case '7': return s.loops;
    case '8': return s.maxDepth;
    case 'W': return s.moves();
    default: return {};
    }
}

std::vector<RankEntry> Benchmark::rank(const std::vector<Measurement>& results, char metric) {
    std::vector<RankEntry> entries;
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto key = value(results[i], metric);
        auto pos = entries.begin();
        while (pos != entries.end() && (!key || (pos->value && *pos->value <= *key))) ++pos;
        entries.insert(pos, RankEntry{i, key});
    }
    for (std::size_t i = 0; i < entries.size() && entries[i].value; ++i) {
        entries[i].place = i && entries[i - 1].value == entries[i].value
            ? entries[i - 1].place : static_cast<int>(i + 1);
    }
    return entries;
}
