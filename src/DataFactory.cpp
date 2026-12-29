#include "DataFactory.h"  // 引入样本生成接口
#include "Algorithms.h"  // 引入排序算法类
#include "Ops.h"  // 引入排序操作与作用域统计工具
#include <algorithm>  // 引入查找、比较和范围处理等标准算法
#include <iomanip>  // 引入流输出格式控制
#include <random>  // 引入随机数引擎与分布
#include <sstream>  // 引入在内存中读写字符串的流
#include <stdexcept>  // 引入标准异常类型
#include <unordered_set>  // 引入用于快速判重的哈希集合

std::wstring DataFactory::validate(const GenerateOptions& g, bool comparison) {  // 按演示或对比模式检查输入参数
    if (comparison && (g.size < 10001 || g.size > 100000)) return L"对比需要 10001～100000 项";  // 对比模式限制为 10001 到 100000 项
    if (!comparison && (g.size < 1 || g.size > 32)) return L"学习需要 1～32 项";  // 学习模式只接受适合演示的小样本
    if (g.distribution < 1 || g.distribution > 6) return L"分布编号应为 1～6";  // 只提供六种数据分布
    if (g.low < -9999 || g.high > 9999 || g.low > g.high) return L"请满足 -9999 ≤ 下界 ≤ 上界 ≤ 9999";  // 限制数值范围并保证下界不大于上界
    if (g.seed < 0 || g.seed > 4294967295LL) return L"种子范围 0～4294967295";  // 确保种子可用无符号 32 位整数表示
    if (g.distribution == 5 && (g.percent < 50 || g.percent > 99)) return L"重复率目标范围 50～99";  // 只有大量重复模式才检查目标百分比
    return {};  // 返回空错误信息表示全部合法
}  // 结束DataFactory::validate 函数

static void fillRepeated(Items& a, const GenerateOptions& g, std::mt19937& rng,  // 生成大量重复的输入并复用随机引擎
                         std::wostringstream& description) {  // 通过引用向样本说明中添加生成细节
    // 每种键保留一份，确保打乱后不同键数恰好为 k。
    int target = std::max(1, (g.size * (100 - g.percent) + 50) / 100);  // 按非重复比例四舍五入计算不同键数，至少一种
    int k = std::min(g.high - g.low + 1, target);  // 可用的不同键数不能超过整数取值范围
    description << L" 目标 " << g.percent << L"%";  // 把预期重复率写入说明
    if (k < target) description << L"（范围受限）";  // 如果值域不够大，提示实际键数受限
    else if (k * 100 != g.size * (100 - g.percent)) description << L"（取整）";  // 不同键数取整也可能使比例偏离目标
    std::uniform_int_distribution<int> pick(0, k - 1);  // 在已选键集合中均匀抽取偏移量
    for (int i = 0; i < k; ++i) a[i].key = g.low + i;  // 先保证每个不同值至少出现一次
    for (int i = k; i < g.size; ++i) a[i].key = g.low + pick(rng);  // 剩余位置只重复已存在的键
    // 从后向前洗牌，每一轮固定一个位置。
    for (int i = g.size - 1; i > 0; --i) {  // 从尾部向前逐项随机打乱
        int j = std::uniform_int_distribution<int>(0, i)(rng);  // 在尚未固定的区间内随机选一个位置
        std::swap(a[i], a[j]);  // 把选中的记录放到本轮末端
    }  // 结束遍历循环
}  // 结束大量重复样本的生成和洗牌

Sample DataFactory::make(const GenerateOptions& g, bool comparison, Count id) {  // 按给定参数构造一份可重复使用的样本
    if (!validate(g, comparison).empty()) throw std::invalid_argument("invalid sample parameters");  // 参数非法时在分配数组前停止
    static const wchar_t* names[] = {L"", L"随机", L"有序", L"逆序", L"近乎有序", L"大量重复", L"全等"};  // 分布编号从一开始，零号预留
    Sample sample;  // 准备返回的数据对象
    sample.id = id;  // 保存本次样本标识
    Items& a = sample.original;  // 直接引用样本内部的记录数组
    a.resize(g.size);  // 按目标数量创建可写位置
    std::mt19937 rng(static_cast<unsigned>(g.seed));  // 用指定种子初始化伪随机数引擎
    std::wostringstream description;  // 使用宽字符输出流拼接中文说明
    description << names[g.distribution] << L" [" << g.low << L"," << g.high << L"] 种子 " << g.seed;  // 记录分布、取值范围和随机种子
    if (g.distribution == 5) {  // 大量重复需要控制不同键的个数
        fillRepeated(a, g, rng, description);  // 调用专门的填充和洗牌过程
    } else {  // 上面的条件不成立时走这里
        std::uniform_int_distribution<int> pick(g.low, g.high);  // 创建包含上下界的均匀整数分布
        for (auto& item : a) {
            if (g.distribution == 6) item.key = g.low;
            else item.key = pick(rng);
        }
        if (g.distribution >= 2 && g.distribution <= 4) {  // 有序、逆序、近乎有序都从升序数组加工
            Ops op;  // 准备数据生成阶段独立的操作对象
            op.reset(false, nullptr, Algo::Merge);  // 关闭动画和计数，生成开销不计入测试
            Algorithms algorithms;  // 复用项目自带的排序实现
            algorithms.run(a, RunConfig{Algo::Merge}, op);  // 先用归并排序得到非降序序列
        }  // 结束条件分支
        if (g.distribution == 3) {  // 逆序模式需要翻转整个数组
            for (int i = 0; i < g.size / 2; ++i) std::swap(a[i], a[g.size - 1 - i]);  // 首尾成对交换，只需遍历前半段
        }  // 结束条件分支
        if (g.distribution == 4 && g.size > 1) {  // 至少两项才可以交换相邻元素
            int attempts = (g.size + 99) / 100;  // 扰动次数为样本数的百分之一向上取整
            description << L" 相邻扰动 " << attempts << L" 次";  // 记录交换尝试次数，交换相等值可能不改变顺序
            std::uniform_int_distribution<int> index(0, g.size - 2);  // 限制左下标，使右邻始终有效
            for (int i = 0; i < attempts; ++i) {  // 按给定次数制造局部扰动
                int j = index(rng);  // 随机选取相邻对的左端
                std::swap(a[j], a[j + 1]);  // 交换这对相邻记录
            }  // 结束遍历循环
        }  // 结束条件分支
    }  // 结束备选分支
    // 完成洗牌、逆序或扰动之后再编号，稳定性以排序开始时的顺序为准。
    for (int i = 0; i < g.size; ++i) a[i].origin = i;  // 所有加工完成后再编号，稳定性以真实输入顺序为准
    sample.description = description.str();  // 把流中的文字存入样本
    return sample;  // 返回样本原件
}  // 结束DataFactory::make 函数

std::wstring DataFactory::summary(const Sample& sample) {  // 生成一段适合界面展示的样本摘要
    const auto& a = sample.original;  // 借用原始数组，避免大批量复制
    if (a.empty()) return L"暂无样本\r\n";  // 空数组直接提示，也避免重复率除零
    std::unordered_set<int> keys;  // 用哈希集合统计不同关键字
    for (const auto& item : a) keys.insert(item.key);  // 重复值插入集合后不会增加集合大小
    std::wostringstream out;  // 建立摘要输出流
    out << L"样本 #" << sample.id << L"  " << a.size() << L" 项  实测重复率 "  // 先写样本编号和总记录数
        << std::fixed << std::setprecision(2) << 100.0 * (a.size() - keys.size()) / a.size()  // 重复项数除以总数，百分比保留两位小数
        << L"%  不同键 " << keys.size() << L"\r\n" << sample.description << L"\r\n预览 ";  // 列出不同键数量并附上生成参数
    for (std::size_t i = 0; i < a.size(); ++i) {  // 依次输出预览值
        if (a.size() > 8 && i == 4) {  // 超过八项时只保留开头和末尾各四项
            out << L"... ";  // 用省略号表示中间记录
            i = a.size() - 4;  // 跳转到最后四条的起点
        }  // 结束条件分支
        out << a[i].key << L" ";  // 追加当前记录的关键字
    }  // 结束遍历循环
    return out.str() + L"\r\n";  // 给完整摘要补上末尾换行
}  // 结束DataFactory::summary 函数
