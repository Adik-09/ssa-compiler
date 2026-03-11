#include "../../include/frontend/IRAnalyzer.h"
#include <iostream>
#include <iomanip>
#include <queue>

bool IRAnalyzer::isConstant(const std::string &s)
{
    if (s.empty())
        return false;
    if (std::isdigit(s[0]))
        return true;
    if (s[0] == '-' && s.size() > 1 && std::isdigit(s[1]))
        return true;
    return false;
}

void IRAnalyzer::collectUses(const TACInstruction &instr,
                             std::unordered_set<std::string> &uses)
{
    auto addUse = [&](const std::string &name)
    {
        if (!name.empty() && !isConstant(name))
            uses.insert(name);
    };

    if (instr.type == TACType::Binary)
    {
        addUse(instr.arg1);
        addUse(instr.arg2);
    }
    else if (instr.type == TACType::Assign)
    {
        addUse(instr.arg1);
    }
    else if (instr.type == TACType::IfGoto)
    {
        addUse(instr.arg1);
    }
    else if (instr.type == TACType::Phi)
    {
        for (auto &[arg, predId] : instr.phiArgs)
            addUse(arg);
    }
}

IRMetrics IRAnalyzer::analyze(const CFG &cfg)
{
    IRMetrics m;

    m.totalBlocks = (int)cfg.blocks.size();

    // Collect all used variables for dead-def detection
    std::unordered_set<std::string> allUses;

    // Collect all defined variables
    std::unordered_set<std::string> allDefs;

    // Find reachable blocks (BFS from entry)
    std::unordered_set<int> reachable;
    if (!cfg.blocks.empty())
    {
        std::queue<int> bfsQ;
        bfsQ.push(cfg.blocks[0].id);
        reachable.insert(cfg.blocks[0].id);
        while (!bfsQ.empty())
        {
            int bid = bfsQ.front();
            bfsQ.pop();
            for (auto &block : cfg.blocks)
            {
                if (block.id == bid)
                {
                    for (int succ : block.successors)
                    {
                        if (!reachable.count(succ))
                        {
                            reachable.insert(succ);
                            bfsQ.push(succ);
                        }
                    }
                    break;
                }
            }
        }
    }

    for (auto &block : cfg.blocks)
    {
        if (!reachable.count(block.id))
            m.unreachableBlocks++;

        if (block.instructions.empty())
            m.emptyBlocks++;

        for (auto &instr : block.instructions)
        {
            m.totalInstructions++;

            // Collect uses
            collectUses(instr, allUses);

            switch (instr.type)
            {
            case TACType::Phi:
                m.phiCount++;
                allDefs.insert(instr.result);
                break;

            case TACType::Binary:
                m.binaryOps++;
                allDefs.insert(instr.result);
                break;

            case TACType::Assign:
                if (isConstant(instr.arg1))
                    m.constantAssignments++;
                allDefs.insert(instr.result);
                break;

            case TACType::IfGoto:
                m.branchCount++;
                break;

            case TACType::Goto:
                m.gotoCount++;
                break;

            default:
                break;
            }
        }
    }

    // Count dead definitions: defined but never used
    for (auto &def : allDefs)
    {
        if (!allUses.count(def))
            m.deadDefCount++;
    }

    // Compute derived ratios
    if (m.totalInstructions > 0)
    {
        m.constantDensity = (double)m.constantAssignments / m.totalInstructions;
        m.deadCodeRatio = (double)m.deadDefCount / m.totalInstructions;
        m.phiDensity = (double)m.phiCount / m.totalInstructions;
    }

    return m;
}

void IRMetrics::print() const
{
    std::cout << "  Blocks: " << totalBlocks
              << " (unreachable: " << unreachableBlocks
              << ", empty: " << emptyBlocks << ")\n";
    std::cout << "  Instructions: " << totalInstructions
              << " (binary: " << binaryOps
              << ", const-assign: " << constantAssignments
              << ", phi: " << phiCount
              << ", branch: " << branchCount
              << ", goto: " << gotoCount << ")\n";
    std::cout << "  Dead defs: " << deadDefCount << "\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Constant density: " << (constantDensity * 100) << "%"
              << "  Dead code ratio: " << (deadCodeRatio * 100) << "%"
              << "  Phi density: " << (phiDensity * 100) << "%\n";
}
