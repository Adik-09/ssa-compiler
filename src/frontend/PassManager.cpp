#include "../../include/frontend/PassManager.h"
#include <iostream>
#include <iomanip>

void PassManager::registerPass(std::unique_ptr<Pass> pass)
{
    passes.push_back(std::move(pass));
}

int PassManager::countInstructions(const CFG &cfg) const
{
    int count = 0;
    for (const auto &block : cfg.blocks)
        count += (int)block.instructions.size();
    return count;
}

void PassManager::printCFG(const CFG &cfg, const std::string &header) const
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
                for (size_t i = 0; i < instr.phiArgs.size(); ++i)
                {
                    std::cout << instr.phiArgs[i].first
                              << " [B" << instr.phiArgs[i].second << "]";
                    if (i + 1 < instr.phiArgs.size())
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

void PassManager::runAll(CFG &cfg, bool verbose)
{
    if (verbose)
        printCFG(cfg, "Before Optimization");

    for (auto &pass : passes)
    {
        int blocksBefore = (int)cfg.blocks.size();
        int instrsBefore = countInstructions(cfg);

        auto start = std::chrono::high_resolution_clock::now();
        bool changed = pass->run(cfg);
        auto end = std::chrono::high_resolution_clock::now();

        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

        int blocksAfter = (int)cfg.blocks.size();
        int instrsAfter = countInstructions(cfg);

        stats.push_back({
            pass->name(),
            changed,
            elapsed,
            blocksBefore,
            blocksAfter,
            instrsBefore,
            instrsAfter
        });

        if (verbose)
        {
            std::cout << "[PassManager] " << pass->name()
                      << " — " << (changed ? "CHANGED" : "no change")
                      << " (" << std::fixed << std::setprecision(3)
                      << elapsed << " ms)"
                      << " blocks: " << blocksBefore << " -> " << blocksAfter
                      << " instrs: " << instrsBefore << " -> " << instrsAfter
                      << "\n";

            if (changed)
                printCFG(cfg, "After " + pass->name());
        }
    }
}

void PassManager::printStats() const
{
    std::cout << "\n==================== Pass Statistics ====================\n";
    std::cout << std::left << std::setw(30) << "Pass"
              << std::setw(10) << "Changed"
              << std::setw(12) << "Time (ms)"
              << std::setw(15) << "Blocks"
              << std::setw(15) << "Instructions" << "\n";
    std::cout << std::string(82, '-') << "\n";

    for (const auto &s : stats)
    {
        std::cout << std::left << std::setw(30) << s.passName
                  << std::setw(10) << (s.changed ? "YES" : "no")
                  << std::setw(12) << std::fixed << std::setprecision(3) << s.elapsedMs
                  << s.blocksBefore << " -> " << std::setw(8) << s.blocksAfter
                  << s.instrsBefore << " -> " << s.instrsAfter << "\n";
    }
    std::cout << "=========================================================\n";
}
