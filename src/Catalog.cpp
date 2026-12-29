#include "Catalog.h"  // 引入算法目录和源码行信息
#include "AlgorithmSource.h"  // 引入构建时嵌入的算法源码
#include <sstream>  // 引入在内存中读写字符串的流
#include <array>  // 引入定长数组

namespace {  // 匿名命名空间限制内部名称只在本文件可见

// 尚未实现算法的占位条目，保证 info() 永远能返回一个有效引用
const Info kUnknown = {L"未登记", L"O(?)", L"O(?)", false, 0, L""};  // 编号无效时使用的默认目录项

// 按 Algo 枚举顺序排列，info() 用枚举值减一查表。
const Info kTable[] = {  // 按枚举顺序登记名称、复杂度、稳定性、静态循环层数和函数名
    // A1 冒泡：两轮循环，稳定，无辅助缓冲
    {L"冒泡排序", L"O(n²)", L"O(1)", true, 2, L"bubble"},  // 冒泡以严格逆序为交换条件，保留同键顺序
    {L"直接插入排序", L"O(n²)", L"O(1)", true, 2, L"insertion"},  // 直接插入只移动严格较大的元素
    {L"简单选择排序", L"O(n²)", L"O(1)", false, 2, L"selection"},  // 选择排序的远距离交换可能打乱同键次序
    {L"快速排序", L"O(n log n)", L"O(log n)", false, 1, L"quick"},  // 快排登记常见时间复杂度和递归栈空间
    {L"归并排序", L"O(n log n)", L"O(n)", true, 1, L"merge"},  // 归并需要与数组等长的辅助区
    {L"堆排序", L"O(n log n)", L"O(1)", false, 1, L"heap"},  // 原地建堆，交换可能破坏稳定性
    {L"折半插入排序", L"O(n²)", L"O(1)", true, 2, L"binary"},  // 二分减少查找比较，最坏仍需平方量级的移动
    {L"复合型排序", L"O(n log n)", L"O(n)", false, 1, L"hybrid"},  // 复合排序可能选择非稳定算法
    {L"希尔排序", L"O(n²)", L"O(1)", false, 2, L"shell"},  // 希尔排序对跨间隔记录进行交换
    {L"内省排序", L"O(n log n)", L"O(log n)", false, 1, L"intro"},  // 内省排序用堆排序限制快排退化
    {L"蒂姆排序", L"O(n log n)", L"O(n)", true, 1, L"tim"}  // 蒂姆排序利用有序段并稳定合并
};  // 结束初始化列表

} // namespace

const Info& Catalog::info(Algo id) {  // 根据编号查找算法元数据
    const int index = static_cast<int>(id) - 1;  // 编号从一开始，数组从零开始
    if (index < 0 || index >= static_cast<int>(std::size(kTable))) {  // 拦截超出目录范围的编号
        return kUnknown;  // 用占位项避免越界访问
    }  // 结束条件分支
    return kTable[index];  // 返回对应条目的只读引用
}  // 结束Catalog::info 函数

// 下标 0 留给未知算法。其余下标与 Algo 编号一一对应。
using SourceTable = std::array<std::vector<Catalog::SourceLine>, std::size(kTable) + 1>;  // 每种算法一份源码行列表，额外保留下标零

static std::size_t functionId(const std::wstring& line) {  // 从函数定义行推断所属算法
    if (line.find(L"::sift(") != std::wstring::npos) return static_cast<std::size_t>(Algo::Heap);  // 下沉函数属于堆排序的辅助实现
    for (std::size_t i = 0; i < std::size(kTable); ++i) {  // 逐项检查目录中的实现名
        std::wstring name = std::wstring(L"::") + kTable[i].function + L"(";  // 括号也参与匹配，避免只匹配到函数名前缀
        if (line.find(name) != std::wstring::npos) return i + 1;  // 匹配后由目录下标还原算法编号
    }  // 结束遍历循环
    return 0;  // 未识别的函数不纳入算法展示
}  // 结束functionId 函数

static void appendSource(SourceTable& table, Algo target, Algo helper) {  // 把辅助算法源码追加到调用它的算法面板
    auto& dest = table[static_cast<int>(target)];  // 目标列表需要修改，因此用可写引用
    const auto& src = table[static_cast<int>(helper)];  // 来源列表只读即可
    dest.insert(dest.end(), src.begin(), src.end());  // 在末尾插入整段辅助代码，保留各行原编号
}  // 结束appendSource 函数

static SourceTable readSource() {  // 从构建时嵌入的字符串建立源码表
    SourceTable result;  // 按算法编号分别收集源码
    std::wistringstream input(algorithmSource);  // 把宽字符串包装成可逐行读取的输入流
    std::wstring line;  // 暂存当前读入的一行
    int number = 0;  // 物理行号从零开始，读入后先加一
    std::size_t current = 0;  // 零表示当前不在已登记函数中
    while (std::getline(input, line)) {  // 每次从嵌入的源码中读取一行
        ++number;  // 空行和注释行也算物理行，确保与 __LINE__ 对齐
        if (line.find(L"void Algorithms::") == 0) {  // 识别行首的算法成员函数定义
            current = functionId(line);  // 切换后续代码的归属
        }  // 结束条件分支
        if (!current) continue;  // 未归入算法的行不显示
        line = line.substr(0, line.find(L"//"));  // 截掉双斜线及后面的注释，屏幕只显示代码
        line.erase(line.find_last_not_of(L" \t\r") + 1);  // 删除行末的空格、制表符和回车
        if (line.empty()) continue;  // 不展示纯注释行和空行
        result[current].push_back({number, line});  // 同时保存真实行号和精简后的文本
        if (line == L"}") current = 0;  // 顶格右花括号表示当前函数结束
    }  // 结束循环
    // 复合排序会进入其他函数，源码面板也要能跟随这些行号。
    appendSource(result, Algo::Tim, Algo::Binary);  // 补入蒂姆排序用到的折半插入
    appendSource(result, Algo::Tim, Algo::Merge);  // 补入蒂姆排序用到的合并逻辑
    appendSource(result, Algo::Intro, Algo::Quick);  // 内省排序复用快排划分
    appendSource(result, Algo::Intro, Algo::Heap);  // 预算耗尽时需要显示堆排代码
    appendSource(result, Algo::Intro, Algo::Insertion);  // 短区间切换到直接插入
    appendSource(result, Algo::Hybrid, Algo::Intro);  // 复合排序可能调用内省排序
    appendSource(result, Algo::Hybrid, Algo::Tim);  // 复合排序也可能调用蒂姆排序
    return result;  // 交回所有展示片段
}  // 结束readSource 函数

const std::vector<Catalog::SourceLine>& Catalog::source(Algo id) {  // 取得某个算法的源码行列表
    // 第一次打开源码面板时解析一次，后续动画帧共用这张表。
    static const SourceTable snippets = readSource();  // 局部静态对象只在首次调用时构建
    const auto index = static_cast<std::size_t>(id);  // 把枚举编号转换为数组索引
    if (index < snippets.size()) return snippets[index];
    return snippets[0];
}  // 结束Catalog::source 函数

bool Catalog::guaranteed(Algo id) {  // 查询稳定性承诺
    return info(id).stable;  // 直接读取算法目录里的稳定标志
}  // 结束Catalog::guaranteed 函数
