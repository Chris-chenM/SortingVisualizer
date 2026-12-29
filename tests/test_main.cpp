#include "Console.h"  // 引入控制台绘图与输入接口
#include "TestSuite.h"  // 引入测试用例集合

int main() {  // 独立测试程序入口，与演示程序分别编译
    Console console;  // 初始化测试输出所需的控制台环境
    TestSuite suite;  // 建立测试集合并初始化失败次数
    return suite.runAll();  // 将测试状态返回给 CTest，零表示全部通过
}  // 结束main 函数
