#include "../../include/frontend/CFGSimplification.h"
#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>

bool CFGSimplification::run(CFG &cfg)
{
    bool changed = false;

    // Run transforms iteratively until no more changes
    bool progress = true;
    while (progress)
    {
        progress = false;
        progress |= removeUnreachableBlocks(cfg);
        progress |= mergeBlocks(cfg);
        progress |= removeEmptyBlocks(cfg);
        changed |= progress;
    }

    // Renumber blocks to contiguous IDs after any removals
    if (changed)
        renumberBlocks(cfg);

    return changed;
}

bool CFGSimplification::removeUnreachableBlocks(CFG &cfg)
{
    if (cfg.blocks.empty())
        return false;

    // BFS from entry to find reachable blocks
    std::unordered_set<int> reachable;
    std::queue<int> worklist;
    worklist.push(cfg.blocks[0].id);
    reachable.insert(cfg.blocks[0].id);

    while (!worklist.empty())
    {
        int bid = worklist.front();
        worklist.pop();

        // Find block by id
        for (auto &block : cfg.blocks)
        {
            if (block.id == bid)
            {
                for (int succ : block.successors)
                {
                    if (!reachable.count(succ))
                    {
                        reachable.insert(succ);
                        worklist.push(succ);
                    }
                }
                break;
            }
        }
    }

    bool changed = false;

    // Remove unreachable blocks
    for (auto it = cfg.blocks.begin(); it != cfg.blocks.end();)
    {
        if (!reachable.count(it->id))
        {
            int removedId = it->id;

            // Remove this block from predecessor lists of its successors
            for (int succ : it->successors)
            {
                for (auto &block : cfg.blocks)
                {
                    if (block.id == succ)
                    {
                        auto &preds = block.predecessors;
                        preds.erase(std::remove(preds.begin(), preds.end(), removedId), preds.end());

                        // Also remove phi args from this predecessor
                        for (auto &instr : block.instructions)
                        {
                            if (instr.type == TACType::Phi)
                            {
                                auto &args = instr.phiArgs;
                                args.erase(
                                    std::remove_if(args.begin(), args.end(),
                                        [removedId](const std::pair<std::string, int> &p) {
                                            return p.second == removedId;
                                        }),
                                    args.end());
                            }
                        }
                        break;
                    }
                }
            }

            it = cfg.blocks.erase(it);
            changed = true;
        }
        else
        {
            ++it;
        }
    }

    return changed;
}

bool CFGSimplification::mergeBlocks(CFG &cfg)
{
    bool changed = false;

    for (size_t i = 0; i < cfg.blocks.size(); ++i)
    {
        auto &block = cfg.blocks[i];

        // Block A has a single successor B
        if (block.successors.size() != 1)
            continue;

        int succId = block.successors[0];

        // Find successor block
        BasicBlock *succBlock = nullptr;
        size_t succIdx = 0;
        for (size_t j = 0; j < cfg.blocks.size(); ++j)
        {
            if (cfg.blocks[j].id == succId)
            {
                succBlock = &cfg.blocks[j];
                succIdx = j;
                break;
            }
        }

        if (!succBlock)
            continue;

        // B has a single predecessor (which must be A)
        if (succBlock->predecessors.size() != 1)
            continue;

        // Don't merge block with itself
        if (block.id == succBlock->id)
            continue;

        // Merge: remove the last instruction of A if it's a Goto
        if (!block.instructions.empty() &&
            block.instructions.back().type == TACType::Goto)
        {
            block.instructions.pop_back();
        }

        // Remove leading label from B if present
        if (!succBlock->instructions.empty() &&
            succBlock->instructions.front().type == TACType::Label)
        {
            succBlock->instructions.erase(succBlock->instructions.begin());
        }

        // Append B's instructions to A
        block.instructions.insert(block.instructions.end(),
            succBlock->instructions.begin(),
            succBlock->instructions.end());

        // A now has B's successors
        block.successors = succBlock->successors;

        // Update predecessor lists: for each successor of B, replace B with A
        for (int newSucc : block.successors)
        {
            for (auto &b : cfg.blocks)
            {
                if (b.id == newSucc)
                {
                    for (auto &pred : b.predecessors)
                    {
                        if (pred == succId)
                            pred = block.id;
                    }
                    // Update phi args: replace predId from succId to block.id
                    for (auto &instr : b.instructions)
                    {
                        if (instr.type == TACType::Phi)
                        {
                            for (auto &[arg, predBlockId] : instr.phiArgs)
                            {
                                if (predBlockId == succId)
                                    predBlockId = block.id;
                            }
                        }
                    }
                    break;
                }
            }
        }

        // Remove B
        cfg.blocks.erase(cfg.blocks.begin() + succIdx);

        changed = true;
        --i; // Re-check this block (it might merge again)
    }

    return changed;
}

bool CFGSimplification::removeEmptyBlocks(CFG &cfg)
{
    bool changed = false;

    for (size_t i = 0; i < cfg.blocks.size(); ++i)
    {
        auto &block = cfg.blocks[i];

        // Skip entry block
        if (block.id == cfg.blocks[0].id)
            continue;

        // Check if block contains only a Goto (or Label + Goto)
        bool onlyGoto = false;
        if (block.instructions.size() == 1 &&
            block.instructions[0].type == TACType::Goto)
        {
            onlyGoto = true;
        }
        else if (block.instructions.size() == 2 &&
                 block.instructions[0].type == TACType::Label &&
                 block.instructions[1].type == TACType::Goto)
        {
            onlyGoto = true;
        }

        if (!onlyGoto || block.successors.size() != 1)
            continue;

        int targetId = block.successors[0];
        int removedId = block.id;

        // Redirect all predecessors to point to the target
        for (int predId : block.predecessors)
        {
            for (auto &predBlock : cfg.blocks)
            {
                if (predBlock.id == predId)
                {
                    for (auto &succ : predBlock.successors)
                    {
                        if (succ == removedId)
                            succ = targetId;
                    }
                    break;
                }
            }
        }

        // Update target's predecessor list
        for (auto &b : cfg.blocks)
        {
            if (b.id == targetId)
            {
                // Remove removedId from predecessors
                auto &preds = b.predecessors;
                preds.erase(std::remove(preds.begin(), preds.end(), removedId), preds.end());

                // Add the original predecessors
                for (int predId : block.predecessors)
                {
                    if (std::find(preds.begin(), preds.end(), predId) == preds.end())
                        preds.push_back(predId);
                }

                // Update phi args: replace predId from removedId to each predecessor
                for (auto &instr : b.instructions)
                {
                    if (instr.type == TACType::Phi)
                    {
                        // Find and replace the entry for removedId
                        for (auto &[arg, pid] : instr.phiArgs)
                        {
                            if (pid == removedId)
                            {
                                // For simplicity, point to the first predecessor
                                if (!block.predecessors.empty())
                                    pid = block.predecessors[0];
                            }
                        }
                    }
                }
                break;
            }
        }

        cfg.blocks.erase(cfg.blocks.begin() + i);
        changed = true;
        --i;
    }

    return changed;
}

void CFGSimplification::renumberBlocks(CFG &cfg)
{
    // Build old-ID -> new-ID mapping
    std::unordered_map<int, int> idMap;
    for (int i = 0; i < (int)cfg.blocks.size(); ++i)
    {
        idMap[cfg.blocks[i].id] = i;
    }

    // Update all references
    for (auto &block : cfg.blocks)
    {
        block.id = idMap[block.id];

        for (auto &succ : block.successors)
            succ = idMap[succ];

        for (auto &pred : block.predecessors)
            pred = idMap[pred];

        for (auto &instr : block.instructions)
        {
            if (instr.type == TACType::Phi)
            {
                for (auto &[arg, predId] : instr.phiArgs)
                    predId = idMap[predId];
            }
        }
    }
}
