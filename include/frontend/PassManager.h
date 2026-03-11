#pragma once
#include "CFG.h"
#include "IRAnalyzer.h"
#include <string>
#include <vector>
#include <memory>
#include <chrono>

// ==================== Pass Base Class ====================

class Pass
{
public:
    virtual ~Pass() = default;
    virtual std::string name() const = 0;
    virtual bool run(CFG &cfg) = 0;

    // Estimate how beneficial this pass would be given current IR metrics.
    // Returns a score in [0.0, 1.0] where higher = more beneficial.
    virtual double estimateBenefit(const IRMetrics &metrics) const = 0;
};

// ==================== Pass Statistics ====================

struct PassStats
{
    std::string passName;
    bool changed;
    double elapsedMs;
    int blocksBefore;
    int blocksAfter;
    int instrsBefore;
    int instrsAfter;
};

// ==================== Fixed Pass Manager ====================

class PassManager
{
public:
    void registerPass(std::unique_ptr<Pass> pass);
    void runAll(CFG &cfg, bool verbose = false);

    const std::vector<PassStats> &getStats() const { return stats; }
    void printStats() const;
    void clearStats() { stats.clear(); }

private:
    std::vector<std::unique_ptr<Pass>> passes;
    std::vector<PassStats> stats;

    int countInstructions(const CFG &cfg) const;
    void printCFG(const CFG &cfg, const std::string &header) const;
};
