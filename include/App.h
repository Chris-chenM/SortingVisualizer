#pragma once
#include "Console.h"
#include "Runner.h"
#include "Benchmark.h"
#include "DataFactory.h"

class Menu {
public:
    Menu(Console& console, const std::wstring& title, int minWidth = 0);
    void label(const std::wstring& text);
    void next(int lines = 1);
    void button(int id, const std::wstring& title, bool selected = false, int width = 0);
    enum class Align { Center, Top };
    int wait(Align align = Align::Center);
private:
    struct Hit { int id, x, y, width; };
    Console& io;
    Console::Size size;
    int contentWidth, x = 0, y = 0;
    std::vector<std::size_t> lineStarts;
    std::wstring screen;
    std::vector<Hit> hits;
};

class App {
public:
    int run();
private:
    Console io;
    void choose(bool comparison, const GenerateOptions& options, int workers = 1);
    void generate();
    void play(Algo algo);
    void ranking(const std::vector<Measurement>& results, int workers);
};
