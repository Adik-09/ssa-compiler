#include "../../include/frontend/SSABuilder.h"

void SSABuilder::insertPhiFunctions(CFG &cfg)
{
    int n = cfg.blocks.size();

    std::unordered_map<std::string, std::set<int>> defBlocks;

    // Step 1: Collect definition blocks for real variables
    for (int i = 0; i < n; ++i)
    {
        for (auto &instr : cfg.blocks[i].instructions)
        {
            if (instr.type == TACType::Assign ||
                instr.type == TACType::Binary)
            {
                const std::string &var = instr.result;

                // Ignore temporaries like t1, t2, t3
                if (!var.empty() && var[0] == 't')
                    continue;

                defBlocks[var].insert(i);
            }
        }
    }

    // Step 2: Insert phi functions at iterated dominance frontier
    for (auto &[var, blocks] : defBlocks)
    {
        std::set<int> workList = blocks;
        std::set<int> placed;

        while (!workList.empty())
        {
            int b = *workList.begin();
            workList.erase(workList.begin());

            for (int df : cfg.dominanceFrontier[b])
            {
                // Do not insert phi in entry block
                if (df == 0)
                    continue;

                if (!placed.count(df))
                {
                    placed.insert(df);

                    TACInstruction phi;
                    phi.type = TACType::Phi;
                    phi.result = var;
                    // phiArgs will be filled during renaming

                    cfg.blocks[df].instructions.insert(
                        cfg.blocks[df].instructions.begin(),
                        phi);

                    if (!blocks.count(df))
                        workList.insert(df);
                }
            }
        }
    }
}

void SSABuilder::renameVariables(CFG &cfg)
{
    renameBlock(cfg, 0);
}

void SSABuilder::renameBlock(CFG &cfg, int blockId)
{
    auto &block = cfg.blocks[blockId];
    std::vector<std::string> definedVars;

    for (auto &instr : block.instructions)
    {
        // -------- Rename Uses --------

        auto renameUse = [&](std::string &name)
        {
            if (name.empty())
                return;

            // Ignore constants (digits or negative numbers)
            if (isdigit(name[0]) || (name[0] == '-' && name.size() > 1))
                return;

            // If already versioned, skip
            if (name.find('_') != std::string::npos)
                return;

            if (versionStack.count(name) && !versionStack[name].empty())
            {
                name += "_" + std::to_string(versionStack[name].top());
            }
        };

        // Don't rename uses of phi — phi args are filled from predecessors below
        if (instr.type == TACType::Binary)
        {
            renameUse(instr.arg1);
            renameUse(instr.arg2);
        }
        else if (instr.type == TACType::Assign)
        {
            renameUse(instr.arg1);
        }
        else if (instr.type == TACType::IfGoto)
        {
            renameUse(instr.arg1);
        }

        // -------- Rename Definitions --------

        if (instr.type == TACType::Assign ||
            instr.type == TACType::Binary ||
            instr.type == TACType::Phi)
        {
            std::string base = instr.result;

            int newVersion = ++versionCounter[base];
            versionStack[base].push(newVersion);

            instr.result = base + "_" + std::to_string(newVersion);
            definedVars.push_back(base);
        }
    }

    // -------- Update Phi Arguments in Successors --------
    // Each phi arg records (versioned_name, predecessor_block_id)

    for (int succ : block.successors)
    {
        for (auto &instr : cfg.blocks[succ].instructions)
        {
            if (instr.type == TACType::Phi)
            {
                std::string base = instr.result.substr(0, instr.result.find('_'));

                if (!versionStack[base].empty())
                {
                    std::string versioned = base + "_" + std::to_string(versionStack[base].top());
                    instr.phiArgs.push_back({versioned, blockId});
                }
            }
        }
    }

    // -------- Recurse Dominator Tree --------

    for (int child : cfg.domTree[blockId])
    {
        renameBlock(cfg, child);
    }

    // -------- Pop Stack --------

    for (const auto &var : definedVars)
    {
        versionStack[var].pop();
    }
}
