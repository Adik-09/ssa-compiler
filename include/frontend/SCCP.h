#pragma once
#include "CFG.h"
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <vector>

enum class LatticeState
{
    UNDEF,
    CONSTANT,
    OVERDEFINED
};

struct LatticeValue
{
    LatticeState state = LatticeState::UNDEF;
    int constant = 0;
};

class SCCP
{
public:
    SCCP(CFG &cfg);
    void run();

private:
    CFG &cfg;

    std::unordered_map<std::string, LatticeValue> values;

    std::unordered_set<int> executableBlocks;
    std::unordered_set<long long> executableEdges;

    std::queue<std::pair<int, int>> edgeWorklist;
    std::queue<std::string> valueWorklist;

    // Use-chain: variable name -> list of (blockId, instrIndex) that use it
    std::unordered_map<std::string, std::vector<std::pair<int, int>>> useChain;

    void buildUseChains();
    void markEdgeExecutable(int from, int to);
    void visitBlock(int blockId);
    void visitInstruction(TACInstruction &instr, int blockId, int instrIdx);
    void updateValue(const std::string &name, LatticeValue newVal);
    LatticeValue evaluatePhi(TACInstruction &instr, int blockId);
    LatticeValue getValue(const std::string &name);
    LatticeValue meet(LatticeValue a, LatticeValue b);
};