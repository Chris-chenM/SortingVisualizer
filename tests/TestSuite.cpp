#include "TestSuite.h"

#include "Verifier.h"

#include <iostream>
#include <string>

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

    std::cout << "failures=" << failures_ << '\n';
    return failures_ == 0 ? 0 : 1;
}
