#include "App.h"
#include "Player.h"
#include "Catalog.h"
#include <algorithm>

Menu::Menu(Console& console, const std::wstring& title, int minWidth)
    : io(console), size(io.measure()), contentWidth(minWidth) {
    if (io.color()) screen = L"\x1b[0m\x1b[2J\x1b[H\x1b[96m";
    next(0);
    label(title);
    if (io.color()) screen += L"\x1b[0m";
    if (!title.empty()) next(2);
}

void Menu::label(const std::wstring& text) {
    screen += text;
    x += Console::textWidth(text);
    contentWidth = std::max(contentWidth, x);
}

void Menu::next(int lines) {
    y += lines;
    while (lines--) screen += L"\r\n";
    lineStarts.push_back(screen.size());
    x = 0;
}

void Menu::button(int id, const std::wstring& title, bool selected, int width) {
    auto text = (selected ? L"[* " : L"[  ") + title + L" ]";
    if (width) {
        text = (selected ? L"*" : L" ") + title;
        text.append(std::max(0,width-1-Console::textWidth(text)), L' ');
    }
    hits.push_back({id,x,y,Console::textWidth(text)});
    if (io.color()) screen += selected ? L"\x1b[30;106m" : L"\x1b[97;44m";
    label(text);
    if (io.color()) screen += L"\x1b[0m";
    label(L" ");
}

int Menu::wait(Align align) {
    // Keep button coordinates relative to the menu until the layout is complete.
    const int left = std::max(0, (size.cols - contentWidth) / 2);
    const int top = align == Align::Top ? 0 : std::max(0, (size.rows - (y + 1)) / 2);
    std::wstring centered = screen.substr(0, lineStarts.front());
    for (int i = 0; i < top; ++i) centered += L"\r\n";
    for (std::size_t i = 0; i < lineStarts.size(); ++i) {
        const auto end = i+1 < lineStarts.size() ? lineStarts[i+1] : screen.size();
        centered.append(left, L' ');
        centered.append(screen, lineStarts[i], end - lineStarts[i]);
    }
    const bool fits = size.cols >= 76 && size.rows > y;
    io.present(fits ? centered : L"请放大控制台窗口，至少 76 列、" + std::to_wstring(y+1) + L" 行");
    if (!io.interactive()) return 0;
    for (;;) {
        auto p = io.click();
        if (p.x == -2) return 0;
        auto current = io.measure();
        if (p.x < 0 || current.cols != size.cols || current.rows != size.rows) return -1;
        p.x -= left;
        p.y -= top;
        if (fits) for (auto hit : hits)
            if (hit.y == p.y && p.x >= hit.x && p.x < hit.x+hit.width) return hit.id;
    }
}

int App::run() {
    Console::PlaybackInput mouse;
    while (true) {
        Menu menu(io,L"SORTVISUALIZER    排序算法演示",40);
        menu.next();
        menu.button(1,L"排序可视化演示");
        menu.next(2);
        menu.button(2,L"多算法对比");
        menu.next(2);
        menu.button(0,L"退出");
        switch (menu.wait()) {
        case 0: return 0;
        case 1: choose(false, {}); break;
        case 2: generate(); break;
        }
    }
}

void App::play(Algo algo) {
    Sample demo;
    const int data[] = {59, 14, 74, 81, 88, 89, 90, 38, 88, 63, 75, 76, 65, 27, 46};
    for (int key : data) {
        demo.original.push_back({key,static_cast<int>(demo.original.size())});
    }
    Player player(io);
    player.begin(demo.original);
    Runner runner;
    auto result = runner.animate(demo, {algo}, player);
    if (!result.cancelled && !result.row.check.ok) {
        Menu error(io,L"排序校验失败");
        error.button(0,L"返回算法选择");
        error.wait();
    }
}

void App::choose(bool comparison, const GenerateOptions& options, int workers) {
    constexpr Algo list[] = {Algo::Insertion,Algo::Binary,Algo::Shell,Algo::Bubble,
        Algo::Selection,Algo::Quick,Algo::Heap,Algo::Merge,Algo::Hybrid,Algo::Intro,Algo::Tim};
    std::vector<Algo> selected;
    for (;;) {
        Menu menu(io, comparison ? L"多算法对比    至少选择两种算法" : L"排序可视化演示    选择一种算法");
        menu.label(L"基本排序");
        for (int i=0; i<11; ++i) {
            if (i == 8) {
                menu.next(2);
                menu.label(L"复合排序");
            }
            if (i%2 == 0) menu.next(2);
            auto a = list[i];
            std::wstring title = Catalog::info(a).title;
            title.append(12-Console::textWidth(title),L' ');
            menu.button(i+1,title,
                std::find(selected.begin(),selected.end(),a) != selected.end());
        }
        menu.next(2);
        if (comparison) menu.button(12,selected.size()==11 ? L"清空" : L"全选");
        if (selected.size() >= (comparison ? 2u : 1u))
            menu.button(13,comparison ? L"开始对比" : L"开始演示");
        menu.button(0,L"返回首页");
        int id = menu.wait();
        if (!id) return;
        if (id == 12) {
            if (selected.size()==11) selected.clear();
            else selected.assign(std::begin(list),std::end(list));
        } else if (id == 13) {
            if (!comparison) play(selected.front());
            else {
                auto sample = DataFactory::make(options,true,1);
                std::wstring previous;
                auto show = [&](const Benchmark::Status& status) {
                    std::wstring screen = workers == 1 ? L"标准模式" :
                        L"并行模式 · " + std::to_wstring(workers) + L" 线程";
                    screen += L"    已完成 " + std::to_wstring(status.finished) +
                              L" / " + std::to_wstring(selected.size()*7) + L"\r\n";
                    for (std::size_t i=0; i<status.active.size(); ++i) {
                        screen += L"\r\n线程 " + std::to_wstring(i+1) + L"    ";
                        const auto& task = status.active[i];
                        if (!task) { screen += L"空闲"; continue; }
                        screen += task->round == 0 ? L"预热      " : task->round == 6 ?
                            L"统计      " : L"计时 " + std::to_wstring(task->round) + L"/5  ";
                        screen += Catalog::info(task->algo).title;
                    }
                    if (screen != previous) io.present(screen);
                    previous = screen;
                };
                auto results = Benchmark::run(sample,selected,{},workers,show);
                ranking(results,workers);
                return;
            }
        } else if (id > 0) {
            Algo a = list[id-1];
            auto it = std::find(selected.begin(),selected.end(),a);
            if (!comparison) selected.assign(1,a);
            else if (it == selected.end()) selected.push_back(a);
            else selected.erase(it);
        }
    }
}
