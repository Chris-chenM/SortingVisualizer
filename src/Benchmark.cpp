#include "Benchmark.h"
#include "Algorithms.h"
#include "Catalog.h"
#include "Ops.h"
#include "Verifier.h"
#include <chrono>
#include <stdexcept>

Count Benchmark::median5(std::array<Count, 5> times) {
    for (std::size_t i = 1; i < times.size(); ++i) {
        for (auto j = i; j > 0 && times[j] < times[j - 1]; --j) {
            std::swap(times[j], times[j - 1]);
        }
    }
    return times[2];
}

std::vector<Measurement> Benchmark::run(const Sample& sample, const std::vector<Algo>& candidates,
                                        const Progress& progress) {
    if (sample.original.size() < 10001 || sample.original.size() > 100000 || candidates.size() < 2)
        throw std::invalid_argument("invalid benchmark batch");
    std::vector<Measurement> results(candidates.size());
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j)
            if (candidates[j] == candidates[i]) throw std::invalid_argument("duplicate algorithm");
        results[i].row.requested = candidates[i];
        results[i].row.guaranteed = Catalog::guaranteed(candidates[i]);
    }
    Algorithms algorithms;
    Verifier verifier;
    using Clock = std::chrono::steady_clock;
    // 第 0 轮预热，第 1～5 轮轮换起点，第 6 轮单独计数。
    for (int round = 0; round <= 6; ++round) {
        for (std::size_t i = 0; i < results.size(); ++i) {
            auto& m = results[(i + round) % results.size()];
            if (!m.error.empty()) continue;
            auto& row = m.row;
            if (progress) progress(round, row.requested);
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
                    m.median = median5(m.nanos);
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
    }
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
