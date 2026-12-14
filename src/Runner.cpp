#include "Runner.h"

#include "Catalog.h"
#include "Ops.h"

RunResult Runner::animate(const Sample& sample, const RunConfig& cfg, IStepSink& sink) {
    RunResult result;

    // 算法只改工作副本，原件保持只读
    Items work = sample.original;
    const int n = static_cast<int>(work.size());

    result.row.requested = cfg.algo;
    const bool guaranteed = Catalog::guaranteed(cfg.algo);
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

        if (!result.row.check.ok) {
            result.row.failure = result.row.check.message;
            return result;
        }

        // 完成帧：校验通过才发；高亮最后一行伪代码
        int lastLine = 0;
        for (int line = 0; line < 6; ++line) {
            if (Catalog::codeLine(cfg.algo, line)[0] != 0) {
                lastLine = line;
            }
        }

        Step done;
        done.action = Action::Done;
        done.active = cfg.algo;
        done.line = lastLine;
        done.lo = 0;
        done.hi = n;
        sink.onStep(done, work, op.totals());
    } catch (const Cancelled&) {
        // 用户按 B 取消：丢弃工作副本，原件仍在 sample 里
        result.cancelled = true;
    }

    return result;
}
