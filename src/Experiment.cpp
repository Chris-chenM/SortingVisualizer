#include "App.h"  // 引入主控类与菜单类
#include "Catalog.h"  // 引入算法目录和源码行信息
#include <algorithm>  // 引入查找、比较和范围处理等标准算法
#include <iomanip>  // 引入流输出格式控制
#include <sstream>  // 引入在内存中读写字符串的流

void App::generate() {  // 设置批量测试的样本参数和执行模式
    GenerateOptions g;  // 用结构体默认值初始化配置
    g.size = 10001;  // 切换到对比模式允许的最小规模
    bool parallel = false;  // 进入页面时默认串行
    int workers = 4;  // 启用并行后默认四个工作线程
    constexpr int counts[] = {2,4,6,8};  // 可选工作线程数
    constexpr int sizes[] = {10001,20000,50000,100000};  // 可选数据条数
    constexpr int bounds[] = {99,999,9999};  // 上下界按钮共用的绝对值
    constexpr int seeds[] = {42,123,2026,31415};  // 预设随机种子便于复现
    constexpr int rates[] = {50,75,90,95,99};  // 预设的目标重复率
    constexpr const wchar_t* names[] = {L"随机",L"有序",L"逆序",L"近乎有序",L"大量重复",L"全等"};  // 分布名称与一到六的编号对应
    for (;;) {  // 每次点击后用最新配置重建页面
        Menu menu(io,L"多算法对比    生成数据");  // 创建测试数据配置菜单
        menu.label(L"数据分布");  // 写入分布分组标题
        menu.next();  // 换行放置选项
        for (int i=0; i<6; ++i) menu.button(10+i,names[i],g.distribution==i+1);  // 编号 10 至 15 表示分布，标记当前选项
        menu.next(2);  // 空一行再显示下一组
        menu.label(L"数量      ");  // 标出样本规模设置区
        for (int i=0; i<4; ++i) menu.button(20+i,std::to_wstring(sizes[i]),g.size==sizes[i]);  // 编号 20 至 23 选择数据量
        menu.next(2);  // 换到下界设置行
        menu.label(L"下界      ");  // 显示下界标签
        for (int i=0; i<3; ++i) menu.button(30+i,std::to_wstring(-bounds[i]),g.low==-bounds[i]);  // 把预设绝对值取负作为下界
        menu.button(33,L"0",g.low==0);  // 单独支持零作为下界
        menu.next(2);  // 换到上界设置行
        menu.label(L"上界      ");  // 显示上界标签
        for (int i=0; i<3; ++i) menu.button(40+i,std::to_wstring(bounds[i]),g.high==bounds[i]);  // 编号 40 至 42 选择最大值
        menu.next(2);  // 换到种子设置行
        menu.label(L"随机种子  ");  // 标明接下来选择随机种子
        for (int i=0; i<4; ++i) menu.button(50+i,std::to_wstring(seeds[i]),g.seed==seeds[i]);  // 用当前种子决定哪个按钮亮起
        if (g.distribution == 5) {  // 只有大量重复模式需要选重复率
            menu.next(2);  // 为重复率创建一行
            menu.label(L"目标重复率 ");  // 显示重复率标签
            for (int i=0; i<5; ++i) menu.button(60+i,std::to_wstring(rates[i])+L"%",g.percent==rates[i]);  // 给每个候选百分比创建按钮
            if ((g.size*(100-g.percent)+50)/100 > g.high-g.low+1) {  // 所需不同键数超过可用值域时提示
                menu.next();  // 另起一行显示说明
                menu.label(L"键值范围有限，将使用全部可用键值，实际重复率会更高。");  // 解释实际重复率可能高于设置值的原因
            }  // 结束条件分支
        }  // 结束条件分支
        menu.next(2);  // 把模式选择与数据选项隔开
        menu.label(L"执行模式  ");  // 标出执行方式
        menu.button(70,L"标准",!parallel);  // 并行关闭时标记标准模式
        menu.button(71,L"并行",parallel);  // 并行开启时标记并行模式
        if (parallel) {  // 仅在并行模式下显示线程数
            menu.label(L"  线程数 ");  // 添加线程数选项标题
            for (int j=0; j<4; ++j)  // 遍历四种线程数
                menu.button(80+j,std::to_wstring(counts[j]),workers==counts[j]);  // 编号 80 至 83 分别对应四个选项
        }  // 结束条件分支
        menu.next(2);  // 移至页面底部操作区
        menu.button(1,L"选择算法");  // 确认配置后进入算法多选页
        menu.button(0,L"返回首页");  // 提供取消入口
        int id=menu.wait();  // 获取点击结果
        if (!id) return;  // 编号零直接回到主菜单
        if (id < 0) continue;  // 窗口变化时重新计算布局
        if (id == 1) {  // 用户已完成参数配置
            if (parallel) compare(g, workers);
            else compare(g, 1);
            return;  // 提前结束本次函数调用
        }  // 结束条件分支
        // 按钮编号的十位代表设置项，个位代表选项下标。比如 21 表示数量的第二项。
        int i=id%10;  // 个位表示组内下标，例如 21 取 sizes 的第二项
        switch (id/10) {  // 十位标识选项类别
        case 1: g.distribution=i+1; break;  // 分布编号比数组下标大一
        case 2: g.size=sizes[i]; break;  // 保存用户选择的记录数
        case 3:
            if (i == 3) g.low = 0;
            else g.low = -bounds[i];
            break;
        case 4: g.high=bounds[i]; break;  // 更新关键字上界
        case 5: g.seed=seeds[i]; break;  // 保存随机种子便于复测
        case 6: g.percent=rates[i]; break;  // 保存大量重复模式的目标值
        case 7: parallel = i==1; break;  // 仅编号 71 表示并行
        case 8: workers = counts[i]; break;  // 按选项下标取实际线程数
        }  // 结束分支选择
    }  // 结束遍历循环
}  // 结束App::generate 函数

static std::wstring progressText(const Benchmark::Status& status, int total) {  // 把监视回调收到的状态拼成进度页面
    int workers = static_cast<int>(status.active.size());  // 活动槽数量对应工作线程数
    std::wstring screen = L"标准模式";  // 默认显示串行模式
    if (workers > 1) screen = L"并行模式 · " + std::to_wstring(workers) + L" 线程";  // 多线程时补充并行数量
    screen += L"    已完成 " + std::to_wstring(status.finished) + L" / " + std::to_wstring(total) + L"\r\n";  // 显示已处理数和总任务数

    for (int i = 0; i < workers; ++i) {  // 每个线程占一行
        screen += L"\r\n线程 " + std::to_wstring(i + 1) + L"    ";  // 界面编号从一开始
        if (!status.active[i]) {  // 空 optional 代表这个线程没有正在运行的任务
            screen += L"空闲";  // 显示空闲状态
            continue;  // 跳过后续语句，进入下一轮循环
        }  // 结束条件分支
        const Benchmark::Task& task = *status.active[i];  // 确认非空后解引用取得轮次和算法
        if (task.round == 0) screen += L"预热      ";  // 第零轮显示预热
        else if (task.round == 6) screen += L"统计      ";  // 第六轮显示操作统计
        else screen += L"计时 " + std::to_wstring(task.round) + L"/5  ";  // 中间五轮显示当前计时序号
        screen += Catalog::info(task.algo).title;  // 根据算法编号追加中文名称
    }  // 结束遍历循环
    return screen;  // 把整屏内容交给刷新回调
}  // 结束progressText 函数

void App::compare(const GenerateOptions& options, int workers) {  // 从算法选择进入性能测量
    std::vector<Algo> selected = chooseAlgorithms(true, {});  // 开启多选模式，初始没有选择
    if (selected.empty()) return;  // 取消选择时不生成样本

    Sample sample = DataFactory::make(options, true, 1);  // 所有参赛算法共享同一份原始输入
    int total = static_cast<int>(selected.size()) * 7;  // 每种算法执行一轮预热、五轮计时和一轮统计
    std::wstring previous;  // 缓存上一次显示的文本
    // 每次收到进度通知时，只有文字发生变化才刷新。
    auto show = [&](const Benchmark::Status& status) {  // 按引用捕获外部变量，定义状态更新回调
        std::wstring screen = progressText(status, total);  // 根据当前状态生成整页内容
        if (screen != previous) io.present(screen);  // 只有内容变化时才输出，减少闪烁
        previous = screen;  // 保存本次文本供下次比较
    };  // 结束 show 回调定义，稍后传入性能测试入口
    auto results = Benchmark::run(sample, selected, {}, workers, show);  // 省略单项进度回调，传入整体状态回调 show
    ranking(results, workers);  // 全部测量完成后显示排名
}  // 结束App::compare 函数

static void field(Menu& menu, const std::wstring& text, int width) {  // 在菜单中生成定宽表格单元
    int spaces = std::max(0, width - Console::textWidth(text));  // 按屏幕列宽补空格，剩余宽度最低为零
    menu.label(text + std::wstring(spaces, L' '));  // 输出左对齐文字
}  // 结束field 函数

// 统一用毫秒展示，测试结果内部以纳秒保存。
static void drawValues(Menu& menu, const Measurement& m, bool compact, const int widths[]) {  // 填充一个算法的九项指标
    const Stats& stats = m.row.stats;  // 引用计数轮保存的统计
    std::wostringstream ms;  // 用流控制时间显示精度
    ms << std::fixed << std::setprecision(6) << *m.median / 1e6;  // 纳秒除以一百万换成毫秒，保留六位小数
    std::wstring stability;
    if (m.row.guaranteed) stability = L"稳定";
    else stability = L"不保证";
    std::wstring values[] = {ms.str(),std::to_wstring(stats.comparisons),std::to_wstring(stats.swaps),std::to_wstring(stats.moves()),  // 前四项是耗时、比较、交换和移动
        std::to_wstring(stats.peakBytes), stability,
        std::to_wstring(stats.calls),std::to_wstring(stats.loops),std::to_wstring(stats.maxDepth)};  // 最后列出函数调用、循环和最大递归深度
    for (int j=0; j<9; ++j) {  // 按表头次序填入九个数值
        if (compact && j==4) { menu.next(); menu.label(L"                 "); }  // 窄窗口从第五列起换行并跳过排名和名称列
        field(menu, L" "+values[j],widths[j]);  // 按当前列宽输出指标
    }  // 结束遍历循环
}  // 结束drawValues 函数

void App::ranking(const std::vector<Measurement>& results, int workers) {  // 展示排名并允许点击表头切换比较指标
    constexpr const wchar_t* titles[] = {L"运行时间(ms)",L"比较次数",L"交换次数",L"移动次数",L"内存峰值(B)",  // 定义前五列的标题及单位
        L"稳定性",L"函数调用次数",L"循环次数",L"嵌套深度"};  // 补齐后四列标题
    constexpr int widths[] = {14,11,11,11,12,8,14,11,10};  // 普通布局下的各列宽度
    constexpr int small[] = {15,12,12,12,13,8,14,12,10};  // 窄窗口换行后的列宽
    // W 对应移动次数，其余编号与 Benchmark::value 中的分支一致。
    constexpr char metrics[] = "123W45678";  // 表头位置到指标代号的对应表，W 表示移动次数
    int metric=1;  // 初始按第一列运行时间排序
    for (;;) {  // 切换指标或改变尺寸后重新排版
        const bool compact = io.measure().cols < 120;  // 宽度不足 120 列时改用紧凑布局
        int minWidth = 119;
        const int* columnWidths = widths;
        if (compact) {
            minWidth = 74;
            columnWidths = small;
        }
        Menu menu(io, L"", minWidth);
        menu.label(L"排名 算法        ");  // 先写固定的排名和算法名表头
        for (int j=0; j<9; ++j) {  // 为每个可排序指标创建表头按钮
            if (compact && j==4) { menu.next(); menu.label(L"                 "); }  // 紧凑布局第二行与下方数值对齐
            menu.button(j + 1, titles[j], metric == j + 1, columnWidths[j]);
        }  // 结束遍历循环
        if (!compact) menu.next();  // 宽屏在表头和结果之间多留一行
        for (auto rank : Benchmark::rank(results,metrics[metric-1])) {  // 按选中代号对已有数据排名，不重新计时
            menu.next();  // 每项成绩另起一行
            const auto& m=results[rank.index];  // 通过排名条目中的索引取回原始结果
            if (rank.place) field(menu, std::to_wstring(rank.place), 5);
            else field(menu, L"-", 5);
            field(menu, Catalog::info(m.row.requested).title,12);  // 按目录名称填充算法列
            if (!rank.place) {  // 没有有效成绩时单独显示错误
                menu.label(m.error);  // 输出测量失败原因
                continue;  // 跳过后续语句，进入下一轮循环
            }  // 结束条件分支
            drawValues(menu, m, compact, columnWidths);
        }  // 结束遍历循环
        menu.next();  // 表格下方另起操作栏
        menu.button(0,L"返回首页");  // 提供退出排名页的按钮
        if (workers == 1) menu.label(L"  标准模式 · 单线程");
        else menu.label(L"  并行模式 · " + std::to_wstring(workers) + L" 线程");
        int id=menu.wait(Menu::Align::Top);  // 指定置顶展示，等待表头或返回按钮点击
        if (!id) return;  // 编号零结束排名页
        if (id>0) metric=id;  // 只用正编号更新指标，负编号保留原选择并重画
    }  // 结束遍历循环
}  // 结束App::ranking 函数
