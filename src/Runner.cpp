#include "Runner.h"  

#include "Catalog.h" 
#include "Ops.h" 

// 执行一次演示，返回结果、统计与取消标志
RunResult Runner::animate(  
    const Sample& sample,    // 原始样本
    const RunConfig& cfg,    // 排序配置
    IStepSink& sink          // 动作接收者
) {  
    RunResult result;  // 默认构造本次运行结果
    Items work = sample.original; // 只修改副本，取消后仍能重播
    Row& row = result.row;  // 直接修改结果中的这一行，无需事后复制
    row.requested = cfg.algo;  // 保存用户选择的算法
    row.guaranteed = Catalog::guaranteed(cfg.algo);  // 从目录查出该算法是否承诺稳定

    try { 
        Ops op;  // 每次演示独立维护操作统计
        op.reset(true, &sink, cfg.algo);  // 开启计数，并把接收者地址交给操作类

        // 初始帧：还没比较，停在原件上
        Step start;  // 使用 Step 默认的开始动作
        start.active = cfg.algo;  // 告诉界面要显示哪种算法
        sink.onStep(start, work, op.totals());  // 先展示未排序数组和初始统计

        algorithms_.run(work, cfg, op);  // 排序时通过 op 同步通知播放器

        result.output = work;  // 保存工作数组的最终状态
        row.stats = op.totals();  // 复制本次操作的累计值
        row.check = verifier_.verify(sample.original, work, row.guaranteed);  // 对照原始记录检查完整性、顺序和稳定性

        if (!row.check.ok) return result;  // 校验失败时不发完成帧

        // 首尾两帧都显示整个数组，只有动作类型不同。
        Step done = start;  // 复用初始帧的算法编号
        done.action = Action::Done;  // 将动作类型改为完成
        sink.onStep(done, work, row.stats);  // 显示最终数组和累计统计
    } catch (const Cancelled&) {  // 接住播放器发出的取消信号
        // 用户点击返回：丢弃工作副本，原件仍在 sample 里
        result.cancelled = true;  // 通知 App 用户主动中断了演示
    } 

    return result; 
}  
