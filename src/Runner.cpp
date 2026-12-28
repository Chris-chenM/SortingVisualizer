#include "Runner.h"

#include "Catalog.h"
#include "Ops.h"

RunResult Runner::animate(
    const Sample& sample,    // 原始样本
    const RunConfig& cfg,    // 排序配置
    IStepSink& sink          // 动作接收者
) {
    // 创建一个用于保存最终结果的对象
    RunResult result;

    // 复制原始数组，后续只修改工作副本
    Items work = sample.original;

    // 获取待排序数组长度
    const int n = static_cast<int>(work.size());

    // 保存本次选择的排序算法
    result.row.requested = cfg.algo;

    // 查询该算法是否保证稳定
    const bool guaranteed =
        Catalog::guaranteed(cfg.algo);

    // 保存稳定性保证
    result.row.guaranteed = guaranteed;

    try {
        Ops op;
        op.reset(true, &sink, cfg.algo);
        op.setRange(0, n);

        // 初始帧：还没比较，停在原件上
        Step start;
        start.active = cfg.algo;
        start.lo = 0;
        start.hi = n;
        sink.onStep(start, work, op.totals());

        algorithms_.run(work, cfg, op);

        result.output = work;
        result.row.stats = op.totals();
        result.row.check = verifier_.verify(sample.original, work, guaranteed);

        // 如果校验失败
        if (!result.row.check.ok) {
            result.row.failure = result.row.check.message;
            return result;
        }

        // 创建排序完成动作
        Step done;
        done.action = Action::Done;
        done.active = cfg.algo;
        done.lo = 0;
        done.hi = n;
        // 通知播放器显示排序完成画面
        sink.onStep(done, work, op.totals());
    } catch (const Cancelled&) {
        // 用户按 B 取消：丢弃工作副本，原件仍在 sample 里
        result.cancelled = true;
    }

    return result;
}
