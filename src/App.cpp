#include "App.h"

#include "Console.h"
#include "Player.h"
#include "Runner.h"

#include <iostream>
#include <string>

App::App() {}

int App::run() {
    Console console;
    Player player(console);

    // D04 演示：写死示例，菜单在 D05 再接
    Sample sample;
    sample.original.push_back(Item{5, 0});
    sample.original.push_back(Item{2, 1});
    sample.original.push_back(Item{4, 2});
    sample.original.push_back(Item{1, 3});

    RunConfig cfg;
    cfg.algo = Algo::Bubble;

    player.begin(cfg, static_cast<int>(sample.original.size()));

    Runner runner;
    const RunResult result = runner.animate(sample, cfg, player);
    (void)result;

    std::string line;
    std::getline(std::cin, line);
    return 0;
}
