#pragma once
#include "CFG.h"
#include <string>
#include <unordered_set>
#include <cctype>

struct IRMetrics
{
    // Raw counts
    int totalBlocks = 0;
    int totalInstructions = 0;
    int phiCount = 0;
    int constantAssignments = 0;
    int binaryOps = 0;
    int deadDefCount = 0;
    int branchCount = 0;
    int unreachableBlocks = 0;
    int gotoCount = 0;
    int emptyBlocks = 0;

    // Derived ratios (0.0 to 1.0)
    double constantDensity = 0.0;
    double deadCodeRatio = 0.0;
    double phiDensity = 0.0;

    void print() const;
};

class IRAnalyzer
{
public:
    static IRMetrics analyze(const CFG &cfg);

private:
    static bool isConstant(const std::string &s);
    static void collectUses(const TACInstruction &instr,
                            std::unordered_set<std::string> &uses);
};
