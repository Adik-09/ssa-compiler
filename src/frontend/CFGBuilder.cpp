#include "../../include/frontend/CFGBuilder.h"

CFG CFGBuilder::build(const TACProgram &program)
{
    CFG cfg;

    std::unordered_map<std::string, int> labelToBlock;

    // -------- Step 1: Create Basic Blocks --------

    int blockId = 0;
    BasicBlock currentBlock;
    currentBlock.id = blockId++;

    for (size_t i = 0; i < program.instructions.size(); ++i)
    {
        const auto &instr = program.instructions[i];

        // Start new block at label
        if (instr.type == TACType::Label)
        {
            if (!currentBlock.instructions.empty())
            {
                cfg.blocks.push_back(currentBlock);
                currentBlock = BasicBlock();
                currentBlock.id = blockId++;
            }

            labelToBlock[instr.result] = currentBlock.id;
        }

        currentBlock.instructions.push_back(instr);

        // End block after jumps
        if (instr.type == TACType::Goto ||
            instr.type == TACType::IfGoto)
        {
            cfg.blocks.push_back(currentBlock);
            currentBlock = BasicBlock();
            currentBlock.id = blockId++;
        }
    }

    if (!currentBlock.instructions.empty())
        cfg.blocks.push_back(currentBlock);

    // -------- Step 2: Build Edges --------

    for (size_t i = 0; i < cfg.blocks.size(); ++i)
    {
        auto &block = cfg.blocks[i];
        if (block.instructions.empty())
            continue;

        auto &last = block.instructions.back();

        if (last.type == TACType::Goto)
        {
            block.successors.push_back(labelToBlock[last.arg2]);
        }
        else if (last.type == TACType::IfGoto)
        {
            block.successors.push_back(labelToBlock[last.arg2]);

            // fall-through
            if (i + 1 < cfg.blocks.size())
                block.successors.push_back(cfg.blocks[i + 1].id);
        }
        else
        {
            if (i + 1 < cfg.blocks.size())
                block.successors.push_back(cfg.blocks[i + 1].id);
        }
    }

    // -------- Step 3: Build Predecessors --------

    for (auto &block : cfg.blocks)
    {
        for (int succ : block.successors)
        {
            cfg.blocks[succ].predecessors.push_back(block.id);
        }
    }

    return cfg;
}