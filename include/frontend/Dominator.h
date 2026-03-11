#pragma once
#include "CFG.h"

class DominatorTree
{
public:
    void compute(CFG &cfg);
    void computeImmediateDominators(CFG &cfg);
    void computeDominanceFrontier(CFG &cfg);
};