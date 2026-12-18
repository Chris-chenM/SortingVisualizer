#include "DataFactory.h"
#include "Algorithms.h"
#include "Ops.h"
#include <algorithm>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

std::wstring DataFactory::validate(const GenerateOptions& g, bool comparison) {
    if (comparison && (g.size < 10001 || g.size > 100000)) return L"对比需要 10001～100000 项";
    if (!comparison && (g.size < 1 || g.size > 32)) return L"学习需要 1～32 项";
    if (g.distribution < 1 || g.distribution > 6) return L"分布编号应为 1～6";
    if (g.low < -9999 || g.high > 9999 || g.low > g.high) return L"请满足 -9999 ≤ 下界 ≤ 上界 ≤ 9999";
    if (g.seed < 0 || g.seed > 4294967295LL) return L"种子范围 0～4294967295";
    if (g.distribution == 5 && (g.percent < 50 || g.percent > 99)) return L"重复率目标范围 50～99";
    return {};
}

Sample DataFactory::make(const GenerateOptions& g, bool comparison, Count id) {
    if (!validate(g, comparison).empty()) throw std::invalid_argument("invalid sample parameters");
    static const wchar_t* names[] = {L"", L"随机", L"有序", L"逆序", L"近乎有序", L"大量重复", L"全等"};
    Sample sample;
    sample.id = id;
    Items& a = sample.original;
    a.resize(g.size);
    std::mt19937 rng(static_cast<unsigned>(g.seed));
    std::wostringstream description;
    description << names[g.distribution] << L" [" << g.low << L"," << g.high << L"] 种子 " << g.seed;
    if (g.distribution == 5) {
        // 每种键保留一份，确保打乱后不同键数恰好为 k。
        int target = std::max(1, (g.size * (100 - g.percent) + 50) / 100);
        int k = std::min(g.high - g.low + 1, target);
        description << L" 目标 " << g.percent << L"%";
        if (k < target) description << L"（范围受限）";
        else if (k * 100 != g.size * (100 - g.percent)) description << L"（取整）";
        std::uniform_int_distribution<int> pick(0, k - 1);
        for (int i = 0; i < g.size; ++i) a[i].key = g.low + (i < k ? i : pick(rng));
        for (int i = g.size - 1; i > 0; --i) {
            int j = std::uniform_int_distribution<int>(0, i)(rng);
            std::swap(a[i], a[j]);
        }
    } else {
        std::uniform_int_distribution<int> pick(g.low, g.high);
        for (auto& item : a) item.key = g.distribution == 6 ? g.low : pick(rng);
        if (g.distribution >= 2 && g.distribution <= 4) {
            Ops op;
            op.reset(false, nullptr, Algo::Merge);
            Algorithms{}.run(a, RunConfig{Algo::Merge}, op);
        }
        if (g.distribution == 3) {
            for (int i = 0; i < g.size / 2; ++i) std::swap(a[i], a[g.size - 1 - i]);
        }
        if (g.distribution == 4 && g.size > 1) {
            int attempts = (g.size + 99) / 100;
            description << L" 相邻扰动 " << attempts << L" 次";
            std::uniform_int_distribution<int> index(0, g.size - 2);
            for (int i = 0; i < attempts; ++i) {
                int j = index(rng);
                std::swap(a[j], a[j + 1]);
            }
        }
    }
    for (int i = 0; i < g.size; ++i) a[i].origin = i;
    sample.description = description.str();
    return sample;
}

std::wstring DataFactory::summary(const Sample& sample) {
    const auto& a = sample.original;
    if (a.empty()) return L"暂无样本\r\n";
    std::unordered_set<int> keys;
    for (const auto& item : a) keys.insert(item.key);
    std::wostringstream out;
    out << L"样本 #" << sample.id << L"  " << a.size() << L" 项  实测重复率 "
        << std::fixed << std::setprecision(2) << 100.0 * (a.size() - keys.size()) / a.size()
        << L"%  不同键 " << keys.size() << L"\r\n" << sample.description << L"\r\n预览 ";
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a.size() > 8 && i == 4) {
            out << L"... ";
            i = a.size() - 4;
        }
        out << a[i].key << L" ";
    }
    return out.str() + L"\r\n";
}
