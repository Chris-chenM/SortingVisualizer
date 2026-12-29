#pragma once  // 同一编译单元只包含本头文件一次

#include <initializer_list>  // 引入花括号初始化列表

#include "Types.h"  // 引入各模块共用的记录和配置类型

// 测试用的接收者：统计动作数，可选择把每一步和累计值打印出来
class Probe : public IStepSink {  // 用探针代替播放器，接收排序动作而无需等待用户
public:  // 以下接口可由类外调用
    explicit Probe(bool print) : print_(print) {}  // 显式指定是否打印每一步
    void onStep(const Step& step, const Items& a, const Stats& stats) override;  // 覆盖接收接口，记录或显示每次通知
    int steps() const { return steps_; }  // 返回累计收到的帧数

private:  // 以下成员只供类内部使用
    static const char* actionName(Action action);  // 把操作枚举转换成便于查看的名称

    bool print_{false};  // 默认关闭逐步输出
    int steps_{0};  // 新探针从零开始累计动作数
};  // 结束Probe 类型定义

class TestSuite {  // 组织测试并汇总失败项
public:  // 以下接口可由类外调用
    int runAll();  // 依次执行检查，返回进程退出码

private:  // 以下成员只供类内部使用
    bool check(bool ok, const char* name);  // 记录单个条件是否符合预期
    // 用一组输入/输出调用校验器，断言 ok 和稳定性观察是否符合预期
    bool expectVerify(const char* name, const Items& in, const Items& out, bool guaranteed,  // 给出测试名称、输入输出和稳定性承诺
                      bool wantOk, bool wantStableKnown, bool wantStable);  // 分别指定预期是否通过、能否观察稳定性和是否保序
    // 按顺序生成记录，原编号从 0 开始
    static Items seq(std::initializer_list<int> keys);  // 根据一组关键字创建带原始编号的记录

    int failures_ = 0;  // 累计未通过的断言数
};  // 结束TestSuite 类型定义
