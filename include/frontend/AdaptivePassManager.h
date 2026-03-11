#pragma once
#include "PassManager.h"
#include "IRAnalyzer.h"
#include <vector>
#include <memory>
#include <string>

// ==================== Scheduling Trace Entry ====================

struct ScheduleEntry
{
    int iteration;
    std::string passName;
    double benefitScore;
    IRMetrics metricsBefore;
    IRMetrics metricsAfter;
    bool changed;
    double elapsedMs;
};

// ==================== Adaptive Pass Manager ====================

class AdaptivePassManager
{
public:
    void registerPass(std::unique_ptr<Pass> pass);

    // Run with adaptive scheduling — picks highest-benefit pass each iteration
    void run(CFG &cfg, bool verbose = false);

    // Access results
    const std::vector<ScheduleEntry> &getTrace() const { return trace; }
    void printTrace() const;
    void printComparisonTable(const std::string &label,
                              int finalInstrs, int passesRun, double totalMs) const;

    int getTotalPassesRun() const { return (int)trace.size(); }
    double getTotalTimeMs() const;

private:
    std::vector<std::unique_ptr<Pass>> passes;
    std::vector<ScheduleEntry> trace;

    static constexpr double BENEFIT_THRESHOLD = 0.05;
    static constexpr int MAX_ITERATIONS = 20;

    int countInstructions(const CFG &cfg) const;
    void printCFG(const CFG &cfg, const std::string &header) const;
};
