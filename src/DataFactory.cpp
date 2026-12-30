#include "DataFactory.h"  
#include "Algorithms.h" 
#include "Ops.h"  
#include <algorithm>  
#include <random>  
#include <stdexcept> 

// 检查参数是否合法
std::wstring DataFactory::validate(const GenerateOptions& g, bool comparison) { 
    if (comparison && (g.size < 10001 || g.size > 100000)) return L"对比需要 10001～100000 项";  // 对比模式限制为 10001 到 100000 项
    if (!comparison && (g.size < 1 || g.size > 32)) return L"学习需要 1～32 项";  // 学习模式只接受适合演示的小样本
    if (g.distribution < 1 || g.distribution > 4) return L"分布编号应为 1～4";
    if (g.low < -9999 || g.high > 9999 || g.low > g.high) return L"请满足 -9999 ≤ 下界 ≤ 上界 ≤ 9999";  // 限制数值范围并保证下界不大于上界
    if (g.seed < 0 || g.seed > 4294967295LL) return L"种子范围 0～4294967295";  // 确保种子可用无符号 32 位整数表示
    if (g.distribution == 4 && (g.percent < 50 || g.percent > 99)) return L"重复率目标范围 50～99";  // 只有大量重复模式才检查目标百分比
    return {};  
}  

// 	专门生成大量重复的数据
static void fillRepeated(Items& a, const GenerateOptions& g, std::mt19937& rng) {
    int target = std::max(1, (g.size * (100 - g.percent) + 50) / 100);  // 按非重复比例四舍五入计算不同键数，至少一种
    int k = std::min(g.high - g.low + 1, target);  // 可用的不同键数不能超过整数取值范围
    std::uniform_int_distribution<int> pick(0, k - 1);  // 在已选键集合中均匀抽取偏移量
    for (int i = 0; i < k; ++i) a[i].key = g.low + i;  // 先保证每个不同值至少出现一次
    for (int i = k; i < g.size; ++i) a[i].key = g.low + pick(rng);  // 剩余位置只重复已存在的键
    // 从后向前洗牌，每一轮固定一个位置。
    for (int i = g.size - 1; i > 0; --i) {  // 从尾部向前逐项随机打乱
        int j = std::uniform_int_distribution<int>(0, i)(rng);  // 在尚未固定的区间内随机选一个位置
        std::swap(a[i], a[j]);  // 把选中的记录放到本轮末端
    }  
}  

// 根据参数生成最终数组
Sample DataFactory::make(const GenerateOptions& g, bool comparison) { 
    if (!validate(g, comparison).empty()) throw std::invalid_argument("invalid sample parameters");  // 参数非法时在分配数组前停止
    Sample sample; 
    Items& a = sample.original;  
    a.resize(g.size);  
    std::mt19937 rng(static_cast<unsigned>(g.seed));  // 用指定种子初始化伪随机数引擎
    if (g.distribution == 4) {  // 大量重复需要控制不同键的个数
        fillRepeated(a, g, rng);  // 调用专门的填充和洗牌过程
    } else {  
        std::uniform_int_distribution<int> pick(g.low, g.high);  // 创建包含上下界的均匀整数分布
        for (auto& item : a) item.key = pick(rng);
        if (g.distribution == 2 || g.distribution == 3) {  // 有序和逆序都先排成升序
            Ops op;  
            op.reset(false, nullptr, Algo::Merge);  // 关闭动画和计数，生成开销不计入测试
            Algorithms algorithms;  // 复用项目自带的排序实现
            algorithms.run(a, RunConfig{Algo::Merge}, op);  // 先用归并排序得到非降序序列
        } 
        if (g.distribution == 3) {  // 逆序模式
            for (int i = 0; i < g.size / 2; ++i) std::swap(a[i], a[g.size - 1 - i]);  // 首尾成对交换，只需遍历前半段
        }  
    } 
    for (int i = 0; i < g.size; ++i) a[i].origin = i;  // 数据生成后再编号，稳定性以排序开始时的顺序为准
    return sample;  
} 
