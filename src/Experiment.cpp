#include "App.h"
#include "Catalog.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

// 配置样本和执行模式。每次点击后用更新的参数重画菜单，确认后再选择算法。
void App::generate() {
    GenerateOptions g;
    g.size = 10001;
    bool parallel = false;
    int workers = 4;
    constexpr int counts[] = {2,4,6,8};
    constexpr int sizes[] = {10001,20000,50000,100000};
    constexpr int bounds[] = {99,999,9999};
    constexpr int seeds[] = {42,123,2026,31415};
    constexpr int rates[] = {50,75,90,95,99};
    constexpr const wchar_t* names[] = {L"随机",L"有序",L"逆序",L"大量重复"};
    for (;;) {
        Menu menu(io,L"多算法对比    生成数据");
        menu.label(L"数据分布");
        menu.next();
        for (int i=0; i<4; ++i) menu.button(10+i,names[i],g.distribution==i+1);
        menu.next(2);
        menu.label(L"数量      ");
        for (int i=0; i<4; ++i) menu.button(20+i,std::to_wstring(sizes[i]),g.size==sizes[i]);
        menu.next(2);
        menu.label(L"下界      ");
        for (int i=0; i<3; ++i) menu.button(30+i,std::to_wstring(-bounds[i]),g.low==-bounds[i]);
        menu.button(33,L"0",g.low==0);
        menu.next(2);
        menu.label(L"上界      ");
        for (int i=0; i<3; ++i) menu.button(40+i,std::to_wstring(bounds[i]),g.high==bounds[i]);
        menu.next(2);
        menu.label(L"随机种子  ");
        for (int i=0; i<4; ++i) menu.button(50+i,std::to_wstring(seeds[i]),g.seed==seeds[i]);
        if (g.distribution == 4) {
            menu.next(2);
            menu.label(L"目标重复率 ");
            for (int i=0; i<5; ++i) menu.button(60+i,std::to_wstring(rates[i])+L"%",g.percent==rates[i]);
            // 目标重复率需要足够多的不同键值。范围太小时，实际重复率会高于目标。
            if ((g.size*(100-g.percent)+50)/100 > g.high-g.low+1) {
                menu.next();
                menu.label(L"键值范围有限，将使用全部可用键值，实际重复率会更高。");
            }
        }
        menu.next(2);
        menu.label(L"执行模式  ");
        menu.button(70,L"标准",!parallel);
        menu.button(71,L"并行",parallel);
        if (parallel) {
            menu.label(L"  线程数 ");
            for (int j=0; j<4; ++j)
                menu.button(80+j,std::to_wstring(counts[j]),workers==counts[j]);
        }
        menu.next(2);
        menu.button(1,L"选择算法");
        menu.button(0,L"返回首页");
        int id=menu.wait();
        if (!id) return;
        if (id < 0) continue;
        if (id == 1) {
            if (parallel) compare(g, workers);
            else compare(g, 1);
            return;
        }
        // 按钮编号的十位表示参数组，个位表示组内下标。例如 21 选中第二种样本规模。
        int i=id%10;
        switch (id/10) {
        case 1: g.distribution=i+1; break;
        case 2: g.size=sizes[i]; break;
        case 3:
            if (i == 3) g.low = 0;
            else g.low = -bounds[i];
            break;
        case 4: g.high=bounds[i]; break;
        case 5: g.seed=seeds[i]; break;
        case 6: g.percent=rates[i]; break;
        case 7: parallel = i==1; break;
        case 8: workers = counts[i]; break;
        }
    }
}

// 把进度快照转换为文字，显示已完成的任务数和各线程正在执行的轮次。
static std::wstring progressText(const Benchmark::Status& status, int total) {
    int workers = static_cast<int>(status.active.size());
    std::wstring screen = L"标准模式";
    if (workers > 1) screen = L"并行模式 · " + std::to_wstring(workers) + L" 线程";
    screen += L"    已完成 " + std::to_wstring(status.finished) + L" / " + std::to_wstring(total) + L"\r\n";

    for (int i = 0; i < workers; ++i) {
        screen += L"\r\n线程 " + std::to_wstring(i + 1) + L"    ";
        if (!status.active[i]) {
            screen += L"空闲";
            continue;
        }
        const Benchmark::Task& task = *status.active[i];
        if (task.round == 0) screen += L"预热      ";
        else if (task.round == 6) screen += L"统计      ";
        else screen += L"计时 " + std::to_wstring(task.round) + L"/5  ";
        screen += Catalog::info(task.algo).title;
    }
    return screen;
}

// 选定算法后只生成一次样本，所有算法从相同的数据和顺序开始测试。
void App::compare(const GenerateOptions& options, int workers) {
    std::vector<Algo> selected = chooseAlgorithms(true);
    if (selected.empty()) return;

    Sample sample = DataFactory::make(options, true);
    int total = static_cast<int>(selected.size()) * 7;  // 每个算法预热一次、计时五次、统计一次
    std::wstring previous;
    // 测试过程中通过回调更新进度，只在内容变化时重绘。
    auto show = [&](const Benchmark::Status& status) {
        std::wstring screen = progressText(status, total);
        if (screen != previous) io.present(screen);
        previous = screen;
    };
    auto results = Benchmark::run(sample, selected, {}, workers, show);
    ranking(results, workers);
}

// 按屏幕显示宽度补空格，让中文名称和数字在表格中对齐。
static void field(Menu& menu, const std::wstring& text, int width) {
    int spaces = std::max(0, width - Console::textWidth(text));
    menu.label(text + std::wstring(spaces, L' '));
}

// 将耗时中位数从纳秒换算为毫秒，和其余八项指标一起显示。
static void drawValues(Menu& menu, const Measurement& m, bool compact, const int widths[]) {
    const Stats& stats = m.row.stats;
    std::wostringstream ms;
    ms << std::fixed << std::setprecision(6) << *m.median / 1e6;
    std::wstring stability;
    // 稳定性列显示算法的理论保证，单次样本保序不能证明算法稳定。
    if (m.row.guaranteed) stability = L"稳定";
    else stability = L"不保证";
    std::wstring values[] = {ms.str(),std::to_wstring(stats.comparisons),std::to_wstring(stats.swaps),std::to_wstring(stats.moves()),
        std::to_wstring(stats.peakBytes), stability,
        std::to_wstring(stats.calls),std::to_wstring(stats.loops),std::to_wstring(stats.maxDepth)};
    for (int j=0; j<9; ++j) {
        if (compact && j==4) { menu.next(); menu.label(L"                 "); }
        field(menu, L" "+values[j],widths[j]);
    }
}

// 点击表头只对已有结果重新排名，无需再次运行排序算法。
void App::ranking(const std::vector<Measurement>& results, int workers) {
    constexpr const wchar_t* titles[] = {L"运行时间(ms)",L"比较次数",L"交换次数",L"移动次数",L"内存峰值(B)",
        L"稳定性",L"函数调用次数",L"循环次数",L"嵌套深度"};
    constexpr int widths[] = {14,11,11,11,12,8,14,11,10};
    constexpr int small[] = {15,12,12,12,13,8,14,12,10};
    // 按表头顺序映射排名指标，第四列的 W 代表移动次数。
    constexpr char metrics[] = "123W45678";
    int metric=1;
    for (;;) {
        // 窗口不足 120 列时，每个算法分两行显示，表头也按相同位置换行。
        const bool compact = io.measure().cols < 120;
        int minWidth = 119;
        const int* columnWidths = widths;
        if (compact) {
            minWidth = 74;
            columnWidths = small;
        }
        Menu menu(io, L"", minWidth);
        menu.label(L"排名 算法        ");
        for (int j=0; j<9; ++j) {
            if (compact && j==4) { menu.next(); menu.label(L"                 "); }
            menu.button(j + 1, titles[j], metric == j + 1, columnWidths[j]);
        }
        if (!compact) menu.next();
        for (auto rank : Benchmark::rank(results,metrics[metric-1])) {
            menu.next();
            const auto& m=results[rank.index];
            if (rank.place) field(menu, std::to_wstring(rank.place), 5);
            else field(menu, L"-", 5);
            field(menu, Catalog::info(m.row.requested).title,12);
            // 没有有效名次时显示失败原因，跳过指标绘制。
            if (!rank.place) {
                menu.label(m.error);
                continue;
            }
            drawValues(menu, m, compact, columnWidths);
        }
        menu.next();
        menu.button(0,L"返回首页");
        if (workers == 1) menu.label(L"  标准模式 · 单线程");
        else menu.label(L"  并行模式 · " + std::to_wstring(workers) + L" 线程");
        int id=menu.wait(Menu::Align::Top);
        if (!id) return;
        if (id>0) metric=id;
    }
}
