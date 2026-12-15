#pragma once

#include "Types.h"

class Ops;

// 只有 run 对外；各算法都是私有成员，统一签名 (Items&, Ops&)
class Algorithms {
public:
    void run(Items& a, const RunConfig& cfg, Ops& op);

private:
    void dispatch(Algo algo, Items& a, Ops& op);
    void bubble(Items& a, Ops& op);
    void insertion(Items& a, int lo, int hi, Ops& op);
    void selection(Items& a, Ops& op);
};
