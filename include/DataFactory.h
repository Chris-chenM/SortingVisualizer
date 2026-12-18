#pragma once
#include "Types.h"

struct GenerateOptions {
    int size{15};
    int distribution{1};
    int low{-99};
    int high{99};
    long long seed{42};
    int percent{90};
};

class DataFactory {
public:
    static std::wstring validate(const GenerateOptions& g, bool comparison);
    static Sample make(const GenerateOptions& g, bool comparison, Count id);
    static std::wstring summary(const Sample& sample);
};
