#include "TestSuite.h"  // 引入测试用例集合

#include "Algorithms.h"  // 引入排序算法类
#include "DataFactory.h"  // 引入样本生成接口
#include "Benchmark.h"  // 引入性能测量与排名接口
#include "Console.h"  // 引入控制台绘图与输入接口
#include "Player.h"  // 引入动画播放器
#include <unordered_set>  // 引入用于快速判重的哈希集合
#include "Catalog.h"  // 引入算法目录和源码行信息
#include "Ops.h"  // 引入排序操作与作用域统计工具
#include "Runner.h"  // 引入演示运行器
#include "Verifier.h"  // 引入结果校验接口

#include <algorithm>  // 引入查找、比较和范围处理等标准算法
#include <iostream>  // 引入标准输入输出流
#include <limits>  // 引入数值类型的边界信息
#include <string>  // 引入普通字符串和宽字符串

// 模拟播放器，检查动画指向的源代码行是否真的能在面板中找到。
class SourceProbe : public IStepSink {  // 用测试接收者检查动画与源码的行号映射
public:  // 以下接口可由类外调用
    bool valid = true;  // 初始假设所有动作都能找到源码
    int actions = 0;  // 累计实际操作帧数量

    void onStep(const Step& step, const Items&, const Stats&) override {  // 只关心动作，省略未使用的数组和统计参数名
        if (step.action == Action::Start || step.action == Action::Done) return;  // 开始帧和完成帧不对应具体排序语句
        ++actions;  // 记录又收到一个算法动作
        for (const auto& line : Catalog::source(step.active)) {  // 遍历当前算法及其辅助函数的源码行
            if (line.number == step.line) return;  // 行号匹配即通过本次检查
        }  // 结束遍历循环
        valid = false;  // 扫描完仍未匹配则保留失败标记
    }  // 结束onStep 函数
};  // 结束SourceProbe 类型定义

const char* Probe::actionName(Action action) {  // 为日志生成可读动作名
    switch (action) {  // 按枚举选择对应的文字
    case Action::Start:  // 识别初始帧
        return "开始";  // 显示演示开始
    case Action::Compare:  // 识别关键字比较
        return "比较";  // 显示比较操作
    case Action::Swap:  // 识别两项互换
        return "交换";  // 显示交换操作
    case Action::Temp:  // 识别写入临时缓冲区
        return "临时写";  // 标出临时写入
    case Action::Write:  // 识别写入主数组
        return "写回";  // 标出写回操作
    case Action::Pivot:  // 识别划分基准
        return "基准";  // 显示基准提示
    case Action::Local:  // 识别已排好的子区间
        return "局部有序";  // 显示局部有序
    case Action::Fixed:  // 识别位置已经固定的记录
        return "就位";  // 显示就位提示
    case Action::Decide:  // 识别算法选择动作
        return "选择";  // 标记决策步骤
    case Action::Done:  // 识别结束帧
        return "完成";  // 显示排序结束
    }  // 结束分支选择
    return "?";  // 未识别的枚举用问号代替
}  // 结束Probe::actionName 函数

void Probe::onStep(const Step& step, const Items& a, const Stats& stats) {  // 接收算法通知并按需输出动作日志
    (void)a;  // 显式说明本探针不使用完整数组
    ++steps_;  // 无论是否打印都记录一次调用
    if (!print_) {  // 静默模式只计数，不输出
        return;  // 提前结束本次函数调用
    }  // 结束条件分支

    std::cout << "  #" << steps_ << ' ' << actionName(step.action) << " 第" << step.line << "行";  // 打印动作编号、名称及源文件行号
    if (step.left.area != Area::None) {  // 左操作数存在时才显示
        std::cout << " 左=" << step.left.value.key << '#' << step.left.value.origin;  // 同时输出关键字和编号以区分相同值
    }  // 结束条件分支
    if (step.right.area != Area::None) {  // 右操作数存在时才显示
        std::cout << " 右=" << step.right.value.key << '#' << step.right.value.origin;  // 输出右侧记录的关键字及原编号
    }  // 结束条件分支
    std::cout << " | C=" << stats.comparisons << " S=" << stats.swaps << " W=" << stats.mainWrites  // 打印比较、交换和主数组写入累计数
              << " L=" << stats.loops << " 调用=" << stats.calls << '\n';  // 补上循环与调用次数后换行
}  // 结束Probe::onStep 函数

bool TestSuite::check(bool ok, const char* name) {  // 统一处理单个测试断言
    if (ok) std::cout << "[PASS] ";
    else std::cout << "[FAIL] ";
    std::cout << name << '\n';
    if (!ok) {  // 仅在条件不满足时累加失败数
        ++failures_;  // 保留错误总数，不中断其他用例
    }  // 结束条件分支
    return ok;  // 把原判断结果返回调用方
}  // 结束TestSuite::check 函数

Items TestSuite::seq(std::initializer_list<int> keys) {  // 将简短数列变成测试需要的完整记录
    Items v;  // 建立空的动态数组
    int id = 0;  // 原编号从零开始
    for (int k : keys) {  // 按传入顺序读取各个键
        v.push_back(Item{static_cast<std::int32_t>(k), id});  // 构造包含 32 位关键字和原编号的记录
        ++id;  // 为下一条记录准备编号
    }  // 结束遍历循环
    return v;  // 返回构造好的输入
}  // 结束TestSuite::seq 函数

bool TestSuite::expectVerify(const char* name, const Items& in, const Items& out, bool guaranteed,  // 对比校验器实际结论与测试预期
                             bool wantOk, bool wantStableKnown, bool wantStable) {  // 三个布尔量区分通过、可观察和实际稳定性
    Verifier v;  // 创建待测校验器
    const Check c = v.verify(in, out, guaranteed);  // 以给定稳定性承诺检查输入输出

    const bool knownOk = c.observedStable.has_value() == wantStableKnown;  // 检查可选值是否应当存在
    const bool stableOk = !wantStableKnown || c.observedStable.value_or(!wantStable) == wantStable;  // 预期可观察时必须匹配，缺失值用相反值使比较失败
    const bool ok = c.ok == wantOk && knownOk && stableOk;  // 总体判定和两个稳定性条件必须同时满足

    if (!ok) {  // 仅在不符合预期时打印诊断
        const char* stability = "N/A";
        if (c.observedStable.has_value()) {
            if (*c.observedStable) stability = "保序";
            else stability = "失序";
        }
        std::cout << "       ok=" << c.ok << " ordered=" << c.ordered  // 列出实际通过状态和顺序检查结果
                  << " sameRecords=" << c.sameRecords << " 稳定="  // 追加记录完整性状态
                  << stability
                  << " 首差异=" << c.firstBad << " 说明=" << c.message << '\n';  // 列出首个异常下标和原因
    }  // 结束条件分支
    return check(ok, name);  // 把本例纳入统一统计
}  // 结束校验器结果对照函数

int TestSuite::runAll() {  // 测试总入口，以下各组共享失败计数
    {  // 缩小局部变量的作用域，离开时自动析构
        Console console;  // 创建用于排版测试的控制台
        Player player(console);  // 绑定测试播放器
        player.begin(seq({3, -2, 0, 3}));  // 包含负数、零和重复键，供柱高测试
        player.handle('P');  // 用大写暂停命令进入暂停状态
        player.handle('p');  // 重复发小写命令检查是否保持暂停
        const Console::Size screen{80, 25};  // 模拟八十列二十五行的窗口
        player.handle(Console::buttonKey(30, 24, screen));  // 模拟点击滑块最左端
        player.handle('-');  // 在最低速继续减速以检查下限
        check(player.state().paused && player.state().delayMs() == 300, "暂停后减速保持暂停，最低 0.5x");  // 半倍速每帧应等待三百毫秒
        Step step;  // 准备一帧手工构造的操作
        step.action = Action::Compare;  // 指定要模拟比较动作
        for (const auto& line : Catalog::source(Algo::Bubble)) {  // 查找冒泡排序实际展示的源代码
            if (line.text.find(L"op.cmp(") != std::wstring::npos) step.line = line.number;  // 取得比较语句的真实行号，避免写死行号
        }  // 结束遍历循环
        step.left = Ref{Area::Main, 0, Item{-2, 0}};  // 设置左侧被比较的记录
        const auto frame = Console::formatFrame(step, seq({-2, 0, 3}), Stats{}, player.state(), screen, false);  // 生成无颜色的文字画面
        const auto tinted = Console::formatFrame(step, seq({-2, 0, 3}), Stats{}, player.state(), screen, true);  // 同样数据生成带颜色的画面
        check(step.line > 0 && frame.find(L"op.cmp(") != std::wstring::npos &&  // 确保确实定位到了比较语句
              tinted.find(L"\x1b[48;2;10;66;83m") != std::wstring::npos &&  // 检查执行行有专用背景色
              tinted.find(L"\x1b[38;2;218;152;255m") != std::wstring::npos,  // 检查关键字的前景色控制串
              "源码面板跟随真实比较行并显示背景和关键字颜色");  // 为该组源码定位断言命名
        check(tinted.find(L"\x1b[48;2;0;177;211m") != std::wstring::npos &&  // 检查普通横条的背景色
              tinted.find(L"\x1b[48;2;250;162;57m") != std::wstring::npos, "普通柱蓝青色，操作柱橙色");  // 检查当前操作使用的高亮色
        check(frame.find(L"Algorithms.cpp") != std::wstring::npos && frame.find(L"伪代码") == std::wstring::npos && frame.find(L"[ 开始 ]") > frame.rfind(L"█") &&  // 确认显示真实源码且开始按钮在条形图下方
              std::count(frame.begin(), frame.end(), L'\n') == 25, "右上角源码，操作栏位于末行");  // 核对整帧行数不超过模拟屏幕
        check(frame.find(L"[ 开始 ]") != std::wstring::npos &&  // 暂停时控制区应提供开始按钮
              frame.find(L"0.5x") != std::wstring::npos &&  // 显示的速率应与播放器一致
              frame.find(L"██│") == std::wstring::npos && frame.find(L"│██") != std::wstring::npos &&  // 确认条形图从左侧基线向右延伸
              frame.find(L"标记") == std::wstring::npos && frame.find(L"辅助峰值") == std::wstring::npos,  // 精简页面不应出现多余统计项
              "精简播放页：各柱共用左侧基线，隐藏额外信息");  // 记录播放布局检查名称
        check(frame.find(L"下标") == std::wstring::npos && frame.find(L"柱状图") == std::wstring::npos &&  // 检查已去掉不需要的标签
              frame.find(L"   -2 ") != std::wstring::npos && GenerateOptions{}.size == 15,  // 检查负值对齐及默认样本量
              "左侧仅保留数值，默认生成 15 项");  // 给默认显示约定的断言命名
        const auto bars = Console::formatFrame(step, seq({-2, 0, 3, 3}), Stats{}, player.state(), screen, false);  // 生成含重复最大值的一帧
        const auto partial = Console::formatFrame(step, seq({-2, -2, 3, 3}), Stats{}, player.state(), screen, false);  // 模拟写回中间状态，数组暂时少了一种值
        const auto longest = L"│" + std::wstring(69, L'█') + L"\r\n";  // 准备最高等级横条的预期文本
        check(bars.find(L"│" + std::wstring(23, L'█') + L"\r\n") != std::wstring::npos &&  // 最低等级应占二十三格
              bars.find(L"│" + std::wstring(46, L'█') + L"\r\n") != std::wstring::npos &&  // 第二级应占四十六格
              bars.find(longest + L"    3 " + longest) != std::wstring::npos &&  // 相同最大值应连续绘制等长横条
              partial.find(longest) != std::wstring::npos, "等差柱长、同值同长、写回时刻度固定");  // 即使中途缺少某个键，最高等级长度仍应不变
        player.handle(Console::buttonKey(15, 24, screen));  // 模拟点击底部开始按钮
        player.handle(Console::buttonKey(40, 24, screen));  // 把滑块拖回中间位置
        check(!player.state().paused && player.state().delayMs() == 150, "点击开始与 1.0x");  // 一倍速应恢复播放且每帧一百五十毫秒
        player.handle(Console::buttonKey(60, 24, screen));  // 点击滑块最右端
        check(player.state().delayMs() == 75 && !Console::buttonKey(61, 24, screen) &&  // 检查二倍速延时，并验证右侧一格无效
              !Console::buttonKey(40, 5, screen), "滑杆右端 2.0x，忽略区域外点击");  // 同列但没有落在控制行也要忽略
        const auto playing = console.format(step, seq({-2, 0, 3, 3}), Stats{}, player.state());  // 按当前真实窗口参数生成播放帧
        check(playing.find(L"[ 暂停 ]") != std::wstring::npos &&  // 播放时按钮文字应改成暂停
              playing.find(L"2.0x") != std::wstring::npos, "播放中显示中途暂停和倍速");  // 核对最大倍速的文字显示
        player.handle(Console::buttonKey(15, 24, screen));  // 再次点击同一个控制按钮
        check(player.state().paused, "同一个按钮再次点击暂停");  // 确认已从播放切回暂停
    }  // 结束局部作用域
    std::cout << "== 基础冒烟 ==\n";  // 打印基础测试分隔标题
    check(1 + 1 == 2, "smoke: 1+1");  // 用恒真算式确认测试报告可以输出

    std::cout << "== T15 校验器：合法结果与伪造的假答案 ==\n";  // 开始检查校验器能否拒绝伪造结果
    const Items dup = seq({1, 2, 2});  // 准备带两个相等键的有序数组

    // 合法：输出就是输入，且同键保序
    expectVerify("T15-01 合法结果", dup, dup, true, true, true, true);  // 原样输出应通过并能观察到保序

    // 漏项 + 重复编号：看起来有序，但少了一条、多了一条
    expectVerify("T15-02 漏项与重复编号", dup, Items{{1, 0}, {1, 0}, {2, 2}}, true, false, false,  // 同一编号出现两次，缺少另一条记录
                 false);  // 完整性未通过时不判定稳定性

    // 换键：编号齐全，但原编号 1 的键从 2 被改成了 3
    expectVerify("T15-03 键被篡改", dup, Items{{1, 0}, {3, 1}, {2, 2}}, true, false, false, false);  // 原编号正确但关键字被改动，应拒绝

    // 乱序：记录完整，但相邻两项逆序
    expectVerify("T15-04 相邻逆序", dup, Items{{2, 2}, {1, 0}, {2, 1}}, true, false, false, false);  // 记录齐全却未排好，也应拒绝

    // 同键失序：算法承诺稳定 → 判失败
    expectVerify("T15-05 同键失序（承诺稳定）", dup, Items{{1, 0}, {2, 2}, {2, 1}}, true, false,  // 稳定算法若交换同键次序必须判错
                 true, false);  // 有同键可观察，实际没有保序

    // 同键失序，但算法本来就不承诺稳定 → 排序仍算通过，只是记录失序
    expectVerify("T15-06 同键失序（不保证稳定）", dup, Items{{1, 0}, {2, 2}, {2, 1}}, false, true,  // 无稳定承诺时同键失序不影响有序性判定
                 true, false);  // 仍应报告观察到了失序

    // 无同键：稳定性观察必须是 N/A
    const Items noDup = seq({3, 1, 2});  // 构造互不相等的三个键
    expectVerify("T15-07 无同键时观察为 N/A", noDup, Items{{1, 1}, {2, 2}, {3, 0}}, true, true,  // 输出已排序且没有重复键
                 false, false);  // 稳定性应无观测值

    // 长度不同：最先被长度检查拦下
    expectVerify("T15-08 长度不同", dup, seq({1, 2}), true, false, false, false);  // 漏掉一项会导致长度不同

    std::cout << "== Ops 计数与 Scope ==\n";  // 输出操作计数测试标题
    {  // 缩小局部变量的作用域，离开时自动析构
        Items a = seq({5, 2, 4, 1});  // 准备可以比较和交换的四条记录
        Ops op;  // 创建独立操作对象
        op.reset(true, nullptr, Algo::Bubble);  // 开启统计，空接收者关闭动画

        const int r = op.cmp(a, Ref{Area::Main, 0, a[0]}, Ref{Area::Main, 1, a[1]}, 1);  // 比较第一项五和第二项二
        check(r == 1 && op.totals().comparisons == 1, "Ops: cmp 只看键并计一次比较");  // 预期左侧较大且只记一次逻辑比较

        op.swapAt(a, 0, 1, 2);  // 交换前两项并传入模拟行号
        check(a[0].key == 2 && a[1].key == 5, "Ops: swapAt 交换记录");  // 核对交换后的两个值
        check(op.totals().swaps == 1 && op.totals().mainWrites == 2,  // 确认一次交换对应两个位置被写入
              "Ops: 交换记 1 次交换、2 次主写入");  // 标记交换统计断言

        op.swapAt(a, 0, 0, 3);  // 尝试把零号位置与自身交换
        check(op.totals().swaps == 1 && op.totals().mainWrites == 2, "Ops: 自交换跳过");  // 确认自交换未改变统计

        op.put(a, a, Area::Main, 0, Item{9, 0}, 4);  // 直接写入主数组第一格
        check(op.totals().mainWrites == 3 && a[0].key == 9, "Ops: put 主数组记主写入");  // 检查新值和累计主写次数

        Items tmp(1);  // 建立只有一个位置的临时区
        op.put(a, tmp, Area::Temp, 0, Item{7, 9}, 5);  // 向临时区写入一条指定记录
        check(op.totals().tempWrites == 1 && tmp[0].key == 7, "Ops: put 临时数组记临时写入");  // 确认临时写入独立计数

        op.loop();  // 模拟第一次进入循环体
        op.loop();  // 模拟第二次进入循环体
        check(op.totals().loops == 2, "Ops: loop 计循环体进入次数");  // 循环累计值应为二

        {  // 缩小局部变量的作用域，离开时自动析构
            Scope fn(op, true);  // 创建递归函数作用域对象
            check(op.totals().calls == 1 && op.totals().activeDepth == 1, "Scope: 进入记调用与深度");  // 构造完成时调用数和当前深度都为一
        }  // fn 在此析构，退出递归层
        check(op.totals().activeDepth == 0 && op.totals().maxDepth == 1, "Scope: 退出后深度归零");  // 离开作用域后当前深度归零，最大值保留

        {  // 缩小局部变量的作用域，离开时自动析构
            Scope buf(op, Count{2} * static_cast<Count>(sizeof(Item)));  // 登记两条记录所需的缓冲空间
            check(op.totals().peakBytes == 2 * sizeof(Item), "Scope: 缓冲峰值");  // 核对字节峰值
        }  // buf 在此析构，扣回登记的字节数
        check(op.totals().liveBytes == 0, "Scope: 缓冲释放后存活归零");  // 析构后当前占用应归零
    }  // 结束局部作用域

    std::cout << "== T11 冒泡：动作序列与计数 ==\n";  // 输出冒泡动作测试标题
    {  // 缩小局部变量的作用域，离开时自动析构
        RunConfig cfg;  // 创建运行配置
        cfg.algo = Algo::Bubble;  // 明确指定冒泡算法
        Algorithms alg;  // 准备直接调用排序入口

        Items a = seq({5, 2, 4, 1});  // 准备可手算的四项输入
        Probe probe(true);  // 启用逐帧日志以便检查操作顺序
        Ops op;  // 为本组建立统计对象
        op.reset(true, &probe, Algo::Bubble);  // 把测试探针作为动作接收者
        alg.run(a, cfg, op);  // 带通知执行一次冒泡

        std::cout << "  ---- 最终:";  // 准备输出排序结果
        for (const Item& it : a) {  // 遍历排好的记录
            std::cout << ' ' << it.key << '#' << it.origin;  // 同时打印数值与原编号
        }  // 结束遍历循环
        std::cout << "  共 " << probe.steps() << " 个动作\n";  // 显示接收到的总动作数

        check(a[0].key == 1 && a[1].key == 2 && a[2].key == 4 && a[3].key == 5,  // 逐项核对最终关键字
              "T11-01 冒泡结果 [1,2,4,5]");  // 说明预期升序结果
        check(a[0].origin == 3 && a[1].origin == 1 && a[2].origin == 2 && a[3].origin == 0,  // 检查原编号与关键字是否仍一一对应
              "T11-02 原编号随记录一起移动");  // 说明整条记录必须一起移动
        check(op.totals().comparisons == 6, "T11-03 比较 6 次");  // 三趟相邻比较共三加二加一
        check(op.totals().swaps == 5, "T11-04 交换 5 次");  // 原数组五个逆序对需要五次相邻交换
        check(op.totals().mainWrites == 10, "T11-05 写入 10 次");  // 每次交换写两格
        check(op.totals().loops == 9, "T11-06 循环 9 次");  // 三次外循环加六次内循环
        check(op.totals().calls == 1, "T11-07 函数调用 1 次");  // 只进入一次冒泡函数
        check(probe.steps() > 0, "T11-08 Probe 收到动作通知");  // 确认探针确实收到动作

        Items b = seq({5, 2, 4, 1});  // 重新准备相同的未排序输入
        Ops op2;  // 使用另一个独立统计对象
        op2.reset(true, nullptr, Algo::Bubble);  // 开启统计但不接收动画
        alg.run(b, cfg, op2);  // 重新执行相同算法
        check(b[0].key == a[0].key && b[3].key == a[3].key, "T11-09 开/关通知结果一致");  // 核对有无通知时的首尾元素
        check(op2.totals().comparisons == op.totals().comparisons &&  // 比较两次运行的逻辑比较数
                  op2.totals().swaps == op.totals().swaps &&  // 核对交换数量
                  op2.totals().mainWrites == op.totals().mainWrites &&  // 核对主数组写入量
                  op2.totals().loops == op.totals().loops,  // 核对循环次数
              "T11-10 开/关通知计数一致");  // 以上统计都不应受通知开关影响

        Items c = seq({1, 2, 3, 4});  // 构造已经有序的输入
        Ops op3;  // 为早停测试创建独立计数器
        op3.reset(true, nullptr, Algo::Bubble);  // 只计数不播放
        alg.run(c, cfg, op3);  // 执行应提前结束的冒泡排序
        check(op3.totals().comparisons == 3 && op3.totals().swaps == 0 &&  // 第一趟只需三次比较且不交换
                  op3.totals().mainWrites == 0 && op3.totals().loops == 4,  // 没有写入，循环体共执行四次
              "T11-11 已排序时早停 C=3 S=0 W=0 L=4");  // 为早停计数断言命名

        Items empty;  // 准备零长度数组
        Ops op4;  // 创建空数组用的统计对象
        op4.reset(true, nullptr, Algo::Bubble);  // 开启空数组统计
        alg.run(empty, cfg, op4);  // 验证公共入口能处理没有元素的情况
        Items one = seq({7});  // 准备只有一条记录的数组
        Ops op5;  // 单独维护单项测试计数
        op5.reset(true, nullptr, Algo::Bubble);  // 开启计数但不播放
        alg.run(one, cfg, op5);  // 验证单项输入的早返回逻辑
        check(op4.totals().calls == 0 && op5.totals().calls == 0 &&  // 两种输入都不应进入具体排序函数
                  op5.totals().comparisons == 0,  // 单项输入也无需比较
              "T11-12 空数组与单项不记调用");  // 标记公共入口边界测试
    }  // 结束局部作用域

    std::cout << "== T03 两项与重复键 ==\n";  // 开始两项输入和重复键测试
    {  // 缩小局部变量的作用域，离开时自动析构
        Algorithms alg;  // 创建共用算法对象
        RunConfig cfg;  // 准备测试配置
        cfg.algo = Algo::Bubble;  // 本组固定使用冒泡

        // [2,1] -> [1,2]
        const Items in1 = seq({2, 1});  // 构造逆序的两个元素
        Items x = in1;  // 复制输入，保留原件用于校验
        Ops o;  // 建立第一组统计
        o.reset(true, nullptr, Algo::Bubble);  // 开启详细计数
        alg.run(x, cfg, o);  // 执行逆序对排序
        check(x[0].key == 1 && x[1].key == 2, "T03-01 [2,1] 排成 [1,2]");  // 检查两个值是否已升序
        check(o.totals().comparisons == 1 && o.totals().swaps == 1,  // 一次比较应触发一次交换
              "T03-01 比较 1 次、交换 1 次");  // 标注逆序对的预期操作量
        expectVerify("T03-01 校验通过", in1, x, true, true, false, false);  // 无相等键，校验通过但稳定性无法观察

        // [1,2] 已经有序：只比较 1 次就早停
        const Items in2 = seq({1, 2});  // 构造顺序正确的两个元素
        Items y = in2;  // 用工作副本保护输入
        Ops o2;  // 为有序对单独计数
        o2.reset(true, nullptr, Algo::Bubble);  // 启用统计并禁用动画
        alg.run(y, cfg, o2);  // 运行有序样本
        check(o2.totals().comparisons == 1 && o2.totals().swaps == 0,  // 相邻有序只比较不交换
              "T03-02 [1,2] 比较 1 次、不交换");  // 说明有序对的计数要求

        // [2,2] 两条记录都要保留，且原顺序不变
        const Items in3 = seq({2, 2});  // 构造相等的两个键
        Items z = in3;  // 保留输入副本以便对照编号
        Ops o3;  // 为重复键单独计数
        o3.reset(true, nullptr, Algo::Bubble);  // 打开统计开关
        alg.run(z, cfg, o3);  // 对相等元素执行冒泡
        check(z.size() == 2 && z[0].origin == 0 && z[1].origin == 1,  // 确认两条记录均保留且编号顺序不变
              "T03-03 [2,2] 保留两条记录且保序");  // 标出相等键稳定性检查
        expectVerify("T03-03 校验通过", in3, z, true, true, true, true);  // 校验器应确认记录完整且同键保序
    }  // 结束局部作用域

    std::cout << "== Runner::animate ==\n";  // 开始完整动画流程测试
    {  // 缩小局部变量的作用域，离开时自动析构
        Sample s;  // 创建演示样本
        s.original = seq({5, 2, 4, 1});  // 使用已手算过的四项数据
        RunConfig cfg;  // 准备动画配置
        cfg.algo = Algo::Bubble;  // 指定冒泡执行

        Probe sink(false);  // 只接收帧数，不输出逐帧日志
        Runner runner;  // 创建演示运行器
        const RunResult r = runner.animate(s, cfg, sink);  // 通过正式动画入口执行并取回结果

        check(r.row.check.ok, "Runner: 结果校验通过");  // 检查内部校验器是否放行
        check(r.output[0].key == 1 && r.output[3].key == 5, "Runner: 输出已排序");  // 核对最小值和最大值的位置
        check(r.row.stats.comparisons == 6 && r.row.stats.swaps == 5 &&  // 核对手算的比较数和交换数
                  r.row.stats.mainWrites == 10 && r.row.stats.loops == 9,  // 继续核对写入数和循环数
              "Runner: 计数与手算一致");  // 标出统计与手算结果的对照
        check(sink.steps() == 13, "Runner: 初始帧 + 11 个动作 + 完成帧");  // 六次比较和五次交换之外还有首尾两帧
        check(s.original[0].key == 5 && s.original[3].key == 1, "Runner: 原件未被修改");  // 检查演示没有改写样本原件
    }  // 结束局部作用域

    std::cout << "== A2 插入 / A3 选择 ==\n";  // 对比两种排序在相等键上的行为
    {  // 缩小局部变量的作用域，离开时自动析构
        Runner runner;  // 两个算法复用同一个运行器
        Probe sink(false);  // 用静默探针接收通知

        Sample s;  // 建立重复键样本
        s.original = seq({90, 90, 60});  // 末尾的小值可触发选择排序的远距离交换
        RunConfig cfg;  // 复用配置并逐次更换算法

        cfg.algo = Algo::Insertion;  // 先运行直接插入
        const RunResult r = runner.animate(s, cfg, sink);  // 获得插入排序演示结果
        check(r.row.check.ok && r.row.check.observedStable.has_value() &&  // 校验通过且稳定性确有观察值
                  *r.row.check.observedStable,  // 确认观察结果为真
              "A2 [90,90,60] 稳定且校验通过");  // 标注插入排序的稳定性用例
        check(r.output[0].origin == 2 && r.output[1].origin == 0 && r.output[2].origin == 1,  // 六十移到最前，两个九十的原编号仍递增
              "A2 [90,90,60] 同分保持输入顺序");  // 核对保序后的完整编号排列

        cfg.algo = Algo::Selection;  // 切换到简单选择排序
        const RunResult r2 = runner.animate(s, cfg, sink);  // 用同一份原始样本再运行
        check(r2.row.check.ok && r2.row.check.observedStable.has_value() &&  // 允许排序通过且存在稳定性观测结果
                  !*r2.row.check.observedStable,  // 此样本中两个九十相对位置被打乱
              "A3 [90,90,60] 同分失序但排序仍正确");  // 选择排序未承诺稳定，故仍可通过
        check(r2.output[0].key == 60 && r2.output[0].origin == 2,  // 检查最小记录及其原编号
              "A3 [90,90,60] 输出 [60,90,90]");  // 说明期望的关键字顺序

        // 极值混排：各算法都必须得到正确顺序
        const std::int32_t low = std::numeric_limits<std::int32_t>::min();  // 取有符号 32 位整数的最小值
        const std::int32_t high = std::numeric_limits<std::int32_t>::max();  // 取对应最大值
        for (Algo a : {Algo::Bubble, Algo::Insertion, Algo::Selection, Algo::Merge}) {  // 依次验证四种算法能处理极端整数
            Sample se;  // 为当前算法构造独立样本
            se.original = Items{{0, 0}, {high, 1}, {low, 2}, {0, 3}};  // 混合两个零和两个极值，检验比较是否正确
            RunConfig ce;  // 创建极值测试配置
            ce.algo = a;  // 指定当前遍历的算法
            const RunResult re = runner.animate(se, ce, sink);  // 通过运行器处理极值样本
            check(re.row.check.ok && re.output[0].key == low && re.output[3].key == high,  // 核对校验状态和两个极值位置
                  "极值混排：算法结果正确");  // 标记极端输入测试
        }  // 结束遍历循环

        // 与手算核对计数
        Algorithms alg;  // 直接调用算法核对详细计数
        RunConfig cb;  // 准备可切换算法的配置

        cb.algo = Algo::Insertion;  // 先选直接插入
        Items x = seq({5, 2, 4, 1});  // 建立手算输入
        Ops op;  // 创建插入排序操作对象
        op.reset(true, nullptr, Algo::Insertion);  // 启用插入统计
        alg.run(x, cb, op);  // 排序并记录操作次数
        check(op.totals().comparisons == 6 && op.totals().swaps == 0 &&  // 直接插入有比较和后移，不调用交换
                  op.totals().mainWrites == 8 && op.totals().loops == 9 &&  // 核对主数组写入和循环次数
                  op.totals().calls == 1,  // 只应登记一次函数调用
              "A2 [5,2,4,1] 计数 6/0/8/9");  // 说明插入排序各项期望值

        cb.algo = Algo::Selection;  // 切换为选择排序
        Items y = seq({5, 2, 4, 1});  // 重新从同样的乱序输入开始
        Ops op2;  // 建立独立的选择排序计数器
        op2.reset(true, nullptr, Algo::Selection);  // 初始化选择排序统计
        alg.run(y, cb, op2);  // 执行简单选择
        check(op2.totals().comparisons == 6 && op2.totals().swaps == 1 &&  // 核对此例只需一次交换
                  op2.totals().mainWrites == 2 && op2.totals().loops == 9,  // 该交换产生两次写入，内外循环合计九次
              "A3 [5,2,4,1] 计数 6/1/2/9");  // 标出简单选择的预期计数

        // T13：连续运行从零开始
        cb.algo = Algo::Bubble;  // 切换回冒泡排序
        Items z = seq({1, 2});  // 只使用两个已有序的元素
        Ops op3;  // 独立记录本次冒泡计数
        op3.reset(true, nullptr, Algo::Bubble);  // 重新初始化统计开关
        alg.run(z, cb, op3);  // 运行两项测试
        check(op3.totals().comparisons == 1 && op3.totals().swaps == 0 &&  // 核对仅比较一次，没有交换
                  op3.totals().mainWrites == 0 && op3.totals().loops == 2,  // 无需写入，内外循环各一次
              "T13 连续运行从零开始");  // 确认前面用例的累计值没有带入
    }  // 结束局部作用域

    std::cout << "== A5 归并 ==\n";  // 进入归并过程和取消清理测试
    {  // 缩小局部变量的作用域，离开时自动析构
        struct MergeProbe : IStepSink {  // 专门观察归并第一次写回时的数组
            bool cancel{};  // 控制探针是否模拟中途取消
            bool firstWrite{};  // 记录首个写回帧是否达到预期
            void onStep(const Step& s, const Items& a, const Stats& stats) override {  // 收到排序动作时检查记录和计数
                if (s.action == Action::Write && stats.mainWrites == 1) {  // 只检查第一次写入主数组的帧
                    firstWrite = s.left.index == 0 && a.size() == 2 &&  // 目标应位于两项数组的首格
                                 a[0].key == 2 && a[1].key == 2 && stats.tempWrites == 2;  // 第一格刚改为二，第二格仍为二，临时区已写两次
                    if (cancel) {  // 按测试开关决定是否模拟取消
                        throw Cancelled{};  // 抛出与用户中断相同的信号
                    }  // 结束条件分支
                }  // 结束条件分支
            }  // 结束onStep 函数
        } probe;  // 结束局部探针类型定义并创建实例
        const RunConfig cfg{Algo::Merge};  // 固定本次配置为归并排序
        const Sample sample{1, seq({5, 2})};  // 两个逆序数据可清楚观察临时写入和回写
        Runner runner;  // 创建完整演示运行器
        const auto result = runner.animate(sample, cfg, probe);  // 记录由探针观察的排序结果
        const Stats& stats = result.row.stats;  // 从结果中借用统计数据
        check(probe.firstWrite && result.row.check.ok && result.output[0].key == 2 &&  // 核对中间状态、最终校验和第一项
              result.output[1].key == 5, "T12 首次写回 [2,2]，最终 [2,5]");  // 第二项最终应恢复为五
        check(stats.comparisons == 1 && stats.swaps == 0 && stats.mainWrites == 2 &&  // 比较一次且不直接交换，主数组写两次
              stats.tempWrites == 2 && stats.maxDepth == 2 && stats.calls == 4 &&  // 核对临时区写入、递归深度和总调用数
              stats.loops == 4, "T12 比较1 交换0 主写2 临写2 深度2 调用4 循环4");  // 两次选取加两次回写共四次循环
        check(stats.peakBytes == 2 * sizeof(Item) && !stats.liveBytes && !stats.activeDepth,  // 峰值为两条记录，结束后存活字节和当前深度均归零
              "T27 两项缓冲峰值及释放");  // 标注正常完成时的空间检查

        Algorithms algorithms;  // 准备绕过动画入口直接排序
        Ops op;  // 使用独立操作对象
        Items work = sample.original;  // 复制相同的两项输入
        op.reset(true, nullptr, cfg.algo);  // 保留计数并关闭通知
        algorithms.run(work, cfg, op);  // 直接运行归并算法
        op.swapAt(work, 0, 0, 2);  // 额外执行一次同下标交换
        check(op.totals().swaps == 0 && op.totals().mainWrites == 2 &&  // 交换数应为零，主写入保持两次
              op.totals().tempWrites == 2, "T27 关闭动画后计数一致，自交换不计");  // 临时写入也保持两次

        probe.cancel = true;  // 让探针在首次主写入时主动中断
        const Sample odd{2, seq({3, 1, 3, 2, 1})};  // 奇数长度且跨段存在相同键
        work = odd.original;  // 将工作数组换成新样本副本
        op.reset(true, &probe, cfg.algo);  // 本次启用可中断探针
        bool cancelled = false;  // 预设尚未收到取消信号
        try {  // 准备捕获排序内部的取消异常
            algorithms.run(work, cfg, op);  // 递归中写回会触发探针
        } catch (const Cancelled&) {  // 检测取消是否传回外层
            cancelled = true;  // 记录已经收到异常
        }  // 结束异常处理
        check(cancelled && !op.totals().activeDepth && !op.totals().liveBytes,  // 异常退出时深度和辅助空间统计也应归零
              "T27 递归中途取消释放缓冲并退出递归");  // 标出异常退出的自动清理测试
        check(runner.animate(odd, cfg, probe).cancelled, "T27 Runner 接收取消");  // 验证运行器会把异常转换为取消标记
        probe.cancel = false;  // 关闭取消开关允许重新演示
        const auto replay = runner.animate(odd, cfg, probe);  // 同一份样本正常重播
        check(replay.row.guaranteed && replay.row.check.ok &&  // 要求归并承诺稳定且通过校验
              replay.row.check.observedStable.value_or(false) &&  // 要求实际观察到相同键顺序不变
              replay.row.stats.mainWrites == 12 && replay.row.stats.tempWrites == 12 &&  // 核对两类数组各写入十二次
              replay.row.stats.maxDepth == 4 && !replay.row.stats.activeDepth &&  // 最大深度为四，结束时当前深度归零
              !replay.row.stats.liveBytes, "T27 重播奇数长度样本，跨段同键保序且统计独立");  // 检查重播没有留下辅助空间计数
    }  // 结束局部作用域

    {  // 缩小局部变量的作用域，离开时自动析构
        GenerateOptions g;  // 准备生成参数测试
        g.size = 20;  // 学习模式使用二十条记录
        g.low = 0;  // 指定最小值为零
        g.high = 99;  // 指定最大值为九十九
        for (int mode = 1; mode <= 6; ++mode) {  // 依次覆盖全部六种分布
            g.distribution = mode;  // 切换到当前分布
            const Items a = DataFactory::make(g, false, 1).original;  // 用当前配置生成第一组数据
            const Items b = DataFactory::make(g, false, 2).original;  // 只改变样本编号以验证随机序列可复现
            bool valid = a.size() == 20 && b.size() == 20;  // 先确保两次返回长度都正确
            std::unordered_set<int> keys;  // 收集不同键以检查重复率
            for (int i = 0; i < 20 && valid; ++i) {  // 若长度不对就不再按预期下标访问
                keys.insert(a[i].key);  // 将当前键加入去重集合
                valid = a[i].origin == i && a[i].key == b[i].key && a[i].key >= 0 && a[i].key <= 99;  // 验证原编号、种子复现以及键值上下界
                if (i && mode == 2) valid &= a[i - 1].key <= a[i].key;  // 升序分布要求相邻项非降序
                if (i && mode == 3) valid &= a[i - 1].key >= a[i].key;  // 逆序分布要求相邻项非升序
                if (mode == 6) valid &= a[i].key == 0;  // 全等模式以零作为统一值
            }  // 结束遍历循环
            check(valid && (mode != 5 || keys.size() == 2), "T09 六分布生成、种子复现及原编号");  // 大量重复模式下二十项九成重复应有两种键
        }  // 结束遍历循环
        g.seed = 4294967296LL;  // 构造超过无符号 32 位上界的种子
        check(!DataFactory::validate(g, false).empty(), "T05 拒绝越界种子");  // 非法参数应返回错误信息
        g.seed = 42;  // 还原合法种子
        for (int n : {0, 1, 32, 33, 10000, 10001, 100000, 100001}) {  // 覆盖两种模式的上下边界及紧邻非法值
            g.size = n;  // 逐个替换待测数量
            check(DataFactory::validate(g, false).empty() == (n == 1 || n == 32) &&  // 在本组输入中学习模式只有一和三十二合法
                  DataFactory::validate(g, true).empty() == (n == 10001 || n == 100000),  // 对比模式只有最小和最大合法规模被接受
                  "T07 学习与对比的数量边界");  // 标明数量范围测试
        }  // 结束遍历循环
        g.size = 10001;  // 设置最小合法对比规模
        const auto sample = DataFactory::make(g, true, 3);  // 生成供串行和并行复用的样本
        int runs = 0;  // 从零统计串行回调次数
        const auto batch = Benchmark::run(sample, {Algo::Bubble, Algo::Merge},  // 让冒泡与归并在同一输入上测试
                                          [&runs](int, Algo) { ++runs; });  // 按引用捕获 runs，每开始一项就加一
        check(runs == 14 && batch[0].median && batch[1].median &&  // 两个算法各跑七轮并都获得有效中位数
              batch[0].row.stats.comparisons == 10000 && batch[1].row.check.ok &&  // 全等输入让冒泡一趟结束，同时检查归并结果
              batch[1].row.stats.peakBytes == 10001 * sizeof(Item), "T08 大样本七轮独立运行");  // 归并峰值应为整份辅助数组大小
        check(Benchmark::median5({99, 2, 8, 7, 1}) == 7, "T26 五轮取第三小");  // 用包含大值的五次测量检查中位数
        for (int workers : {2,4,6,8}) {  // 覆盖所有支持的并行线程数
            int finished = 0;  // 保存上次回调报告的进度
            auto parallel = Benchmark::run(sample, {Algo::Bubble, Algo::Merge}, {}, workers,  // 使用与串行相同的候选和样本，传入本轮线程数
                [&](const Benchmark::Status& state) {  // 按引用捕获外部变量以核对进度快照
                    check(state.finished >= finished && state.finished <= 14 &&  // 完成数不能倒退或超过总任务数
                          state.active.size() == static_cast<std::size_t>(workers), "parallel progress");  // 活动槽数应与线程数相同
                    finished = state.finished;  // 保存快照中的完成数供下次比较
                });  // 结束本次调用及其参数列表
            check(finished == 14, "all parallel tasks finished");  // 全部十四项必须已处理
            for (std::size_t i=0; i<batch.size(); ++i) {  // 按算法逐个对照串行结果
                const auto& m = parallel[i];  // 取得当前位置的并行测量
                check(m.error.empty() && m.row.check.ok && m.row.requested == batch[i].row.requested &&  // 检查无错误、校验通过、算法顺序相同
                      m.median == Benchmark::median5(m.nanos) &&  // 从并行任务自己的五次时间重新计算中位数
                      m.row.stats.comparisons == batch[i].row.stats.comparisons &&  // 比较两种执行方式的逻辑比较次数
                      m.row.stats.moves() == batch[i].row.stats.moves(), "parallel result parity");  // 移动次数也要相同，实际耗时允许不同
            }  // 结束遍历循环
        }  // 结束遍历循环
        std::vector<Measurement> rows(5, batch[0]);  // 复制五份有效成绩以单独测试排名
        rows[0].median = 20;  // 设一项较慢的用时
        rows[1].median = rows[2].median = 10;  // 制造两个耗时相同的第一名
        rows[3].error = L"计时第 4 轮失败";  // 模拟某个算法计时失败
        rows[4].median.reset();  // 清空最后一项中位数以模拟缺测
        auto ranks = Benchmark::rank(rows, '1');  // 按运行时间生成名次
        check(ranks[0].place == 1 && ranks[1].place == 1 && ranks[2].place == 3 &&  // 并列第一之后应跳到第三
              !ranks[3].place && !ranks[4].place, "T14 同值并列，失败和缺测不排名");  // 失败项和缺测项都不给名次
        for (char metric : std::string("12345678W")) {  // 切换所有可用的排名代号
            const auto table = Benchmark::rank(batch, metric);  // 直接使用现有成绩重排
            check(table.front().place == 1 && runs == 14 &&  // 榜首应有效且原测试回调次数不变
                  table.back().place != 0, "T26 切榜不重跑，非递归深度按零排名");  // 零深度是有效值，不应当作缺测
        }  // 结束遍历循环
    }  // 结束局部作用域

    {  // 缩小局部变量的作用域，离开时自动析构
        Sample demo;  // 创建与实际演示相同的输入
        demo.original = seq({59,14,74,81,88,89,90,38,88,63,75,76,65,27,46});  // 复现界面中固定的十五条记录
        Probe probe(false);  // 只记录动作，不写日志
        auto stats = Runner{}.animate(demo,{Algo::Insertion},probe).row.stats;  // 运行直接插入并取统计行
        check(stats.comparisons == 69 && stats.swaps == 0 && stats.moves() == 65,  // 核对固定样本对应的比较、交换和移动数
              "直接插入演示：69 次比较、0 次交换、65 次移动");  // 记录演示计数的预期值
    }  // 结束局部作用域
    for (int id=1; id<=11; ++id) {  // 依次覆盖十一个算法编号
        const auto algo = static_cast<Algo>(id);  // 把循环编号转成强类型枚举
        bool valid = true;  // 累计该算法所有边界样本是否通过
        for (int size : {0,1,2,8,15,63,64,65,127,257,1001}) {  // 覆盖空数组、小数组及最小段长边界等规模
            for (int dist=1; dist<=6; ++dist) {  // 对每个长度遍历六种分布
                Sample sample;  // 默认样本用于零长度情况
                if (size<=32 && size>0)  // 小规模且非空时使用学习数据生成器
                    sample=DataFactory::make({size,dist,-20,20,42},false,1);  // 固定值域和种子便于复现
                else if (size) {  // 较大规模走对比数据生成器
                    sample=DataFactory::make({10001,dist,-500,500,42},true,1);  // 先生成达到对比模式最低要求的样本
                    sample.original.resize(size);  // 截取当前测试所需的前缀长度
                }  // 结束样本生成分支
                Probe probe(false);  // 为每次演示创建独立探针
                auto result=Runner{}.animate(sample,{algo},probe);  // 用同一入口运行当前算法与当前输入
                const auto& stats=result.row.stats;  // 保存统计结果的只读引用
                valid &= result.row.check.ok && !stats.activeDepth && !stats.liveBytes &&  // 要求校验成功且递归和空间登记已清零
                    (size<2 || (stats.calls && stats.comparisons && stats.loops && probe.steps()>2));  // 非平凡输入还应发生调用、比较、循环和实际帧通知
            }  // 结束遍历循环
        }  // 结束遍历循环
        std::cout << "algorithm " << id << " ";  // 打印正在汇报的算法编号
        check(valid,"六种分布、空数组、短数组与归并边界，排序结果及计数校验");  // 汇总该算法各分布和边界规模的检查
    }  // 结束遍历循环
    for (int dist=1; dist<=6; ++dist) {  // 再次遍历六种分布以做大规模测试
        auto sample=DataFactory::make({100000,dist,-9999,9999,173},true,1);  // 生成十万条数据，使用固定种子
        for (Algo algo : {Algo::Tim,Algo::Intro,Algo::Hybrid,Algo::Quick,Algo::Heap,Algo::Shell}) {  // 选择六种算法执行大输入检查
            Ops op;  // 为当前算法创建独立操作对象
            op.reset(true,nullptr,algo);  // 开启详细计数，关闭动画显示
            auto data=sample.original;  // 复制输入，避免前一个算法影响后一个
            Algorithms{}.run(data,{algo},op);  // 在工作副本上运行当前算法
            check(Verifier{}.verify(sample.original,data,Catalog::guaranteed(algo)).ok,  // 按照目录中的稳定承诺验证结果
                  "十万项排序与稳定性校验");  // 记录大规模排序校验名称
        }  // 结束遍历循环
    }  // 结束遍历循环
    std::cout << "== Catalog 目录 ==\n";  // 进入算法目录和源码关联测试
    {  // 缩小局部变量的作用域，离开时自动析构
        bool allNamed = true;  // 初始假设目录项都有名称
        for (int i = 1; i <= 11; ++i) {  // 遍历所有算法编号
            const Info& in = Catalog::info(static_cast<Algo>(i));  // 读取编号对应的目录条目
            if (in.title == nullptr || in.title[0] == 0) {  // 检查名称指针是否为空或首字符是否为结束符
                allNamed = false;  // 发现缺名则保留失败状态
            }  // 结束条件分支
        }  // 结束遍历循环
        Sample demo;  // 准备能触发不同辅助函数的演示样本
        for (int i = 0; i < 65; ++i) {  // 构造六十五项以跨过短段边界
            demo.original.push_back({(i * 17) % 31, i});  // 用取模制造重复值并保留连续原编号
        }  // 结束遍历循环
        for (int i = 1; i <= 11; ++i) {  // 逐个验证每种算法的源码定位
            SourceProbe probe;  // 用专门探针检查每个动作行号
            Runner runner;  // 创建负责发出动画通知的运行器
            RunResult result = runner.animate(demo, {static_cast<Algo>(i)}, probe);  // 用当前算法执行同一份演示数据
            check(result.row.check.ok && probe.actions > 0 && probe.valid,  // 排序通过、存在真实动作且行号均可定位才算成功
                  "动画的每个操作都能定位到源码面板");  // 标记源码与动作行号一致性测试
        }  // 结束遍历循环
        check(allNamed, "Catalog: 十一个编号都有名称");  // 汇报目录是否存在缺名
        for (Algo algo : {Algo::Bubble, Algo::Insertion, Algo::Selection, Algo::Merge}) {  // 选择四个算法核对源码展示布局
            const auto& source = Catalog::source(algo);  // 获取该算法的真实源码行
            check(!source.empty() && source.front().text.find(L"void Algorithms::") == 0,  // 检查列表非空且从函数定义开始
                  "Catalog: 载入真实算法源码");  // 标记真实源码加载测试
            Step done;  // 构造用于渲染的结束帧
            done.active = algo;  // 切换到当前被测算法
            done.action = Action::Done;  // 模拟已经完成排序
            const Items items = seq({1,2,3,4,5,6,7,8,9,10,11,12,13,14,15});  // 建立十五项有序结果供绘制
            Playback preview;  // 准备模拟的播放状态
            for (const auto& item : items) preview.levels.push_back(item.key);  // 将有序且互异的键作为柱高等级
            const auto frame = Console::formatFrame(done, items, Stats{}, preview, {158,44}, false);  // 在指定的大窗口下输出无颜色帧
            bool complete = true;  // 初始假设每行源码都能完整显示
            for (const auto& line : source) {  // 逐行核对期望显示的源码
                complete &= frame.find(std::to_wstring(line.number) + L"  " + line.text) != std::wstring::npos;  // 同时匹配真实行号、间隔和源码文本
            }  // 结束遍历循环
            check(complete && std::count(frame.begin(), frame.end(), L'│') == 15 &&  // 源码必须完整，且每个记录对应一条基线
                  std::count(frame.begin(), frame.end(), L'\n') == 44,  // 核对输出恰好占四十四行
                  "大窗口完整展示函数和 15 根柱子，底部控件不溢出");  // 标出窗口高度和源码布局检查
        }  // 结束遍历循环
        check(Catalog::guaranteed(Algo::Bubble), "Catalog: 冒泡承诺稳定");  // 确认目录正确登记冒泡的稳定性
    }  // 结束局部作用域

    std::cout << "failures=" << failures_ << '\n';  // 输出失败断言总数
    if (failures_ == 0) return 0;
    return 1;
}  // 结束TestSuite::runAll 函数
