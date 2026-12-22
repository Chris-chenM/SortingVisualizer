#include "App.h"
#include "Catalog.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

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
    constexpr const wchar_t* names[] = {L"随机",L"有序",L"逆序",L"近乎有序",L"大量重复",L"全等"};
    for (;;) {
        Menu menu(io,L"多算法对比    生成数据");
        menu.label(L"数据分布");
        menu.next();
        for (int i=0; i<6; ++i) menu.button(10+i,names[i],g.distribution==i+1);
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
        if (g.distribution == 5) {
            menu.next(2);
            menu.label(L"目标重复率 ");
            for (int i=0; i<5; ++i) menu.button(60+i,std::to_wstring(rates[i])+L"%",g.percent==rates[i]);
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
        if (id==1) return choose(true,g,parallel ? workers : 1);
        int i=id%10;
        switch (id/10) {
        case 1: g.distribution=i+1; break;
        case 2: g.size=sizes[i]; break;
        case 3: g.low=i==3 ? 0 : -bounds[i]; break;
        case 4: g.high=bounds[i]; break;
        case 5: g.seed=seeds[i]; break;
        case 6: g.percent=rates[i]; break;
        case 7: parallel = i==1; break;
        case 8: workers = counts[i]; break;
        }
    }
}

void App::ranking(const std::vector<Measurement>& results, int workers) {
    constexpr const wchar_t* titles[] = {L"运行时间(ms)",L"比较次数",L"交换次数",L"移动次数",L"内存峰值(B)",
        L"稳定性",L"函数调用次数",L"循环次数",L"嵌套深度"};
    constexpr int widths[] = {14,11,11,11,12,8,14,11,10};
    constexpr int small[] = {15,12,12,12,13,8,14,12,10};
    constexpr char metrics[] = "123W45678";
    int metric=1;
    for (;;) {
        const bool compact = io.measure().cols < 120;
        Menu menu(io,L"",compact ? 74 : 119);
        menu.label(L"排名 算法        ");
        for (int j=0; j<9; ++j) {
            if (compact && j==4) { menu.next(); menu.label(L"                 "); }
            menu.button(j+1,titles[j],metric==j+1,compact ? small[j] : widths[j]);
        }
        if (!compact) menu.next();
        for (auto rank : Benchmark::rank(results,metrics[metric-1])) {
            menu.next();
            const auto& m=results[rank.index];
            const auto& s=m.row.stats;
            auto field=[&](const std::wstring& text,int width) {
                menu.label(text + std::wstring(std::max(0,width-Console::textWidth(text)),L' '));
            };
            field(rank.place ? std::to_wstring(rank.place) : L"-",5);
            field(Catalog::info(m.row.requested).title,12);
            if (!rank.place) {
                menu.label(m.error);
                continue;
            }
            std::wostringstream ms;
            ms << std::fixed << std::setprecision(6) << *m.median / 1e6;
            std::wstring values[] = {ms.str(),std::to_wstring(s.comparisons),std::to_wstring(s.swaps),std::to_wstring(s.moves()),
                std::to_wstring(s.peakBytes),m.row.guaranteed ? L"稳定" : L"不保证",
                std::to_wstring(s.calls),std::to_wstring(s.loops),std::to_wstring(s.maxDepth)};
            for (int j=0; j<9; ++j) {
                if (compact && j==4) { menu.next(); menu.label(L"                 "); }
                field(L" "+values[j],compact ? small[j] : widths[j]);
            }
        }
        menu.next();
        menu.button(0,L"返回首页");
        menu.label(workers == 1 ? L"  标准模式 · 单线程" :
            L"  并行模式 · " + std::to_wstring(workers) + L" 线程");
        int id=menu.wait(Menu::Align::Top);
        if (!id) return;
        if (id>0) metric=id;
    }
}
