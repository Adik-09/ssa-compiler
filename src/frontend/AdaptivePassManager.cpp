#include "../../include/frontend/AdaptivePassManager.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <algorithm>

void AdaptivePassManager::registerPass(std::unique_ptr<Pass> pass)
{
    passes.push_back(std::move(pass));
}

int AdaptivePassManager::countInstructions(const CFG &cfg) const
{
    int count = 0;
    for (const auto &block : cfg.blocks)
        count += (int)block.instructions.size();
    return count;
}

void AdaptivePassManager::printCFG(const CFG &cfg, const std::string &header) const
{
    std::cout << "\n===== " << header << " =====\n";
    for (const auto &block : cfg.blocks)
    {
        if (block.instructions.empty())
            continue;

        std::cout << "\nBlock " << block.id;
        std::cout << "  (preds: ";
        for (size_t i = 0; i < block.predecessors.size(); ++i)
        {
            std::cout << block.predecessors[i];
            if (i + 1 < block.predecessors.size())
                std::cout << ",";
        }
        std::cout << ")  (succs: ";
        for (size_t i = 0; i < block.successors.size(); ++i)
        {
            std::cout << block.successors[i];
            if (i + 1 < block.successors.size())
                std::cout << ",";
        }
        std::cout << "):\n";

        for (const auto &instr : block.instructions)
        {
            std::cout << "  ";
            if (instr.type == TACType::Phi)
            {
                std::cout << instr.result << " = phi(";
                for (size_t j = 0; j < instr.phiArgs.size(); ++j)
                {
                    std::cout << instr.phiArgs[j].first
                              << " [B" << instr.phiArgs[j].second << "]";
                    if (j + 1 < instr.phiArgs.size())
                        std::cout << ", ";
                }
                std::cout << ")\n";
            }
            else if (instr.type == TACType::Binary)
            {
                std::cout << instr.result << " = "
                          << instr.arg1 << " " << instr.op << " "
                          << instr.arg2 << "\n";
            }
            else if (instr.type == TACType::Assign)
            {
                std::cout << instr.result << " = " << instr.arg1 << "\n";
            }
            else if (instr.type == TACType::IfGoto)
            {
                std::cout << "if " << instr.arg1
                          << " goto " << instr.arg2 << "\n";
            }
            else if (instr.type == TACType::Goto)
            {
                std::cout << "goto " << instr.arg2 << "\n";
            }
            else if (instr.type == TACType::Label)
            {
                std::cout << instr.result << ":\n";
            }
        }
    }
    std::cout << "\n";
}

double AdaptivePassManager::getTotalTimeMs() const
{
    double total = 0;
    for (auto &e : trace)
        total += e.elapsedMs;
    return total;
}

void AdaptivePassManager::run(CFG &cfg, bool verbose)
{
    trace.clear();

    // Track which passes are exhausted (didn't change IR last time)
    std::vector<bool> exhausted(passes.size(), false);

    if (verbose)
    {
        printCFG(cfg, "Before Adaptive Optimization");
    }

    for (int iter = 0; iter < MAX_ITERATIONS; ++iter)
    {
        // Step 1: Analyze current IR state
        IRMetrics metrics = IRAnalyzer::analyze(cfg);

        if (verbose)
        {
            std::cout << "[Adaptive] Iteration " << (iter + 1)
                      << " — IR Metrics:\n";
            metrics.print();
        }

        // Step 2: Compute benefit scores for all non-exhausted passes
        int bestIdx = -1;
        double bestScore = -1.0;

        if (verbose)
            std::cout << "[Adaptive] Benefit scores:\n";

        for (int i = 0; i < (int)passes.size(); ++i)
        {
            if (exhausted[i])
            {
                if (verbose)
                    std::cout << "  " << passes[i]->name()
                              << ": EXHAUSTED (skipped)\n";
                continue;
            }

            double score = passes[i]->estimateBenefit(metrics);

            if (verbose)
                std::cout << "  " << passes[i]->name()
                          << ": " << std::fixed << std::setprecision(3)
                          << score << "\n";

            if (score > bestScore)
            {
                bestScore = score;
                bestIdx = i;
            }
        }

        // Step 3: Check if best score is above threshold
        if (bestIdx == -1 || bestScore < BENEFIT_THRESHOLD)
        {
            if (verbose)
                std::cout << "[Adaptive] No pass above threshold ("
                          << BENEFIT_THRESHOLD << "). Stopping.\n";
            break;
        }

        // Step 4: Run the best pass
        if (verbose)
            std::cout << "[Adaptive] Selected: " << passes[bestIdx]->name()
                      << " (score " << std::fixed << std::setprecision(3)
                      << bestScore << ")\n";

        auto start = std::chrono::high_resolution_clock::now();
        bool changed = passes[bestIdx]->run(cfg);
        auto end = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

        IRMetrics metricsAfter = IRAnalyzer::analyze(cfg);

        // Record trace entry
        ScheduleEntry entry;
        entry.iteration = iter + 1;
        entry.passName = passes[bestIdx]->name();
        entry.benefitScore = bestScore;
        entry.metricsBefore = metrics;
        entry.metricsAfter = metricsAfter;
        entry.changed = changed;
        entry.elapsedMs = elapsed;
        trace.push_back(entry);

        if (verbose)
        {
            std::cout << "[Adaptive] " << passes[bestIdx]->name()
                      << " — " << (changed ? "CHANGED" : "no change")
                      << " (" << std::fixed << std::setprecision(3)
                      << elapsed << " ms)"
                      << " instrs: " << metrics.totalInstructions
                      << " -> " << metricsAfter.totalInstructions << "\n";

            if (changed)
                printCFG(cfg, "After " + passes[bestIdx]->name());
        }

        if (!changed)
        {
            exhausted[bestIdx] = true;
        }
        else
        {
            // A pass changed the IR — reset exhaustion for other passes
            // (they may now find new opportunities)
            for (int i = 0; i < (int)passes.size(); ++i)
            {
                if (i != bestIdx)
                    exhausted[i] = false;
            }
        }

        // If IR is already minimal, stop
        if (metricsAfter.totalInstructions == 0)
            break;
    }
}

void AdaptivePassManager::printTrace() const
{
    std::cout << "\n=============== Adaptive Scheduling Trace ===============\n";
    std::cout << std::left
              << std::setw(5) << "Iter"
              << std::setw(40) << "Pass Selected"
              << std::setw(10) << "Score"
              << std::setw(10) << "Changed"
              << std::setw(12) << "Time (ms)"
              << std::setw(15) << "Instructions" << "\n";
    std::cout << std::string(92, '-') << "\n";

    for (auto &e : trace)
    {
        std::cout << std::left
                  << std::setw(5) << e.iteration
                  << std::setw(40) << e.passName
                  << std::setw(10) << std::fixed << std::setprecision(3) << e.benefitScore
                  << std::setw(10) << (e.changed ? "YES" : "no")
                  << std::setw(12) << std::fixed << std::setprecision(3) << e.elapsedMs
                  << e.metricsBefore.totalInstructions << " -> "
                  << e.metricsAfter.totalInstructions << "\n";
    }
    std::cout << "=========================================================\n";
}
