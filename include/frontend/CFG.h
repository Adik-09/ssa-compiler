#pragma once
#include "IR.h"
#include <vector>
#include <unordered_map>
#include <set>

struct BasicBlock
{
    int id;
    std::vector<TACInstruction> instructions;
    std::vector<int> successors;
    std::vector<int> predecessors;
};

struct CFG
{
    std::vector<BasicBlock> blocks;

    std::vector<std::set<int>> dominators;
    std::vector<int> idom;
    std::vector<std::vector<int>> domTree;
    std::vector<std::set<int>> dominanceFrontier;
};