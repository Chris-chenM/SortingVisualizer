#include "Catalog.h" 
#include "AlgorithmSource.h"  
#include <sstream>  
#include <array>  

namespace {  

// 尚未实现算法的占位条目，保证 info() 永远能返回一个有效引用
const Info kUnknown = {L"未登记", false, L""};  // 编号无效时使用的默认目录项

// 按 Algo 枚举顺序排列，info() 用枚举值减一查表。
const Info kTable[] = {  // 按枚举顺序登记名称、稳定性和函数名
    {L"冒泡排序", true, L"bubble"},
    {L"直接插入排序", true, L"insertion"},
    {L"简单选择排序", false, L"selection"},
    {L"快速排序", false, L"quick"},
    {L"归并排序", true, L"merge"},
    {L"堆排序", false, L"heap"},
    {L"折半插入排序", true, L"binary"},
    {L"复合型排序", false, L"hybrid"},
    {L"希尔排序", false, L"shell"},
    {L"内省排序", false, L"intro"},
    {L"蒂姆排序", true, L"tim"}
};  

} 

// 根据编号查找算法元数据
const Info& Catalog::info(Algo id) {  
    const int index = static_cast<int>(id) - 1; 
    if (index < 0 || index >= static_cast<int>(std::size(kTable))) {  
        return kUnknown;  
    } 
    return kTable[index];  
}  

// 下标 0 留给未知算法。其余下标与 Algo 编号一一对应。
using SourceTable = std::array<std::vector<Catalog::SourceLine>, std::size(kTable) + 1>;  // 每种算法一份源码行列表，额外保留下标零

// 遍历源码，匹配算法
static std::size_t functionId(const std::wstring& line) {  
    if (line.find(L"::sift(") != std::wstring::npos) return static_cast<std::size_t>(Algo::Heap);  // 下沉函数属于堆排序的辅助实现
    for (std::size_t i = 0; i < std::size(kTable); ++i) {  // 逐项检查目录中的实现名
        std::wstring name = std::wstring(L"::") + kTable[i].function + L"(";  // 括号也参与匹配，避免只匹配到函数名前缀
        if (line.find(name) != std::wstring::npos) return i + 1;  // 匹配后由目录下标还原算法编号
    }  
    return 0; 
}  

// 把另一个算法的源代码复制到当前算法的源码显示区域后面
static void appendSource(SourceTable& table, Algo target, Algo helper) { 
    auto& dest = table[static_cast<int>(target)];  
    const auto& src = table[static_cast<int>(helper)];  
    dest.insert(dest.end(), src.begin(), src.end());  // 在末尾插入整段辅助代码，保留各行原编号
}  

// 自动整理算法源码的分类器
static SourceTable readSource() {  
    SourceTable result;  
    std::wistringstream input(algorithmSource);  // 将提前嵌入程序的整个 Algorithms.cpp 源码变成可以逐行读取的输入流
    
    std::wstring line; // 当前读取的代码
    int number = 0;  // 当前读到第几行
    std::size_t current = 0; // 当前正在收集哪个算法的代码
    
    while (std::getline(input, line)) {  
        ++number;  
		if (line.find(L"void Algorithms::") == 0) { // 发现函数定义行，尝试匹配算法编号
            current = functionId(line);  
        }  
        if (!current) continue;
        line = line.substr(0, line.find(L"//"));  // 截掉双斜线及后面的注释，屏幕只显示代码
        line.erase(line.find_last_not_of(L" \t\r") + 1);  // 删除行末的空格、制表符和回车
        if (line.empty()) continue;  
        
        result[current].push_back({number, line});  // 保存源码
        if (line == L"}") current = 0; 
    }  

    // 复合排序会进入其他函数
    appendSource(result, Algo::Tim, Algo::Binary);  // 补入蒂姆排序用到的折半插入
    appendSource(result, Algo::Tim, Algo::Merge);  // 补入蒂姆排序用到的合并逻辑
    appendSource(result, Algo::Intro, Algo::Quick);  // 内省排序复用快排划分
    appendSource(result, Algo::Intro, Algo::Heap);  // 预算耗尽时需要显示堆排代码
    appendSource(result, Algo::Intro, Algo::Insertion);  // 短区间切换到直接插入
    appendSource(result, Algo::Hybrid, Algo::Intro);  // 复合排序可能调用内省排序
    appendSource(result, Algo::Hybrid, Algo::Tim);  // 复合排序也可能调用蒂姆排序
    return result; 
}  

// 根据算法编号，从整理好的源码表中取出对应算法的源代码
const std::vector<Catalog::SourceLine>& Catalog::source(Algo id) {  
    static const SourceTable snippets = readSource();  
    const auto index = static_cast<std::size_t>(id);  // 把枚举编号转换为数组索引
    if (index < snippets.size()) return snippets[index];
    return snippets[0];
}  

// 查询稳定性承诺
bool Catalog::guaranteed(Algo id) {  
    return info(id).stable; 
}  
