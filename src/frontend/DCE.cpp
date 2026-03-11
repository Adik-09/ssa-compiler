#include "../../include/frontend/DCE.h"

void DeadCodeElimination::collectLiveVariables(
    CFG &cfg,
    std::unordered_set<std::string> &live)
{
    // Variables used in control flow are always live
    for (const auto &block : cfg.blocks)
    {
        for (const auto &instr : block.instructions)
        {
            if (instr.type == TACType::IfGoto)
                live.insert(instr.arg1);
        }
    }
}

void DeadCodeElimination::run(CFG &cfg)
{
    std::unordered_set<std::string> live;

    collectLiveVariables(cfg, live);

    // Iterative fixpoint — keep propagating liveness until stable
    bool changed = true;
    while (changed)
    {
        changed = false;

        for (auto &block : cfg.blocks)
        {
            for (auto it = block.instructions.rbegin();
                 it != block.instructions.rend(); ++it)
            {
                auto &instr = *it;

                if (instr.type == TACType::Assign ||
                    instr.type == TACType::Binary)
                {
                    if (live.count(instr.result))
                    {
                        // Mark operands live
                        if (!instr.arg1.empty() && !live.count(instr.arg1))
                        {
                            live.insert(instr.arg1);
                            changed = true;
                        }
                        if (!instr.arg2.empty() && !live.count(instr.arg2))
                        {
                            live.insert(instr.arg2);
                            changed = true;
                        }
                    }
                }
                else if (instr.type == TACType::Phi)
                {
                    if (live.count(instr.result))
                    {
                        // Mark all phi arguments live
                        for (auto &[arg, predId] : instr.phiArgs)
                        {
                            if (!arg.empty() && !live.count(arg))
                            {
                                live.insert(arg);
                                changed = true;
                            }
                        }
                    }
                }
            }
        }
    }

    // Remove dead instructions
    for (auto &block : cfg.blocks)
    {
        for (auto it = block.instructions.begin();
             it != block.instructions.end();)
        {
            auto &instr = *it;

            bool remove = false;

            if (instr.type == TACType::Assign ||
                instr.type == TACType::Binary ||
                instr.type == TACType::Phi)
            {
                if (!live.count(instr.result))
                    remove = true;
            }

            if (remove)
            {
                it = block.instructions.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
}