#include "Verifier.h"  

#include <string>  
#include <vector>  

// 检查完整性、非降序及同键相对次序
Check Verifier::verify(const Items& original, const Items& output, bool guaranteed) const {  
    Check c;  
    const int n = static_cast<int>(original.size());  

    // 检查记录数量
    if (static_cast<int>(output.size()) != n) {  
        c.firstBad = 0;  // 用起点表示整体长度异常
        c.message = "长度不同：原始 " + std::to_string(n) + " 项，输出 " +  // 错误信息先列出原长度
                    std::to_string(output.size()) + " 项";  // 补上实际输出长度
        return c;  
    }  
    if (n == 0) {  
        c.ordered = true;  
        c.sameRecords = true;  
        c.ok = true; 
        c.message = "空数组";  
        return c;  
    } 

    // 检查记录重复和丢失
    std::vector<char> seen(n, 0);  // 每个原编号配一个访问标记，初始均未出现
    for (int i = 0; i < n; ++i) {  // 逐个验证输出记录
        const Item& got = output[i];  // 只读引用当前记录
        const int id = got.origin;  // 取出它声称的原始下标

        if (id < 0 || id >= n) {  // 先检查范围再访问标记数组
            c.firstBad = i;  
            c.message = "第 " + std::to_string(i) + " 项原编号 " + std::to_string(id) + " 越界";  // 报告越界的编号
            return c;  
        }  
        if (seen[id]) {  // 同一个原编号已出现过
            c.firstBad = i;  // 记下重复记录的位置
            c.message = "原编号 " + std::to_string(id) + " 重复出现，必有记录遗漏";  // 长度相同却出现重复意味着另有记录缺失
            return c; 
        }  
        seen[id] = 1;  // 标记此编号已经出现
        // 关键字有没有被篡改
        const Item& want = original[id];  // 按原编号找到对应原件
        if (got.key != want.key) {  // 同一编号的关键字必须保持不变
            c.firstBad = i;  // 记录被改写的位置
            c.message = "原编号 " + std::to_string(id) + " 的键被改：原始 " +  // 指出异常记录编号
                        std::to_string(want.key) + "，输出 " + std::to_string(got.key);  // 列出原值和实际值便于定位
            return c; 
        }  
    }  
    // 检查有序性
    c.sameRecords = true;  // 所有编号唯一且记录内容一致

    for (int i = 1; i < n; ++i) {  // 从第二项开始检查相邻关系
        const Item& a = output[i - 1];  
        const Item& b = output[i]; 
        if (a.key > b.key) {  
            c.firstBad = i;  // 标记逆序对的后一项
            c.message = "第 " + std::to_string(i - 1) + " 与 " + std::to_string(i) +  // 列出逆序的两个位置
                        " 项逆序：" + std::to_string(a.key) + " > " + std::to_string(b.key);  
            return c; 
        }  
    }  
    c.ordered = true;  

    // 检查稳定性
    bool hasEqual = false;  // 先假设样本没有可用于观察稳定性的同键项
    for (int i = 1; i < n; ++i) {  // 排序后相等键相邻，只需检查相邻对
        const Item& left = output[i - 1];  
        const Item& right = output[i]; 
        if (left.key != right.key) continue;  // 关键字不同无需比较原编号

        hasEqual = true; 
        if (left.origin > right.origin) {  // 同键的原编号反向说明相对次序改变
            c.observedStable = false;  // 记录本次观察到失序
            c.firstBad = i;  // 标出首个反例位置
            c.message = "同键记录顺序被打乱，首个反例在第 " + std::to_string(i) + " 项";  
            c.ok = !guaranteed; 
            return c;  
        }  
    }  

    if (hasEqual) c.observedStable = true;
    c.ok = true; 
    c.message = "记录完整、非降序且同键保序";
    return c; 
}  