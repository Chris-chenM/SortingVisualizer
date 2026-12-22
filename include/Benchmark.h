#pragma once
#include "Types.h"
#include <array>
#include <functional>

struct Measurement {
    Row row;
    std::array<Count, 5> nanos{};
    std::optional<Count> median;
    std::wstring error;
};

struct RankEntry {
    std::size_t index;
    std::optional<Count> value;
    int place{};
};

class Benchmark {
public:
    struct Task { Algo algo; int round; };
    struct Status {
        int finished = 0;
        std::vector<std::optional<Task>> active;
    };
    using Monitor = std::function<void(const Status&)>;
    using Progress = std::function<void(int, Algo)>;
    static std::vector<Measurement> run(const Sample& sample, const std::vector<Algo>& candidates,
                                        const Progress& progress = {}, int workers = 1,
                                        const Monitor& monitor = {});
    static Count median5(std::array<Count, 5> times);
    static std::vector<RankEntry> rank(const std::vector<Measurement>& results, char metric);
private:
    static std::optional<Count> value(const Measurement& m, char metric);
};
