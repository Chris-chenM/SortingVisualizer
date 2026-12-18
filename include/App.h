#pragma once
#include "Console.h"
#include "Runner.h"
#include "Benchmark.h"
#include "DataFactory.h"

class Menu {
public:
    Menu(Console& console, const std::wstring& title, int width = 72);
    void label(const std::wstring& text);
    void next(int lines = 1);
    void button(int id, const std::wstring& title, bool selected = false, int width = 0);
    int wait();
private:
    struct Hit { int id, x, y, width; };
    Console& io;
    Console::Size size;
    int margin, x, y = 0;
    std::wstring screen;
    std::vector<Hit> hits;
};

class App {
public:
    int run();
private:
    Console io;
    void choose(bool comparison, const GenerateOptions& options);
    void generate();
    void play(Algo algo);
    void ranking(const std::vector<Measurement>& results);
};
