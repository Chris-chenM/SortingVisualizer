#pragma once

#include "Console.h"
#include "Player.h"
#include "Runner.h"
#include "Types.h"

// 程序主循环：维护会话状态，负责页面之间的切换
class App {
public:
    App();
    int run();

private:
    Page home();
    Page data();
    Page choose();
    Page play();
    Page result();

    void showHome(const std::wstring& message) const;
    void showData(const std::wstring& message) const;
    void showChoose(const std::wstring& message) const;
    void showResult() const;

    static std::string trim(const std::string& s);
    // 解析手输的一行整数；成功填 out，失败填 error
    bool parseManual(const std::string& line, Items& out, std::wstring& error) const;

    Console io_;
    Player player_;
    Runner runner_;
    Sample sample_;
    RunConfig cfg_;
    RunResult last_;
    bool hasSample_{false};
};
