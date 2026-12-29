#include "App.h"  
#include "Player.h" 
#include "Catalog.h"  
#include <algorithm> 
#include <iterator>  

static constexpr Algo algorithms[] = { 
    Algo::Insertion, Algo::Binary, Algo::Shell, Algo::Bubble,  
    Algo::Selection, Algo::Quick, Algo::Heap, Algo::Merge, 
    Algo::Hybrid, Algo::Intro, Algo::Tim  
}; 
static constexpr int algorithmCount = std::size(algorithms); 
static constexpr int selectAll = algorithmCount + 1;  // 全选按钮
static constexpr int start = algorithmCount + 2;  // 开始按钮

// 主菜单循环
int App::run() { 
    Console::PlaybackInput mouse;  // 创建局部对象开启鼠标输入，退出 run 时自动恢复控制台设置
    while (true) {  
        Menu menu(io,L"SORTVISUALIZER    排序算法演示",40);  // 绑定控制台并指定标题，内容至少占 40 列
        menu.next();  
        menu.button(1,L"排序可视化演示");  
        menu.next(2); 
        menu.button(2,L"多算法对比");  
        menu.next(2); 
        menu.button(0,L"退出"); 
        switch (menu.wait()) {  
        case 0: return 0;  
        case 1: chooseDemo(); break;  // 进入演示页，返回后结束本次分支
        case 2: generate(); break;  // 进入对比配置页，返回后重画首页
        } 
    }  
} 

// 用指定算法播放样本
void App::play(Algo algo) {  
    Sample demo;  
    const int data[] = {59, 14, 74, 81, 88, 89, 90, 38, 88, 63, 75, 76, 65, 27, 46};  // 每次演示使用同一组数据，两个 88 可观察稳定性
    for (int key : data) {  // 依次读取数组中的关键字
        demo.original.push_back({key,static_cast<int>(demo.original.size())});  // 插入前的长度就是新元素的原始下标
    } 
    Player player(io);  // 让播放器共用主控的控制台
    player.begin(demo.original);  // 按原始数据设置柱高等级和暂停状态
    Runner runner;  // 创建负责组织本次排序的运行器
    auto result = runner.animate(demo, {algo}, player);  // 用 algo 初始化配置，把 player 作为动作接收者传入
    if (!result.cancelled && !result.row.check.ok) {  // 主动取消不算校验失败
        Menu error(io,L"排序校验失败"); 
        error.button(0,L"返回算法选择");  
        error.wait();  
    }  
}  

void App::chooseDemo() {  // 管理连续多次演示
    while (true) {  // 允许播放后重新选择
        auto selected = chooseAlgorithms(false, {});  // 每次进入单选菜单时都没有预选算法
        if (selected.empty()) return;  // 空列表表示返回首页
        play(selected.front());  // 单选结果的第一项就是要播放的算法
    }  // 结束循环
}  // 结束App::chooseDemo 函数

// 画算法按钮
static void drawAlgorithmButtons(Menu& menu, const std::vector<Algo>& selected) {  
    menu.label(L"基本排序");  
    for (int i = 0; i < algorithmCount; ++i) {  
        if (i == 8) {  
            menu.next(2); 
            menu.label(L"复合排序");  
        }  
        if (i % 2 == 0) menu.next(2);  // 偶数下标开始新的一排，每排两个按钮
        Algo algo = algorithms[i];  
        std::wstring title = Catalog::info(algo).title;  
        title.append(12 - Console::textWidth(title), L' ');  // 按屏幕列数补齐标题，保证按钮对齐
        bool checked = std::find(selected.begin(), selected.end(), algo) != selected.end();  // 查找成功表示该算法已选中
        menu.button(i + 1, title, checked); 
    } 
} 

// 演示只能单选，对比可以多选
std::vector<Algo> App::chooseAlgorithms(bool comparison, std::vector<Algo> selected) {  
    while (true) {  // 每次修改选项后重新绘制
        std::wstring title;
        if (comparison) title = L"多算法对比    至少选择两种算法";
        else title = L"排序可视化演示    选择一种算法";
        Menu menu(io, title);
        drawAlgorithmButtons(menu, selected);  // 把已选状态传给按钮绘制函数
        menu.next(2);  
        if (comparison) {  // 多选模式提供批量操作
            if (selected.size() == algorithmCount) menu.button(selectAll, L"清空");
            else menu.button(selectAll, L"全选");
            if (selected.size() >= 2) menu.button(start, L"开始对比");  // 至少选两个算法才允许对比
        } else if (!selected.empty()) {  // 单选模式已有选择时允许开始
            menu.button(start, L"开始演示"); 
        }  
        menu.button(0, L"返回首页");  

        int id = menu.wait();  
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
            continue; 
        }  

        Algo algo = algorithms[id - 1];  // 按钮编号减一还原数组下标
        if (!comparison) {  // 演示模式只允许一个算法
            selected = {algo}; 
        } else {  
            auto position = std::find(selected.begin(), selected.end(), algo);  // 多选时先查找是否已选
            if (position == selected.end()) selected.push_back(algo);  // 未选中就追加
            else selected.erase(position);  // 再次点击已选项则取消选择
        } 
    }  
}  
