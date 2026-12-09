#include "Types.h"

// 虚析构必须定义一次，保证通过接口指针释放派生对象时能完整清理
IStepSink::~IStepSink() = default;
