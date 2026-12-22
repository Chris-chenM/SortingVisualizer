#include "TestSuite.h"

#include "Algorithms.h"
#include "DataFactory.h"
#include "Benchmark.h"
#include "Console.h"
#include "Player.h"
#include <unordered_set>
#include "Catalog.h"
#include "Ops.h"
#include "Runner.h"
#include "Verifier.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <string>

const char* Probe::actionName(Action action) {
    switch (action) {
    case Action::Start:
        return "开始";
    case Action::Compare:
        return "比较";
    case Action::Swap:
        return "交换";
    case Action::Temp:
        return "临时写";
    case Action::Write:
        return "写回";
    case Action::Pivot:
        return "基准";
    case Action::Local:
        return "局部有序";
    case Action::Fixed:
        return "就位";
    case Action::Decide:
        return "选择";
    case Action::Done:
        return "完成";
    }
    return "?";
}

void Probe::onStep(const Step& step, const Items& a, const Stats& stats) {
    (void)a;
    ++steps_;
    if (!print_) {
        return;
    }

    std::cout << "  #" << steps_ << ' ' << actionName(step.action) << " 第" << step.line << "行";
    if (step.left.area != Area::None) {
        std::cout << " 左=" << step.left.value.key << '#' << step.left.value.origin;
    }
    if (step.right.area != Area::None) {
        std::cout << " 右=" << step.right.value.key << '#' << step.right.value.origin;
    }
    std::cout << " | C=" << stats.comparisons << " S=" << stats.swaps << " W=" << stats.mainWrites
              << " L=" << stats.loops << " 调用=" << stats.calls << '\n';
}

bool TestSuite::check(bool ok, const char* name) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!ok) {
        ++failures_;
    }
    return ok;
}

Items TestSuite::seq(std::initializer_list<int> keys) {
    Items v;
    int id = 0;
    for (int k : keys) {
        v.push_back(Item{static_cast<std::int32_t>(k), id});
        ++id;
    }
    return v;
}

bool TestSuite::expectVerify(const char* name, const Items& in, const Items& out, bool guaranteed,
                             bool wantOk, bool wantStableKnown, bool wantStable) {
    Verifier v;
    const Check c = v.verify(in, out, guaranteed);

    const bool knownOk = c.observedStable.has_value() == wantStableKnown;
    const bool stableOk = !wantStableKnown || c.observedStable.value_or(!wantStable) == wantStable;
    const bool ok = c.ok == wantOk && knownOk && stableOk;

    if (!ok) {
        std::cout << "       ok=" << c.ok << " ordered=" << c.ordered
                  << " sameRecords=" << c.sameRecords << " 稳定="
                  << (c.observedStable.has_value() ? (*c.observedStable ? "保序" : "失序") : "N/A")
                  << " 首差异=" << c.firstBad << " 说明=" << c.message << '\n';
    }
    return check(ok, name);
}

int TestSuite::runAll() {
    {
        Console console;
        Player player(console);
        player.begin(seq({3, -2, 0, 3}));
        player.handle('P');
        player.handle('p');
        const Console::Size screen{80, 25};
        player.handle(Console::buttonKey(30, 24, screen));
        player.handle('-');
        check(player.state().paused && player.state().delayMs() == 300, "暂停后减速保持暂停，最低 0.5x");
        Step step;
        step.action = Action::Compare;
        for (const auto& line : Catalog::source(Algo::Bubble)) {
            if (line.text.find(L"op.cmp(") != std::wstring::npos) step.line = line.number;
        }
        step.left = Ref{Area::Main, 0, Item{-2, 0}};
        const auto frame = Console::formatFrame(step, seq({-2, 0, 3}), Stats{}, player.state(), screen, false);
        const auto tinted = Console::formatFrame(step, seq({-2, 0, 3}), Stats{}, player.state(), screen, true);
        check(step.line > 0 && frame.find(L"op.cmp(") != std::wstring::npos &&
              tinted.find(L"\x1b[48;2;10;66;83m") != std::wstring::npos &&
              tinted.find(L"\x1b[38;2;218;152;255m") != std::wstring::npos,
              "源码面板跟随真实比较行并显示背景和关键字颜色");
        check(tinted.find(L"\x1b[48;2;0;177;211m") != std::wstring::npos &&
              tinted.find(L"\x1b[48;2;250;162;57m") != std::wstring::npos, "普通柱蓝青色，操作柱橙色");
        check(frame.find(L"Algorithms.cpp") != std::wstring::npos && frame.find(L"伪代码") == std::wstring::npos && frame.find(L"[ 开始 ]") > frame.rfind(L"█") &&
              std::count(frame.begin(), frame.end(), L'\n') == 25, "右上角源码，操作栏位于末行");
        check(frame.find(L"[ 开始 ]") != std::wstring::npos &&
              frame.find(L"0.5x") != std::wstring::npos &&
              frame.find(L"██│") == std::wstring::npos && frame.find(L"│██") != std::wstring::npos &&
              frame.find(L"标记") == std::wstring::npos && frame.find(L"辅助峰值") == std::wstring::npos,
              "精简播放页：各柱共用左侧基线，隐藏额外信息");
        check(frame.find(L"下标") == std::wstring::npos && frame.find(L"柱状图") == std::wstring::npos &&
              frame.find(L"   -2 ") != std::wstring::npos && GenerateOptions{}.size == 15,
              "左侧仅保留数值，默认生成 15 项");
        const auto bars = Console::formatFrame(step, seq({-2, 0, 3, 3}), Stats{}, player.state(), screen, false);
        const auto partial = Console::formatFrame(step, seq({-2, -2, 3, 3}), Stats{}, player.state(), screen, false);
        const auto longest = L"│" + std::wstring(69, L'█') + L"\r\n";
        check(bars.find(L"│" + std::wstring(23, L'█') + L"\r\n") != std::wstring::npos &&
              bars.find(L"│" + std::wstring(46, L'█') + L"\r\n") != std::wstring::npos &&
              bars.find(longest + L"    3 " + longest) != std::wstring::npos &&
              partial.find(longest) != std::wstring::npos, "等差柱长、同值同长、写回时刻度固定");
        player.handle(Console::buttonKey(15, 24, screen));
        player.handle(Console::buttonKey(40, 24, screen));
        check(!player.state().paused && player.state().delayMs() == 150, "点击开始与 1.0x");
        player.handle(Console::buttonKey(60, 24, screen));
        check(player.state().delayMs() == 75 && !Console::buttonKey(61, 24, screen) &&
              !Console::buttonKey(40, 5, screen), "滑杆右端 2.0x，忽略区域外点击");
        const auto playing = console.format(step, seq({-2, 0, 3, 3}), Stats{}, player.state());
        check(playing.find(L"[ 暂停 ]") != std::wstring::npos &&
              playing.find(L"2.0x") != std::wstring::npos, "播放中显示中途暂停和倍速");
        player.handle(Console::buttonKey(15, 24, screen));
        check(player.state().paused, "同一个按钮再次点击暂停");
    }
    std::cout << "== 基础冒烟 ==\n";
    check(1 + 1 == 2, "smoke: 1+1");

    std::cout << "== T15 校验器：合法结果与伪造的假答案 ==\n";
    const Items dup = seq({1, 2, 2});

    // 合法：输出就是输入，且同键保序
    expectVerify("T15-01 合法结果", dup, dup, true, true, true, true);

    // 漏项 + 重复编号：看起来有序，但少了一条、多了一条
    expectVerify("T15-02 漏项与重复编号", dup, Items{{1, 0}, {1, 0}, {2, 2}}, true, false, false,
                 false);

    // 换键：编号齐全，但原编号 1 的键从 2 被改成了 3
    expectVerify("T15-03 键被篡改", dup, Items{{1, 0}, {3, 1}, {2, 2}}, true, false, false, false);

    // 乱序：记录完整，但相邻两项逆序
    expectVerify("T15-04 相邻逆序", dup, Items{{2, 2}, {1, 0}, {2, 1}}, true, false, false, false);

    // 同键失序：算法承诺稳定 → 判失败
    expectVerify("T15-05 同键失序（承诺稳定）", dup, Items{{1, 0}, {2, 2}, {2, 1}}, true, false,
                 true, false);

    // 同键失序，但算法本来就不承诺稳定 → 排序仍算通过，只是记录失序
    expectVerify("T15-06 同键失序（不保证稳定）", dup, Items{{1, 0}, {2, 2}, {2, 1}}, false, true,
                 true, false);

    // 无同键：稳定性观察必须是 N/A
    const Items noDup = seq({3, 1, 2});
    expectVerify("T15-07 无同键时观察为 N/A", noDup, Items{{1, 1}, {2, 2}, {3, 0}}, true, true,
                 false, false);

    // 长度不同：最先被长度检查拦下
    expectVerify("T15-08 长度不同", dup, seq({1, 2}), true, false, false, false);

    std::cout << "== Ops 计数与 Scope ==\n";
    {
        Items a = seq({5, 2, 4, 1});
        Ops op;
        op.reset(true, nullptr, Algo::Bubble);

        const int r = op.cmp(a, Ref{Area::Main, 0, a[0]}, Ref{Area::Main, 1, a[1]}, 1);
        check(r == 1 && op.totals().comparisons == 1, "Ops: cmp 只看键并计一次比较");

        op.swapAt(a, 0, 1, 2);
        check(a[0].key == 2 && a[1].key == 5, "Ops: swapAt 交换记录");
        check(op.totals().swaps == 1 && op.totals().mainWrites == 2,
              "Ops: 交换记 1 次交换、2 次主写入");

        op.swapAt(a, 0, 0, 3);
        check(op.totals().swaps == 1 && op.totals().mainWrites == 2, "Ops: 自交换跳过");

        op.put(a, a, Area::Main, 0, Item{9, 0}, 4);
        check(op.totals().mainWrites == 3 && a[0].key == 9, "Ops: put 主数组记主写入");

        Items tmp(1);
        op.put(a, tmp, Area::Temp, 0, Item{7, 9}, 5);
        check(op.totals().tempWrites == 1 && tmp[0].key == 7, "Ops: put 临时数组记临时写入");

        op.loop();
        op.loop();
        check(op.totals().loops == 2, "Ops: loop 计循环体进入次数");

        {
            Scope fn(op, true);
            check(op.totals().calls == 1 && op.totals().activeDepth == 1, "Scope: 进入记调用与深度");
        }
        check(op.totals().activeDepth == 0 && op.totals().maxDepth == 1, "Scope: 退出后深度归零");

        {
            Scope buf(op, Count{2} * static_cast<Count>(sizeof(Item)));
            check(op.totals().peakBytes == 2 * sizeof(Item), "Scope: 缓冲峰值");
        }
        check(op.totals().liveBytes == 0, "Scope: 缓冲释放后存活归零");
    }

    std::cout << "== T11 冒泡：动作序列与计数 ==\n";
    {
        RunConfig cfg;
        cfg.algo = Algo::Bubble;
        Algorithms alg;

        Items a = seq({5, 2, 4, 1});
        Probe probe(true);
        Ops op;
        op.reset(true, &probe, Algo::Bubble);
        alg.run(a, cfg, op);

        std::cout << "  ---- 最终:";
        for (const Item& it : a) {
            std::cout << ' ' << it.key << '#' << it.origin;
        }
        std::cout << "  共 " << probe.steps() << " 个动作\n";

        check(a[0].key == 1 && a[1].key == 2 && a[2].key == 4 && a[3].key == 5,
              "T11-01 冒泡结果 [1,2,4,5]");
        check(a[0].origin == 3 && a[1].origin == 1 && a[2].origin == 2 && a[3].origin == 0,
              "T11-02 原编号随记录一起移动");
        check(op.totals().comparisons == 6, "T11-03 比较 6 次");
        check(op.totals().swaps == 5, "T11-04 交换 5 次");
        check(op.totals().mainWrites == 10, "T11-05 写入 10 次");
        check(op.totals().loops == 9, "T11-06 循环 9 次");
        check(op.totals().calls == 1, "T11-07 函数调用 1 次");
        check(probe.steps() > 0, "T11-08 Probe 收到动作通知");

        Items b = seq({5, 2, 4, 1});
        Ops op2;
        op2.reset(true, nullptr, Algo::Bubble);
        alg.run(b, cfg, op2);
        check(b[0].key == a[0].key && b[3].key == a[3].key, "T11-09 开/关通知结果一致");
        check(op2.totals().comparisons == op.totals().comparisons &&
                  op2.totals().swaps == op.totals().swaps &&
                  op2.totals().mainWrites == op.totals().mainWrites &&
                  op2.totals().loops == op.totals().loops,
              "T11-10 开/关通知计数一致");

        Items c = seq({1, 2, 3, 4});
        Ops op3;
        op3.reset(true, nullptr, Algo::Bubble);
        alg.run(c, cfg, op3);
        check(op3.totals().comparisons == 3 && op3.totals().swaps == 0 &&
                  op3.totals().mainWrites == 0 && op3.totals().loops == 4,
              "T11-11 已排序时早停 C=3 S=0 W=0 L=4");

        Items empty;
        Ops op4;
        op4.reset(true, nullptr, Algo::Bubble);
        alg.run(empty, cfg, op4);
        Items one = seq({7});
        Ops op5;
        op5.reset(true, nullptr, Algo::Bubble);
        alg.run(one, cfg, op5);
        check(op4.totals().calls == 0 && op5.totals().calls == 0 &&
                  op5.totals().comparisons == 0,
              "T11-12 空数组与单项不记调用");
    }

    std::cout << "== T03 两项与重复键 ==\n";
    {
        Algorithms alg;
        RunConfig cfg;
        cfg.algo = Algo::Bubble;

        // [2,1] -> [1,2]
        const Items in1 = seq({2, 1});
        Items x = in1;
        Ops o;
        o.reset(true, nullptr, Algo::Bubble);
        alg.run(x, cfg, o);
        check(x[0].key == 1 && x[1].key == 2, "T03-01 [2,1] 排成 [1,2]");
        check(o.totals().comparisons == 1 && o.totals().swaps == 1,
              "T03-01 比较 1 次、交换 1 次");
        expectVerify("T03-01 校验通过", in1, x, true, true, false, false);

        // [1,2] 已经有序：只比较 1 次就早停
        const Items in2 = seq({1, 2});
        Items y = in2;
        Ops o2;
        o2.reset(true, nullptr, Algo::Bubble);
        alg.run(y, cfg, o2);
        check(o2.totals().comparisons == 1 && o2.totals().swaps == 0,
              "T03-02 [1,2] 比较 1 次、不交换");

        // [2,2] 两条记录都要保留，且原顺序不变
        const Items in3 = seq({2, 2});
        Items z = in3;
        Ops o3;
        o3.reset(true, nullptr, Algo::Bubble);
        alg.run(z, cfg, o3);
        check(z.size() == 2 && z[0].origin == 0 && z[1].origin == 1,
              "T03-03 [2,2] 保留两条记录且保序");
        expectVerify("T03-03 校验通过", in3, z, true, true, true, true);
    }

    std::cout << "== Runner::animate ==\n";
    {
        Sample s;
        s.original = seq({5, 2, 4, 1});
        RunConfig cfg;
        cfg.algo = Algo::Bubble;

        Probe sink(false);
        Runner runner;
        const RunResult r = runner.animate(s, cfg, sink);

        check(r.row.check.ok, "Runner: 结果校验通过");
        check(r.output[0].key == 1 && r.output[3].key == 5, "Runner: 输出已排序");
        check(r.row.stats.comparisons == 6 && r.row.stats.swaps == 5 &&
                  r.row.stats.mainWrites == 10 && r.row.stats.loops == 9,
              "Runner: 计数与手算一致");
        check(sink.steps() == 13, "Runner: 初始帧 + 11 个动作 + 完成帧");
        check(s.original[0].key == 5 && s.original[3].key == 1, "Runner: 原件未被修改");
    }

    std::cout << "== A2 插入 / A3 选择 ==\n";
    {
        Runner runner;
        Probe sink(false);

        Sample s;
        s.original = seq({90, 90, 60});
        RunConfig cfg;

        cfg.algo = Algo::Insertion;
        const RunResult r = runner.animate(s, cfg, sink);
        check(r.row.check.ok && r.row.check.observedStable.has_value() &&
                  *r.row.check.observedStable,
              "A2 [90,90,60] 稳定且校验通过");
        check(r.output[0].origin == 2 && r.output[1].origin == 0 && r.output[2].origin == 1,
              "A2 [90,90,60] 同分保持输入顺序");

        cfg.algo = Algo::Selection;
        const RunResult r2 = runner.animate(s, cfg, sink);
        check(r2.row.check.ok && r2.row.check.observedStable.has_value() &&
                  !*r2.row.check.observedStable,
              "A3 [90,90,60] 同分失序但排序仍正确");
        check(r2.output[0].key == 60 && r2.output[0].origin == 2,
              "A3 [90,90,60] 输出 [60,90,90]");

        // 极值混排：各算法都必须得到正确顺序
        const std::int32_t low = std::numeric_limits<std::int32_t>::min();
        const std::int32_t high = std::numeric_limits<std::int32_t>::max();
        for (Algo a : {Algo::Bubble, Algo::Insertion, Algo::Selection, Algo::Merge}) {
            Sample se;
            se.original = Items{{0, 0}, {high, 1}, {low, 2}, {0, 3}};
            RunConfig ce;
            ce.algo = a;
            const RunResult re = runner.animate(se, ce, sink);
            check(re.row.check.ok && re.output[0].key == low && re.output[3].key == high,
                  "极值混排：算法结果正确");
        }

        // 与手算核对计数
        Algorithms alg;
        RunConfig cb;

        cb.algo = Algo::Insertion;
        Items x = seq({5, 2, 4, 1});
        Ops op;
        op.reset(true, nullptr, Algo::Insertion);
        alg.run(x, cb, op);
        check(op.totals().comparisons == 6 && op.totals().swaps == 0 &&
                  op.totals().mainWrites == 8 && op.totals().loops == 9 &&
                  op.totals().calls == 1,
              "A2 [5,2,4,1] 计数 6/0/8/9");

        cb.algo = Algo::Selection;
        Items y = seq({5, 2, 4, 1});
        Ops op2;
        op2.reset(true, nullptr, Algo::Selection);
        alg.run(y, cb, op2);
        check(op2.totals().comparisons == 6 && op2.totals().swaps == 1 &&
                  op2.totals().mainWrites == 2 && op2.totals().loops == 9,
              "A3 [5,2,4,1] 计数 6/1/2/9");

        // T13：连续运行从零开始
        cb.algo = Algo::Bubble;
        Items z = seq({1, 2});
        Ops op3;
        op3.reset(true, nullptr, Algo::Bubble);
        alg.run(z, cb, op3);
        check(op3.totals().comparisons == 1 && op3.totals().swaps == 0 &&
                  op3.totals().mainWrites == 0 && op3.totals().loops == 2,
              "T13 连续运行从零开始");
    }

    std::cout << "== A5 归并 ==\n";
    {
        struct MergeProbe : IStepSink {
            bool cancel{};
            bool firstWrite{};
            void onStep(const Step& s, const Items& a, const Stats& stats) override {
                if (s.action == Action::Write && stats.mainWrites == 1) {
                    firstWrite = s.left.index == 0 && a.size() == 2 &&
                                 a[0].key == 2 && a[1].key == 2 && stats.tempWrites == 2;
                    if (cancel) {
                        throw Cancelled{};
                    }
                }
            }
        } probe;
        const RunConfig cfg{Algo::Merge};
        const Sample sample{1, seq({5, 2})};
        Runner runner;
        const auto result = runner.animate(sample, cfg, probe);
        const Stats& stats = result.row.stats;
        check(probe.firstWrite && result.row.check.ok && result.output[0].key == 2 &&
              result.output[1].key == 5, "T12 首次写回 [2,2]，最终 [2,5]");
        check(stats.comparisons == 1 && stats.swaps == 0 && stats.mainWrites == 2 &&
              stats.tempWrites == 2 && stats.maxDepth == 2 && stats.calls == 4 &&
              stats.loops == 4, "T12 比较1 交换0 主写2 临写2 深度2 调用4 循环4");
        check(stats.peakBytes == 2 * sizeof(Item) && !stats.liveBytes && !stats.activeDepth,
              "T27 两项缓冲峰值及释放");

        Algorithms algorithms;
        Ops op;
        Items work = sample.original;
        op.reset(true, nullptr, cfg.algo);
        algorithms.run(work, cfg, op);
        op.swapAt(work, 0, 0, 2);
        check(op.totals().swaps == 0 && op.totals().mainWrites == 2 &&
              op.totals().tempWrites == 2, "T27 关闭动画后计数一致，自交换不计");

        probe.cancel = true;
        const Sample odd{2, seq({3, 1, 3, 2, 1})};
        work = odd.original;
        op.reset(true, &probe, cfg.algo);
        bool cancelled = false;
        try {
            algorithms.run(work, cfg, op);
        } catch (const Cancelled&) {
            cancelled = true;
        }
        check(cancelled && !op.totals().activeDepth && !op.totals().liveBytes,
              "T27 递归中途取消释放缓冲并退出递归");
        check(runner.animate(odd, cfg, probe).cancelled, "T27 Runner 接收取消");
        probe.cancel = false;
        const auto replay = runner.animate(odd, cfg, probe);
        check(replay.row.guaranteed && replay.row.check.ok &&
              replay.row.check.observedStable.value_or(false) &&
              replay.row.stats.mainWrites == 12 && replay.row.stats.tempWrites == 12 &&
              replay.row.stats.maxDepth == 4 && !replay.row.stats.activeDepth &&
              !replay.row.stats.liveBytes, "T27 重播奇数长度样本，跨段同键保序且统计独立");
    }

    {
        GenerateOptions g;
        g.size = 20;
        g.low = 0;
        g.high = 99;
        for (int mode = 1; mode <= 6; ++mode) {
            g.distribution = mode;
            const Items a = DataFactory::make(g, false, 1).original;
            const Items b = DataFactory::make(g, false, 2).original;
            bool valid = a.size() == 20 && b.size() == 20;
            std::unordered_set<int> keys;
            for (int i = 0; i < 20 && valid; ++i) {
                keys.insert(a[i].key);
                valid = a[i].origin == i && a[i].key == b[i].key && a[i].key >= 0 && a[i].key <= 99;
                if (i && mode == 2) valid &= a[i - 1].key <= a[i].key;
                if (i && mode == 3) valid &= a[i - 1].key >= a[i].key;
                if (mode == 6) valid &= a[i].key == 0;
            }
            check(valid && (mode != 5 || keys.size() == 2), "T09 六分布生成、种子复现及原编号");
        }
        g.seed = 4294967296LL;
        check(!DataFactory::validate(g, false).empty(), "T05 拒绝越界种子");
        g.seed = 42;
        for (int n : {0, 1, 32, 33, 10000, 10001, 100000, 100001}) {
            g.size = n;
            check(DataFactory::validate(g, false).empty() == (n == 1 || n == 32) &&
                  DataFactory::validate(g, true).empty() == (n == 10001 || n == 100000),
                  "T07 学习与对比的数量边界");
        }
        g.size = 10001;
        const auto sample = DataFactory::make(g, true, 3);
        int runs = 0;
        const auto batch = Benchmark::run(sample, {Algo::Bubble, Algo::Merge},
                                          [&runs](int, Algo) { ++runs; });
        check(runs == 14 && batch[0].median && batch[1].median &&
              batch[0].row.stats.comparisons == 10000 && batch[1].row.check.ok &&
              batch[1].row.stats.peakBytes == 10001 * sizeof(Item), "T08 大样本七轮独立运行");
        check(Benchmark::median5({99, 2, 8, 7, 1}) == 7, "T26 五轮取第三小");
        for (int workers : {2,4,6,8}) {
            int finished = 0;
            auto parallel = Benchmark::run(sample, {Algo::Bubble, Algo::Merge}, {}, workers,
                [&](const Benchmark::Status& state) {
                    check(state.finished >= finished && state.finished <= 14 &&
                          state.active.size() == static_cast<std::size_t>(workers), "parallel progress");
                    finished = state.finished;
                });
            check(finished == 14, "all parallel tasks finished");
            for (std::size_t i=0; i<batch.size(); ++i) {
                const auto& m = parallel[i];
                check(m.error.empty() && m.row.check.ok && m.row.requested == batch[i].row.requested &&
                      m.median == Benchmark::median5(m.nanos) &&
                      m.row.stats.comparisons == batch[i].row.stats.comparisons &&
                      m.row.stats.moves() == batch[i].row.stats.moves(), "parallel result parity");
            }
        }
        std::vector<Measurement> rows(5, batch[0]);
        rows[0].median = 20;
        rows[1].median = rows[2].median = 10;
        rows[3].error = L"计时第 4 轮失败";
        rows[4].median.reset();
        auto ranks = Benchmark::rank(rows, '1');
        check(ranks[0].place == 1 && ranks[1].place == 1 && ranks[2].place == 3 &&
              !ranks[3].place && !ranks[4].place, "T14 同值并列，失败和缺测不排名");
        for (char metric : std::string("12345678W")) {
            const auto table = Benchmark::rank(batch, metric);
            check(table.front().place == 1 && runs == 14 &&
                  table.back().place != 0, "T26 切榜不重跑，非递归深度按零排名");
        }
    }

    {
        Sample demo;
        demo.original = seq({59,14,74,81,88,89,90,38,88,63,75,76,65,27,46});
        Probe probe(false);
        auto stats = Runner{}.animate(demo,{Algo::Insertion},probe).row.stats;
        check(stats.comparisons == 69 && stats.swaps == 0 && stats.moves() == 65,
              "直接插入演示：69 次比较、0 次交换、65 次移动");
    }
    for (int id=1; id<=11; ++id) {
        const auto algo = static_cast<Algo>(id);
        bool valid = true;
        for (int size : {0,1,2,8,15,63,64,65,127,257,1001}) {
            for (int dist=1; dist<=6; ++dist) {
                Sample sample;
                if (size<=32 && size>0)
                    sample=DataFactory::make({size,dist,-20,20,42},false,1);
                else if (size) {
                    sample=DataFactory::make({10001,dist,-500,500,42},true,1);
                    sample.original.resize(size);
                }
                Probe probe(false);
                auto result=Runner{}.animate(sample,{algo},probe);
                const auto& stats=result.row.stats;
                valid &= result.row.check.ok && !stats.activeDepth && !stats.liveBytes &&
                    (size<2 || (stats.calls && stats.comparisons && stats.loops && probe.steps()>2));
            }
        }
        std::cout << "algorithm " << id << " ";
        check(valid,"六种分布、空数组、短数组与归并边界，排序结果及计数校验");
    }
    for (int dist=1; dist<=6; ++dist) {
        auto sample=DataFactory::make({100000,dist,-9999,9999,173},true,1);
        for (Algo algo : {Algo::Tim,Algo::Intro,Algo::Hybrid,Algo::Quick,Algo::Heap,Algo::Shell}) {
            Ops op;
            op.reset(true,nullptr,algo);
            auto data=sample.original;
            Algorithms{}.run(data,{algo},op);
            check(Verifier{}.verify(sample.original,data,Catalog::guaranteed(algo)).ok,
                  "十万项排序与稳定性校验");
        }
    }
    std::cout << "== Catalog 目录 ==\n";
    {
        bool allNamed = true;
        for (int i = 1; i <= 11; ++i) {
            const Info& in = Catalog::info(static_cast<Algo>(i));
            if (in.title == nullptr || in.title[0] == 0) {
                allNamed = false;
            }
        }
        check(allNamed, "Catalog: 十一个编号都有名称");
        for (Algo algo : {Algo::Bubble, Algo::Insertion, Algo::Selection, Algo::Merge}) {
            const auto& source = Catalog::source(algo);
            check(!source.empty() && source.front().text.find(L"void Algorithms::") == 0,
                  "Catalog: 载入真实算法源码");
            Step done;
            done.active = algo;
            done.action = Action::Done;
            const Items items = seq({1,2,3,4,5,6,7,8,9,10,11,12,13,14,15});
            Playback preview;
            for (const auto& item : items) preview.levels.push_back(item.key);
            const auto frame = Console::formatFrame(done, items, Stats{}, preview, {158,44}, false);
            bool complete = true;
            for (const auto& line : source) {
                complete &= frame.find(std::to_wstring(line.number) + L"  " + line.text) != std::wstring::npos;
            }
            check(complete && std::count(frame.begin(), frame.end(), L'│') == 15 &&
                  std::count(frame.begin(), frame.end(), L'\n') == 44,
                  "大窗口完整展示函数和 15 根柱子，底部控件不溢出");
        }
        check(Catalog::guaranteed(Algo::Bubble), "Catalog: 冒泡承诺稳定");
    }

    std::cout << "failures=" << failures_ << '\n';
    return failures_ == 0 ? 0 : 1;
}
