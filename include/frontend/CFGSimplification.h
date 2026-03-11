#pragma once
#include "CFG.h"

class CFGSimplification
{
public:
    bool run(CFG &cfg);

private:
    bool mergeBlocks(CFG &cfg);
    bool removeEmptyBlocks(CFG &cfg);
    bool removeUnreachableBlocks(CFG &cfg);
    void renumberBlocks(CFG &cfg);
};
