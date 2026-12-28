#include "Verifier.h"

#include <string>
#include <vector>

Check Verifier::verify(const Items& original, const Items& output, bool guaranteed) const {
    Check c;
    const int n = static_cast<int>(original.size());

    if (static_cast<int>(output.size()) != n) {
        c.firstBad = 0;
        c.message = "长度不同：原始 " + std::to_string(n) + " 项，输出 " +
                    std::to_string(output.size()) + " 项";
        return c;
    }
    //处理空数组   
    if (n == 0) {
        c.ordered = true;
        c.sameRecords = true;
        c.ok = true;
        c.message = "空数组";
        return c;//提前返回（Early Return）
    }

    // 检查记录重复和丢失
    std::vector<char> seen(static_cast<std::size_t>(n), 0);
    for (int i = 0; i < n; ++i) {
        const int id = output[static_cast<std::size_t>(i)].origin;

        if (id < 0 || id >= n) {
            c.firstBad = i;
            c.message = "第 " + std::to_string(i) + " 项原编号 " + std::to_string(id) + " 越界";
            return c;
        }
        if (seen[static_cast<std::size_t>(id)]) {
            c.firstBad = i;
            c.message = "原编号 " + std::to_string(id) + " 重复出现，必有记录遗漏";
            return c;
        }
        seen[static_cast<std::size_t>(id)] = 1;
        // 关键字有没有被篡改
        const Item& got = output[static_cast<std::size_t>(i)];
        const Item& want = original[static_cast<std::size_t>(id)];
        if (got.key != want.key) {
            c.firstBad = i;
            c.message = "原编号 " + std::to_string(id) + " 的键被改：原始 " +
                        std::to_string(want.key) + "，输出 " + std::to_string(got.key);
            return c;
        }
    }
    // 检查有序性
    c.sameRecords = true;

    for (int i = 1; i < n; ++i) {
        const Item& a = output[static_cast<std::size_t>(i - 1)];
        const Item& b = output[static_cast<std::size_t>(i)];
        if (a.key > b.key) {
            c.firstBad = i;
            c.message = "第 " + std::to_string(i - 1) + " 与 " + std::to_string(i) +
                        " 项逆序：" + std::to_string(a.key) + " > " + std::to_string(b.key);
            return c;
        }
    }
    c.ordered = true;

    // 检查稳定性
    // 同键记录的原编号必须递增，否则说明本次运行破坏了稳定
    bool hasEqual = false;
    bool stable = true;
    int badAt = -1;
    for (int i = 1; i < n; ++i) {
        const Item& a = output[static_cast<std::size_t>(i - 1)];
        const Item& b = output[static_cast<std::size_t>(i)];
        if (a.key == b.key) {
            hasEqual = true;
            if (a.origin > b.origin) {
                stable = false;
                if (badAt < 0) {
                    badAt = i;
                }
            }
        }
    }

    c.ok = true;
    if (hasEqual) {
        c.observedStable = stable;
        if (!stable) {
            c.firstBad = badAt;
            c.message = "同键记录顺序被打乱，首个反例在第 " + std::to_string(badAt) + " 项";
            // 只有算法承诺稳定时，失序才算排序失败
            if (guaranteed) {
                c.ok = false;
            }
        }
    }

    if (c.message.empty()) {
        c.message = "记录完整、非降序且同键保序";
    }
    return c;
}
