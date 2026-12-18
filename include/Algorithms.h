#pragma once

#include "Types.h"

class Ops;

// 只有 run 对外；各算法都是私有成员，统一签名 (Items&, Ops&)
class Algorithms {
public:
    void run(Items& a, const RunConfig& cfg, Ops& op);

private:
    void dispatch(Algo algo, Items& a, Ops& op);
    void binary(Items&, int lo, int sorted, int hi, Ops&);
    void shell(Items&, Ops&);
    void sift(Items&, int lo, int root, int hi, Ops&);
    void heap(Items&, int lo, int hi, Ops&);
    void quick(Items&, int lo, int hi, int budget, Ops&);
    void intro(Items&, Ops&);
    void tim(Items&, Ops&);
    void hybrid(Items&, Ops&, bool stable);
    void bubble(Items& a, Ops& op);
    void insertion(Items& a, int lo, int hi, Ops& op);
    void selection(Items& a, Ops& op);
    void mergeSort(Items& a, Items& temp, int lo, int hi, Ops& op);
    void merge(Items& a, Items& temp, int lo, int mid, int hi, Ops& op);
};
