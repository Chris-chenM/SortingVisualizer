#include "App.h"

#include "Catalog.h"

#include <charconv>
#include <string>
#include <system_error>

App::App() : io_(), player_(io_) {}

std::string App::trim(const std::string& s) {
    std::size_t b = 0;
    std::size_t e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r')) {
        ++b;
    }
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r')) {
        --e;
    }
    return s.substr(b, e - b);
}

int App::run() {
    Page page = Page::Home;
    while (page != Page::Exit) {
        switch (page) {
        case Page::Home:
            page = home();
            break;
        case Page::Data:
            page = data();
            break;
        case Page::Choose:
            page = choose();
            break;
        case Page::Play:
            page = play();
            break;
        case Page::Result:
            page = result();
            break;
        case Page::Exit:
        default:
            page = Page::Exit;
            break;
        }
    }
    return 0;
}

Page App::home() {
    std::wstring message;
    for (;;) {
        showHome(message);
        const std::string line = trim(io_.readLine());
        if (io_.inputEof()) {
            return Page::Exit;
        }
        if (line == "1") {
            return Page::Data;
        }
        if (line == "2") {
            message = L"多算法对比将在后续版本实现";
            continue;
        }
        if (line == "3") {
            message = L"成绩同分观察将在后续版本实现";
            continue;
        }
        if (line == "0") {
            return Page::Exit;
        }
        message = L"请输入 0、1、2 或 3";
    }
}

Page App::data() {
    std::wstring message;
    for (;;) {
        showData(message);
        message.clear();
        const std::string line = trim(io_.readLine());
        if (io_.inputEof()) {
            return Page::Exit;
        }
        if (line == "b" || line == "B") {
            return Page::Home;
        }
        if (line == "d" || line == "D") {
            sample_.id += 1;
            sample_.original.clear();
            sample_.original.push_back(Item{5, 0});
            sample_.original.push_back(Item{2, 1});
            sample_.original.push_back(Item{4, 2});
            sample_.original.push_back(Item{1, 3});
            hasSample_ = true;
            return Page::Choose;
        }
        if (line == "m" || line == "M") {
            // 手输子循环：解析失败留在输入页，原样本不变
            std::wstring error;
            for (;;) {
                std::wstring s = L"输入 1～32 个整数，用空格分隔；范围 -9999～9999\r\n";
                s += L"输入 B 放弃并返回数据页\r\n\r\n";
                if (!error.empty()) {
                    s += L"[!] " + error + L"\r\n";
                }
                s += L"数据 > ";
                io_.present(s);

                const std::string text = trim(io_.readLine());
                if (io_.inputEof()) {
                    return Page::Exit;
                }
                if (text == "b" || text == "B") {
                    message = L"已放弃手输，原样本未改变";
                    break;
                }
                Items parsed;
                std::wstring err;
                if (parseManual(text, parsed, err)) {
                    sample_.id += 1;
                    sample_.original = parsed;
                    hasSample_ = true;
                    return Page::Choose;
                }
                error = err;
            }
            continue;
        }
        message = L"目前只支持 D 示例、M 手输或 B 返回";
    }
}

bool App::parseManual(const std::string& line, Items& out, std::wstring& error) const {
    out.clear();
    if (line.empty()) {
        error = L"空行不能代表空数组，请输入 1～32 个整数";
        return false;
    }

    int index = 0;
    std::size_t pos = 0;
    while (pos < line.size()) {
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) {
            ++pos;
        }
        if (pos >= line.size()) {
            break;
        }
        const std::size_t start = pos;
        while (pos < line.size() && line[pos] != ' ' && line[pos] != '\t') {
            ++pos;
        }
        const std::string token = line.substr(start, pos - start);

        long long value = 0;
        const char* first = token.data();
        const char* last = first + token.size();
        const auto res = std::from_chars(first, last, value);
        if (res.ec != std::errc() || res.ptr != last) {
            error = L"第 " + std::to_wstring(index + 1) + L" 个字段不是十进制整数";
            return false;
        }
        if (value < -9999 || value > 9999) {
            error = L"第 " + std::to_wstring(index + 1) + L" 个整数超出 -9999～9999";
            return false;
        }
        if (index >= 32) {
            error = L"最多 32 项，当前输入超过上限";
            return false;
        }
        out.push_back(Item{static_cast<std::int32_t>(value), index});
        ++index;
    }

    if (out.empty()) {
        error = L"空行不能代表空数组，请输入 1～32 个整数";
        return false;
    }
    return true;
}

Page App::choose() {
    std::wstring message;
    for (;;) {
        showChoose(message);
        const std::string line = trim(io_.readLine());
        if (io_.inputEof()) {
            return Page::Exit;
        }
        if (line == "b" || line == "B") {
            return Page::Data;
        }
        if (line == "1") {
            cfg_.algo = Algo::Bubble;
            return Page::Play;
        }
        if (line == "2") {
            cfg_.algo = Algo::Insertion;
            return Page::Play;
        }
        if (line == "3") {
            cfg_.algo = Algo::Selection;
            return Page::Play;
        }
        message = L"目前只支持编号 1～3 或 B 返回";
    }
}

Page App::play() {
    if (!hasSample_) {
        return Page::Data;
    }

    player_.begin(cfg_, static_cast<int>(sample_.original.size()));
    last_ = runner_.animate(sample_, cfg_, player_);

    if (last_.cancelled) {
        return Page::Choose; // 取消：丢弃工作副本，原件仍保留
    }
    return Page::Result;
}

Page App::result() {
    for (;;) {
        showResult();
        const std::string line = trim(io_.readLine());
        if (io_.inputEof()) {
            return Page::Exit;
        }
        if (line == "r" || line == "R") {
            return Page::Play;
        }
        if (line == "a" || line == "A") {
            return Page::Choose;
        }
        if (line == "d" || line == "D") {
            return Page::Data;
        }
        if (line == "b" || line == "B") {
            return Page::Home;
        }
    }
}

void App::showHome(const std::wstring& message) const {
    std::wstring s;
    s += L"SORT LAB    排序算法演示\r\n";
    s += L"--------------------------------------------------------------------\r\n";
    s += L" 1  学习一种排序       1..32 项，逐步观察\r\n";
    s += L" 2  多算法对比         （尚未实现）\r\n";
    s += L" 3  成绩同分观察       （尚未实现）\r\n";
    s += L" 0  退出\r\n";
    s += L"\r\n";
    if (!message.empty()) {
        s += L"[!] " + message + L"\r\n";
    }
    s += L"选择 > ";
    io_.present(s);
}

void App::showData(const std::wstring& message) const {
    std::wstring s;
    s += L"数据 / 学习\r\n";
    s += L"--------------------------------------------------------------------\r\n";
    s += L" D  示例 [5,2,4,1]     M 手输     G 生成（未实现）     U 复用（未实现）\r\n";
    s += L" B  返回首页\r\n";
    s += L"\r\n";
    if (!message.empty()) {
        s += L"[!] " + message + L"\r\n";
    }
    s += L"来源 [D] > ";
    io_.present(s);
}

void App::showChoose(const std::wstring& message) const {
    std::wstring s;
    s += L"选择算法 / 学习\r\n";
    s += L"--------------------------------------------------------------------\r\n";
    s += L" 1  A1 冒泡\r\n";
    s += L" 2  A2 插入\r\n";
    s += L" 3  A3 选择\r\n";
    s += L" 4  A4 三路快速（未实现）\r\n";
    s += L" 5  A5 归并（未实现）\r\n";
    s += L" 6  A6 堆（未实现）\r\n";
    s += L" 7  A7 基数（未实现）\r\n";
    s += L" 8  A8 插入归并（未实现）\r\n";
    s += L" 9  AUTO 自动选择（未实现）\r\n";
    s += L" B  返回数据页\r\n";
    s += L"\r\n";
    if (!message.empty()) {
        s += L"[!] " + message + L"\r\n";
    }
    s += L"选择 [1] > ";
    io_.present(s);
}

void App::showResult() const {
    const Row& row = last_.row;
    const Check& check = row.check;

    std::wstring s;
    s += L"单次结果 / ";
    s += Catalog::info(row.requested).title;
    s += L"    样本 #" + std::to_wstring(sample_.id);
    s += check.ok ? L"    PASS\r\n" : L"    FAIL\r\n";
    s += L"--------------------------------------------------------------------\r\n";

    s += L"输入  ";
    for (std::size_t i = 0; i < sample_.original.size(); ++i) {
        const Item& it = sample_.original[i];
        s += std::to_wstring(it.key) + L"#" + std::to_wstring(it.origin);
        if (i + 1 < sample_.original.size()) {
            s += L"  ";
        }
    }
    s += L"\r\n输出  ";
    for (std::size_t i = 0; i < last_.output.size(); ++i) {
        const Item& it = last_.output[i];
        s += std::to_wstring(it.key) + L"#" + std::to_wstring(it.origin);
        if (i + 1 < last_.output.size()) {
            s += L"  ";
        }
    }
    s += L"\r\n\r\n";

    s += L"顺序  ";
    s += check.ordered ? L"通过" : L"失败";
    s += L"    记录  ";
    s += check.sameRecords ? L"通过" : L"失败";
    s += L"\r\n";

    s += L"比较 " + std::to_wstring(row.stats.comparisons);
    s += L"    交换 " + std::to_wstring(row.stats.swaps);
    s += L"    写入 " + std::to_wstring(row.stats.mainWrites + row.stats.tempWrites);
    s += L"（主 " + std::to_wstring(row.stats.mainWrites) + L" 临 " +
         std::to_wstring(row.stats.tempWrites) + L"）";
    s += L"    循环 " + std::to_wstring(row.stats.loops);
    s += L"    调用 " + std::to_wstring(row.stats.calls);
    s += L"\r\n";

    s += L"辅助峰值估算 " + std::to_wstring(row.stats.peakBytes) + L" B    递归 ";
    s += (row.stats.maxDepth == 0) ? L"N/A" : std::to_wstring(row.stats.maxDepth);
    s += L"    静态循环 " + std::to_wstring(Catalog::info(row.requested).staticLoops) + L" 层\r\n";

    s += L"稳定 理论：";
    s += row.guaranteed ? L"保证" : L"不保证";
    s += L"    本次：";
    if (!check.observedStable.has_value()) {
        s += L"N/A";
    } else {
        s += *check.observedStable ? L"保序" : L"失序";
    }
    s += L"\r\n\r\n";

    s += L"[R 重播] [A 换算法] [D 换数据] [B 首页]\r\n";
    s += L"操作 > ";
    io_.present(s);
}
