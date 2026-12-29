#include "App.h"  // 引入主控类与菜单类
#include "Player.h"  // 引入动画播放器
#include "Catalog.h"  // 引入算法目录和源码行信息
#include <algorithm>  // 引入查找、比较和范围处理等标准算法
#include <iterator>  // 引入迭代器和容器范围工具

// 菜单展示顺序与 Algo 的枚举编号不同，按钮编号从 1 开始。
static constexpr Algo algorithms[] = {  // 按按钮显示顺序保存算法编号，编译时确定
    Algo::Insertion, Algo::Binary, Algo::Shell, Algo::Bubble,  // 前四项为插入、折半插入、希尔和冒泡
    Algo::Selection, Algo::Quick, Algo::Heap, Algo::Merge,  // 接着是选择、快排、堆排和归并
    Algo::Hybrid, Algo::Intro, Algo::Tim  // 最后三项单独归入复合排序区
};  // 结束初始化列表
static constexpr int algorithmCount = std::size(algorithms);  // 从数组自动计算算法总数
static constexpr int selectAll = algorithmCount + 1;  // 把算法按钮之后的编号留给全选
static constexpr int start = algorithmCount + 2;  // 再留一个编号给开始按钮

int App::run() {  // 应用入口，负责主菜单循环
    Console::PlaybackInput mouse;  // 创建局部对象开启鼠标输入，退出 run 时自动恢复控制台设置
    while (true) {  // 从子页面返回后重新创建首页
        Menu menu(io,L"SORTVISUALIZER    排序算法演示",40);  // 绑定控制台并指定标题，内容至少占 40 列
        menu.next();  // 向下移一行
        menu.button(1,L"排序可视化演示");  // 登记演示入口，点击后返回 1
        menu.next(2);  // 下移两行，中间留一行空白
        menu.button(2,L"多算法对比");  // 登记性能对比入口，编号为 2
        menu.next(2);  // 在退出按钮上方留空行
        menu.button(0,L"退出");  // 编号 0 表示退出
        switch (menu.wait()) {  // 显示菜单，根据返回的按钮编号分派操作
        case 0: return 0;  // 正常结束 run，局部对象随之析构
        case 1: chooseDemo(); break;  // 进入演示页，返回后结束本次分支
        case 2: generate(); break;  // 进入对比配置页，返回后重画首页
        }  // 结束分支选择
    }  // 结束循环
}  // 结束App::run 函数

void App::play(Algo algo) {  // 用指定算法播放固定样本
    Sample demo;  // 准备存放原始记录的样本
    const int data[] = {59, 14, 74, 81, 88, 89, 90, 38, 88, 63, 75, 76, 65, 27, 46};  // 每次演示使用同一组数据，两个 88 可观察稳定性
    for (int key : data) {  // 依次读取数组中的关键字
        demo.original.push_back({key,static_cast<int>(demo.original.size())});  // 插入前的长度就是新元素的原始下标
    }  // 结束遍历循环
    Player player(io);  // 让播放器共用主控的控制台
    player.begin(demo.original);  // 按原始数据设置柱高等级和暂停状态
    Runner runner;  // 创建负责组织本次排序的运行器
    auto result = runner.animate(demo, {algo}, player);  // 用 algo 初始化配置，把 player 作为动作接收者传入
    if (!result.cancelled && !result.row.check.ok) {  // 主动取消不算校验失败
        Menu error(io,L"排序校验失败");  // 建立校验错误提示页
        error.button(0,L"返回算法选择");  // 提供返回按钮
        error.wait();  // 等用户确认后退出提示页
    }  // 结束条件分支
}  // 结束App::play 函数

void App::chooseDemo() {  // 管理连续多次演示
    while (true) {  // 允许播放后重新选择
        auto selected = chooseAlgorithms(false, {});  // 每次进入单选菜单时都没有预选算法
        if (selected.empty()) return;  // 空列表表示返回首页
        play(selected.front());  // 单选结果的第一项就是要播放的算法
    }  // 结束循环
}  // 结束App::chooseDemo 函数

static void drawAlgorithmButtons(Menu& menu, const std::vector<Algo>& selected) {  // 在指定菜单上排出所有算法按钮
    menu.label(L"基本排序");  // 先绘制基础算法分组标题
    for (int i = 0; i < algorithmCount; ++i) {  // 按展示数组的顺序生成按钮
        if (i == 8) {  // 前八个按钮已画完，切换分组
            menu.next(2);  // 与前一组隔开一行
            menu.label(L"复合排序");  // 添加第二组标题
        }  // 结束条件分支
        if (i % 2 == 0) menu.next(2);  // 偶数下标开始新的一排，每排两个按钮
        Algo algo = algorithms[i];  // 从展示位置取得真正的枚举值
        std::wstring title = Catalog::info(algo).title;  // 查目录取得中文名称
        title.append(12 - Console::textWidth(title), L' ');  // 按屏幕列数补齐标题，保证按钮对齐
        bool checked = std::find(selected.begin(), selected.end(), algo) != selected.end();  // 查找成功表示该算法已选中
        menu.button(i + 1, title, checked);  // 把从零开始的下标转成从一开始的按钮编号
    }  // 结束遍历循环
}  // 结束drawAlgorithmButtons 函数

// 演示只能单选，对比可以多选。确认时按菜单顺序返回所选算法。
std::vector<Algo> App::chooseAlgorithms(bool comparison, std::vector<Algo> selected) {  // 按值接收选择列表，允许在本页修改
    while (true) {  // 每次修改选项后重新绘制
        Menu menu(io, comparison ? L"多算法对比    至少选择两种算法" : L"排序可视化演示    选择一种算法");  // 根据单选或多选模式切换提示文字
        drawAlgorithmButtons(menu, selected);  // 把已选状态传给按钮绘制函数
        menu.next(2);  // 换到操作按钮所在行
        if (comparison) {  // 多选模式提供批量操作
            menu.button(selectAll, selected.size() == algorithmCount ? L"清空" : L"全选");  // 全部选中时把全选按钮改为清空
            if (selected.size() >= 2) menu.button(start, L"开始对比");  // 至少选两个算法才允许对比
        } else if (!selected.empty()) {  // 单选模式已有选择时允许开始
            menu.button(start, L"开始演示");  // 显示演示入口
        }  // 结束备选分支
        menu.button(0, L"返回首页");  // 两种模式都可以返回首页

        int id = menu.wait();  // 等待点击，取得按钮编号
        if (id < 0) continue; // 窗口改变，重新绘制
        if (id == 0) return {};  // 空列表通知调用方取消选择
        if (id == start) {
            std::vector<Algo> ordered;
            for (Algo algo : algorithms) {
                if (std::find(selected.begin(), selected.end(), algo) != selected.end())
                    ordered.push_back(algo);
            }
            return ordered;
        }
        if (id == selectAll) {  // 处理全选或清空
            if (selected.size() == algorithmCount) selected.clear();  // 若已全选就删除所有选择
            else selected.assign(std::begin(algorithms), std::end(algorithms));  // 否则复制整个算法列表
            continue;  // 跳过后续语句，进入下一轮循环
        }  // 结束条件分支

        Algo algo = algorithms[id - 1];  // 按钮编号减一还原数组下标
        if (!comparison) {  // 演示模式只允许一个算法
            selected = {algo};  // 用新选择替换旧选择
        } else {  // 上面的条件不成立时走这里
            auto position = std::find(selected.begin(), selected.end(), algo);  // 多选时先查找是否已选
            if (position == selected.end()) selected.push_back(algo);  // 未选中就追加
            else selected.erase(position);  // 再次点击已选项则取消选择
        }  // 结束备选分支
    }  // 结束循环
}  // 结束App::chooseAlgorithms 函数
