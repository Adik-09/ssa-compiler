#pragma once
#include "CFG.h"

class CFGBuilder
{
public:
    CFG build(const TACProgram &program);
};