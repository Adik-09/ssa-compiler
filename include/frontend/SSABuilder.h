#pragma once
#include "CFG.h"
#include <unordered_map>
#include <set>
#include <stack>

class SSABuilder
{
private:
    std::unordered_map<std::string, int> versionCounter;
    std::unordered_map<std::string, std::stack<int>> versionStack;

    void renameBlock(CFG &cfg, int blockId);

public:
    void insertPhiFunctions(CFG &cfg);
    void renameVariables(CFG &cfg);
};