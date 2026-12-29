#pragma once  

#include "Types.h"  

class Ops; 


class Algorithms {  
public:  
    void run(Items& a, const RunConfig& cfg, Ops& op);  

private: 
    void binary(Items&, int lo, int sorted, int hi, Ops&);  // 在已有序的前缀后继续折半插入
    void shell(Items&, Ops&);  // 按递减间隔分组排序
    void sift(Items&, int lo, int root, int hi, Ops&);  // 将指定根节点向下调整
    void heap(Items&, int lo, int hi, Ops&);  // 在指定子区间上进行堆排序
    void quick(Items&, int lo, int hi, int budget, Ops&);  // 三路划分，预算决定是否切换算法
    void intro(Items&, Ops&);  // 计算划分预算后调用快排
    void tim(Items&, Ops&);  // 识别自然有序段并按长度归并
    void hybrid(Items&, Ops&, bool stable);  // 依据数据特征和稳定性要求选择算法
    void bubble(Items& a, Ops& op);  // 比较并交换相邻记录
    void insertion(Items& a, int lo, int hi, Ops& op);  // 对左闭右开区间直接插入
    void selection(Items& a, Ops& op);  // 每轮选择剩余记录中的最小项
    void mergeSort(Items& a, Items& temp, int lo, int hi, Ops& op);  // 递归拆分区间，共用临时数组
    void merge(Items& a, Items& temp, int lo, int mid, int hi, Ops& op);  // 合并以 mid 分隔的两段有序记录
}; 
