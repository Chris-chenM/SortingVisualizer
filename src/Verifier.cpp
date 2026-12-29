#include "Verifier.h"  // 引入结果校验接口

#include <string>  // 引入普通字符串和宽字符串
#include <vector>  // 引入可动态增长的数组

Check Verifier::verify(const Items& original, const Items& output, bool guaranteed) const {  // 检查完整性、非降序及同键相对次序
    Check c;  // 默认结果先不标记为成功
    const int n = static_cast<int>(original.size());  // 取原始记录总数

    if (static_cast<int>(output.size()) != n) {  // 长度不同一定有记录数量错误
        c.firstBad = 0;  // 用起点表示整体长度异常
        c.message = "长度不同：原始 " + std::to_string(n) + " 项，输出 " +  // 错误信息先列出原长度
                    std::to_string(output.size()) + " 项";  // 补上实际输出长度
        return c;  // 长度不一致时终止检查
    }  // 结束条件分支
    // 空数组也有序
    if (n == 0) {  // 两边都为空可以直接通过
        c.ordered = true;  // 空数组没有逆序对
        c.sameRecords = true;  // 没有记录丢失或重复
        c.ok = true;  // 整体检查通过
        c.message = "空数组";  // 说明这是空输入
        return c;  // 无需再扫描记录
    }  // 结束条件分支

    // 检查记录重复和丢失
    std::vector<char> seen(n, 0);  // 每个原编号配一个访问标记，初始均未出现
    for (int i = 0; i < n; ++i) {  // 逐个验证输出记录
        const Item& got = output[i];  // 只读引用当前记录
        const int id = got.origin;  // 取出它声称的原始下标

        if (id < 0 || id >= n) {  // 先检查范围再访问标记数组
            c.firstBad = i;  // 定位第一个错误输出位置
            c.message = "第 " + std::to_string(i) + " 项原编号 " + std::to_string(id) + " 越界";  // 报告越界的编号
            return c;  // 防止使用无效下标继续访问
        }  // 结束条件分支
        if (seen[id]) {  // 同一个原编号已出现过
            c.firstBad = i;  // 记下重复记录的位置
            c.message = "原编号 " + std::to_string(id) + " 重复出现，必有记录遗漏";  // 长度相同却出现重复意味着另有记录缺失
            return c;  // 返回记录完整性错误
        }  // 结束条件分支
        seen[id] = 1;  // 标记此编号已经出现
        // 关键字有没有被篡改
        const Item& want = original[id];  // 按原编号找到对应原件
        if (got.key != want.key) {  // 同一编号的关键字必须保持不变
            c.firstBad = i;  // 记录被改写的位置
            c.message = "原编号 " + std::to_string(id) + " 的键被改：原始 " +  // 指出异常记录编号
                        std::to_string(want.key) + "，输出 " + std::to_string(got.key);  // 列出原值和实际值便于定位
            return c;  // 返回关键字被改动的错误
        }  // 结束条件分支
    }  // 结束遍历循环
    // 检查有序性
    c.sameRecords = true;  // 所有编号唯一且记录内容一致

    for (int i = 1; i < n; ++i) {  // 从第二项开始检查相邻关系
        const Item& a = output[i - 1];  // 取前一条记录
        const Item& b = output[i];  // 取后一条记录
        if (a.key > b.key) {  // 前大后小违反非降序
            c.firstBad = i;  // 标记逆序对的后一项
            c.message = "第 " + std::to_string(i - 1) + " 与 " + std::to_string(i) +  // 列出逆序的两个位置
                        " 项逆序：" + std::to_string(a.key) + " > " + std::to_string(b.key);  // 显示具体违反顺序的数值
            return c;  // 发现第一处逆序即可返回
        }  // 结束条件分支
    }  // 结束遍历循环
    c.ordered = true;  // 整个序列已通过顺序检查

    // 检查稳定性
    // 同键记录的原编号必须递增，否则说明本次运行破坏了稳定
    bool hasEqual = false;  // 先假设样本没有可用于观察稳定性的同键项
    for (int i = 1; i < n; ++i) {  // 排序后相等键相邻，只需检查相邻对
        const Item& left = output[i - 1];  // 读取左侧记录
        const Item& right = output[i];  // 读取右侧记录
        if (left.key != right.key) continue;  // 关键字不同无需比较原编号

        hasEqual = true;  // 标明本次样本确实出现同键项
        if (left.origin > right.origin) {  // 同键的原编号反向说明相对次序改变
            c.observedStable = false;  // 记录本次观察到失序
            c.firstBad = i;  // 标出首个反例位置
            c.message = "同键记录顺序被打乱，首个反例在第 " + std::to_string(i) + " 项";  // 将失序位置写入提示
            c.ok = !guaranteed; // 只有承诺稳定的算法才会因此判错
            return c;  // 按算法是否承诺稳定返回判断
        }  // 结束条件分支
    }  // 结束遍历循环

    if (hasEqual) c.observedStable = true;  // 存在同键且没发现反例才记为观察到稳定
    c.ok = true;  // 所有必要条件都已通过
    c.message = "记录完整、非降序且同键保序";  // 记录成功说明
    return c;  // 交回完整校验结果
}  // 结束Verifier::verify 函数
