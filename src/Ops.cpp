#include "Ops.h"  // 引入排序操作与作用域统计工具
#include <utility>  // 引入交换和移动等工具

// 重置
void Ops::reset(bool detailed, IStepSink* receiver, Algo requested) {  // 开始新一轮排序前重置状态
    stats_ = Stats{};    // 清零
    count_ = detailed;   // 是否开启统计
    sink_ = receiver;    // 是否需要动画
    active_ = requested; // 算法名
    lo_ = -1;            // 负一表示左边界尚未指定
    hi_ = -1;  // 负一表示右边界暂未设置
}  // 结束Ops::reset 函数

void Ops::loop() {  // 在算法循环体中手动调用
    if (count_) {  // 仅详细统计模式累计次数
        ++stats_.loops; // 不计数时连加法都不做
    }  // 结束条件分支
}  // 结束Ops::loop 函数

int Ops::cmp(const Items& a, Ref x, Ref y, int line) {  // 接收两个操作数描述，比较其中的关键字
    // 直接比较，避免两个极端整数相减时溢出。
    int order = 0;  // 默认相等，比较相同记录时返回零
    if (x.value.key < y.value.key) order = -1;  // 左值较小返回负号
    if (x.value.key > y.value.key) order = 1;  // 左值较大返回正号
    if (count_) {  // 按逻辑比较次数计数
        ++stats_.comparisons; // 相等也算一次比较
    }  // 结束条件分支
    notify(a, Action::Compare, line, x, y); // 先计数、后通知，累计值已含本次
    return order;  // 把大小关系交回排序分支
}  // 结束Ops::cmp 函数

void Ops::swapAt(Items& a, int i, int j, int line) {  // 交换记录并产生交换帧
    if (i == j) {  // 同一位置无需交换
        return; // 自交换：不记交换、不记写入、不发通知
    }  // 结束条件分支

    std::swap(a[i], a[j]); // key 和 origin 必须一起移动

    if (count_) {  // 只在统计开启时登记交换和写入
        ++stats_.swaps;         // 一次交换
        stats_.mainWrites += 2; // 两次赋值 = 两次主写入
    }  // 结束条件分支

    // 两处都写完再通知，播放器只画一帧“交换后”
    notify(a, Action::Swap, line, Ref::at(a, i), Ref::at(a, j));  // 用交换后的记录生成动作通知
}  // 结束Ops::swapAt 函数

void Ops::put(Items& a, Items& target, Area area, int i, Item value, int line) {  // 统一处理主数组或临时缓冲区的一次写入
    target[i] = value;  // 把整条记录放入目标下标
    Action action;
    if (area == Area::Temp) action = Action::Temp;
    else action = Action::Write;

    if (count_) {  // 决定是否维护写入计数
        if (area == Area::Main) {  // 这次写入落在原工作数组
            ++stats_.mainWrites; // 写主数组
        } else if (area == Area::Temp) {  // 写入归并缓冲区时单独统计
            ++stats_.tempWrites; // 写临时数组
        }  // 结束备选分支
        // 其他区域（Held / Pivot / Bucket）不计入这两项
    }  // 结束条件分支

    notify(a, action, line, Ref{area, i, value}, Ref{}); // 目标带新值；右操作数留空
}  // 结束Ops::put 函数

void Ops::mark(const Items& a, Action kind, int lo, int hi, int line) {  // 报告局部有序或已就位等区间状态
    // 临时替换区间，通知完恢复，避免影响后续操作
    const int oldLo = lo_;  // 备份之前的左边界
    const int oldHi = hi_;  // 备份之前的右边界
    lo_ = lo;  // 临时指定本帧起点
    hi_ = hi;  // 临时指定本帧终点
    notify(a, kind, line, Ref{}, Ref{});  // 只突出区间，无需提供两个操作数
    lo_ = oldLo;  // 还原原有起点
    hi_ = oldHi;  // 还原原有终点
}  // 结束Ops::mark 函数

void Ops::enter(bool recursive) {  // 登记算法函数入口
    if (!count_) {  // 计时模式跳过此处的统计
        return;  // 提前结束本次函数调用
    }  // 结束条件分支

    ++stats_.calls; // 不管递归与否，进入函数就 +1

    if (!recursive) {  // 普通调用只记次数
        return; // 非递归函数不占深度
    }  // 结束条件分支

    ++stats_.activeDepth; // 递归：当前层数 +1
    if (stats_.activeDepth > stats_.maxDepth) {  // 比较当前深度与历史最大值
        stats_.maxDepth = stats_.activeDepth; // 记录峰值
    }  // 结束条件分支
}  // 结束Ops::enter 函数

void Ops::leave(bool recursive) {  // 处理离开函数时的深度变化
    if (!count_ || !recursive) {  // 关闭计数或普通函数都无需减深度
        return; // 只处理递归函数的退出
    }  // 结束条件分支

    if (stats_.activeDepth > 0) {  // 确保无符号计数不会减到零以下
        --stats_.activeDepth; // 防御：不会减成负数
    }  // 结束条件分支
}  // 结束Ops::leave 函数

void Ops::acquire(Count bytes) {  // 登记算法主动报告的辅助空间
    if (!count_) {  // 关闭详细统计时不记内存
        return;  // 提前结束本次函数调用
    }  // 结束条件分支

    stats_.liveBytes += bytes; // 当前存活的辅助缓冲
    if (stats_.liveBytes > stats_.peakBytes) {  // 判断当前占用是否刷新历史峰值
        stats_.peakBytes = stats_.liveBytes; // 取峰值
    }  // 结束条件分支
}  // 结束Ops::acquire 函数

void Ops::release(Count bytes) {  // 注销辅助空间计数，实际内存由容器管理
    if (!count_) {  // 未启用统计则无需扣减
        return;  // 提前结束本次函数调用
    }  // 结束条件分支

    if (stats_.liveBytes >= bytes) {  // 确认当前字节数足够再做减法
        stats_.liveBytes -= bytes; // 正常释放
    } else {  // 上面的条件不成立时走这里
        stats_.liveBytes = 0; // 防御下溢：无符号减法不会变成天文数字
    }  // 结束备选分支
}  // 结束Ops::release 函数

void Ops::notify(const Items& a, Action action, int line, const Ref& left, const Ref& right) {  // 把一次操作打包为帧并同步交给接收者
    if (sink_ == nullptr) {  // 性能测试没有播放器，跳过帧构造
        return; // 第一句就返回：无动画时连 Step 都不构造
    }  // 结束条件分支

    Step s; // 只有存在接收者时才创建这一帧
    s.action = action;  // 记录操作类型
    s.active = active_;  // 标明当前算法
    s.line = line;  // 携带执行位置，供源码高亮
    s.left = left;  // 记录左操作数快照
    s.right = right;  // 记录右操作数快照
    s.lo = lo_;  // 附上区间起点
    s.hi = hi_;  // 附上不包含的右边界

    sink_->onStep(s, a, stats_); // 同步调用，返回后排序才继续
}  // 结束Ops::notify 函数

Scope::Scope(Ops& ops, bool recursive)  // 布尔参数选择函数调用统计模式
    : ops_(ops), kind_(Kind::Function), recursive_(recursive) { // 初始化列表按成员顺序
    ops_.enter(recursive_); // 构造即进入
}  // 完成函数调用统计对象的构造

Scope::Scope(Ops& ops, Count bytes) : ops_(ops), kind_(Kind::Buffer), bytes_(bytes) {  // 字节数参数选择缓冲区模式，并保存退出时需扣除的量
    ops_.acquire(bytes_); // 构造即记账
}  // 结束Scope::Scope 函数

Scope::~Scope() noexcept { // 析构：配对退出，不能抛
    if (kind_ == Kind::Function) {  // 根据构造时的用途选择配对的退出操作
        ops_.leave(recursive_); // 函数作用域：退深度
    } else {  // 上面的条件不成立时走这里
        ops_.release(bytes_); // 缓冲作用域：释放字节
    }  // 结束备选分支
}  // 结束Scope::~Scope 函数
