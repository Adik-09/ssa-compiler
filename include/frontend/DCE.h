#pragma once
#include "CFG.h"
#include <unordered_set>

class DeadCodeElimination
{
public:
    void run(CFG &cfg);

private:
    void collectLiveVariables(CFG &cfg,
                              std::unordered_set<std::string> &live);
};