#include "../../include/frontend/SCCP.h"
#include <algorithm>
#include <cctype>

SCCP::SCCP(CFG &cfg) : cfg(cfg) {}

LatticeValue SCCP::getValue(const std::string &name)
{
    if (!name.empty() &&
        (std::isdigit(name[0]) ||
         (name[0] == '-' && name.size() > 1)))
    {
        return {LatticeState::CONSTANT, std::stoi(name)};
    }

    if (!values.count(name))
        return {}; // UNDEF

    return values[name];
}

LatticeValue SCCP::meet(LatticeValue a, LatticeValue b)
{
    if (a.state == LatticeState::UNDEF)
        return b;
    if (b.state == LatticeState::UNDEF)
        return a;

    if (a.state == LatticeState::CONSTANT &&
        b.state == LatticeState::CONSTANT &&
        a.constant == b.constant)
        return a;

    return {LatticeState::OVERDEFINED};
}

void SCCP::buildUseChains()
{
    useChain.clear();

    for (int bi = 0; bi < (int)cfg.blocks.size(); ++bi)
    {
        for (int ii = 0; ii < (int)cfg.blocks[bi].instructions.size(); ++ii)
        {
            auto &instr = cfg.blocks[bi].instructions[ii];

            // Record uses of variables
            auto recordUse = [&](const std::string &name)
            {
                if (!name.empty() && !std::isdigit(name[0]) &&
                    !(name[0] == '-' && name.size() > 1))
                {
                    useChain[name].push_back({bi, ii});
                }
            };

            if (instr.type == TACType::Binary)
            {
                recordUse(instr.arg1);
                recordUse(instr.arg2);
            }
            else if (instr.type == TACType::Assign)
            {
                recordUse(instr.arg1);
            }
            else if (instr.type == TACType::IfGoto)
            {
                recordUse(instr.arg1);
            }
            else if (instr.type == TACType::Phi)
            {
                for (auto &[arg, predId] : instr.phiArgs)
                {
                    recordUse(arg);
                }
            }
        }
    }
}

void SCCP::markEdgeExecutable(int from, int to)
{
    long long key = ((long long)from << 32) | (unsigned int)to;
    if (!executableEdges.count(key))
    {
        executableEdges.insert(key);
        edgeWorklist.push({from, to});
    }
}

LatticeValue SCCP::evaluatePhi(TACInstruction &instr, int blockId)
{
    // Key correctness property: only merge values from EXECUTABLE incoming edges
    LatticeValue result;
    bool first = true;

    for (auto &[arg, predId] : instr.phiArgs)
    {
        long long edgeKey = ((long long)predId << 32) | (unsigned int)blockId;
        if (!executableEdges.count(edgeKey))
            continue; // skip non-executable edges

        auto val = getValue(arg);
        if (first)
        {
            result = val;
            first = false;
        }
        else
        {
            result = meet(result, val);
        }
    }

    return result;
}

void SCCP::updateValue(const std::string &name, LatticeValue newVal)
{
    auto &old = values[name];
    if (old.state != newVal.state || old.constant != newVal.constant)
    {
        old = newVal;
        valueWorklist.push(name);
    }
}

void SCCP::visitInstruction(TACInstruction &instr, int blockId, int instrIdx)
{
    if (instr.type == TACType::Phi)
    {
        auto result = evaluatePhi(instr, blockId);
        updateValue(instr.result, result);
    }
    else if (instr.type == TACType::Assign)
    {
        auto val = getValue(instr.arg1);
        updateValue(instr.result, val);
    }
    else if (instr.type == TACType::Binary)
    {
        auto left = getValue(instr.arg1);
        auto right = getValue(instr.arg2);

        LatticeValue result;

        if (left.state == LatticeState::CONSTANT &&
            right.state == LatticeState::CONSTANT)
        {
            int v = 0;
            if (instr.op == "+")
                v = left.constant + right.constant;
            else if (instr.op == "-")
                v = left.constant - right.constant;
            else if (instr.op == "*")
                v = left.constant * right.constant;
            else if (instr.op == "/" && right.constant != 0)
                v = left.constant / right.constant;
            else if (instr.op == "<")
                v = (left.constant < right.constant) ? 1 : 0;
            else if (instr.op == ">")
                v = (left.constant > right.constant) ? 1 : 0;
            else if (instr.op == "<=")
                v = (left.constant <= right.constant) ? 1 : 0;
            else if (instr.op == ">=")
                v = (left.constant >= right.constant) ? 1 : 0;
            else if (instr.op == "==")
                v = (left.constant == right.constant) ? 1 : 0;
            else if (instr.op == "!=")
                v = (left.constant != right.constant) ? 1 : 0;

            result = {LatticeState::CONSTANT, v};
        }
        else if (left.state == LatticeState::OVERDEFINED ||
                 right.state == LatticeState::OVERDEFINED)
        {
            result = {LatticeState::OVERDEFINED};
        }
        else
        {
            result = {LatticeState::UNDEF};
        }

        updateValue(instr.result, result);
    }
    // IfGoto edge marking is handled by visitBlock after processing all instructions
}

void SCCP::visitBlock(int blockId)
{
    executableBlocks.insert(blockId);

    auto &block = cfg.blocks[blockId];

    for (int ii = 0; ii < (int)block.instructions.size(); ++ii)
    {
        visitInstruction(block.instructions[ii], blockId, ii);
    }

    // Handle control flow edges
    if (!block.instructions.empty())
    {
        auto &last = block.instructions.back();

        if (last.type == TACType::IfGoto)
        {
            auto cond = getValue(last.arg1);

            if (cond.state == LatticeState::CONSTANT)
            {
                if (cond.constant != 0)
                    markEdgeExecutable(blockId, block.successors[0]);
                else if (block.successors.size() > 1)
                    markEdgeExecutable(blockId, block.successors[1]);
            }
            else if (cond.state == LatticeState::OVERDEFINED)
            {
                for (int succ : block.successors)
                    markEdgeExecutable(blockId, succ);
            }
            // UNDEF: don't mark any edges executable yet
        }
        else if (last.type == TACType::Goto)
        {
            for (int succ : block.successors)
                markEdgeExecutable(blockId, succ);
        }
        else
        {
            // Normal fallthrough
            for (int succ : block.successors)
                markEdgeExecutable(blockId, succ);
        }
    }
}

void SCCP::run()
{
    // Build use-chains for targeted re-evaluation
    buildUseChains();

    // Seed: entry block is executable
    executableBlocks.insert(0);
    visitBlock(0);

    // Fixpoint loop with two worklists
    while (!edgeWorklist.empty() || !valueWorklist.empty())
    {
        // Process edge worklist
        while (!edgeWorklist.empty())
        {
            auto [from, to] = edgeWorklist.front();
            edgeWorklist.pop();

            // If target block hasn't been visited yet, visit all its instructions
            if (!executableBlocks.count(to))
            {
                visitBlock(to);
            }
            else
            {
                // Block already visited — but a new edge is now executable.
                // Re-evaluate phi instructions in the target block
                // (they may now see a new incoming value).
                for (int ii = 0; ii < (int)cfg.blocks[to].instructions.size(); ++ii)
                {
                    auto &instr = cfg.blocks[to].instructions[ii];
                    if (instr.type == TACType::Phi)
                    {
                        visitInstruction(instr, to, ii);
                    }
                    else
                    {
                        break; // phis are always at the top
                    }
                }
            }
        }

        // Process value worklist — targeted re-evaluation via use-chains
        while (!valueWorklist.empty())
        {
            std::string var = valueWorklist.front();
            valueWorklist.pop();

            if (useChain.count(var))
            {
                for (auto &[bi, ii] : useChain[var])
                {
                    if (executableBlocks.count(bi))
                    {
                        visitInstruction(cfg.blocks[bi].instructions[ii], bi, ii);
                    }
                }
            }
        }
    }

    // ==================== Rewrite Phase ====================
    for (auto &block : cfg.blocks)
    {
        // Remove unreachable blocks
        if (!executableBlocks.count(block.id))
        {
            block.instructions.clear();
            continue;
        }

        for (auto it = block.instructions.begin();
             it != block.instructions.end();)
        {
            auto &instr = *it;

            // -------- Rewrite Binary / Assign --------
            if (instr.type == TACType::Binary ||
                instr.type == TACType::Assign)
            {
                auto val = values[instr.result];

                if (val.state == LatticeState::CONSTANT)
                {
                    instr.type = TACType::Assign;
                    instr.arg1 = std::to_string(val.constant);
                    instr.op = "";
                    instr.arg2 = "";
                }
            }

            // -------- Rewrite Phi --------
            else if (instr.type == TACType::Phi)
            {
                auto val = values[instr.result];

                if (val.state == LatticeState::CONSTANT)
                {
                    instr.type = TACType::Assign;
                    instr.arg1 = std::to_string(val.constant);
                    instr.phiArgs.clear();
                }
            }

            // -------- Rewrite IfGoto --------
            else if (instr.type == TACType::IfGoto)
            {
                auto cond = getValue(instr.arg1);

                if (cond.state == LatticeState::CONSTANT)
                {
                    if (cond.constant != 0)
                    {
                        // Always true -> convert to Goto, remove fall-through edge
                        std::string target = instr.arg2;
                        instr.type = TACType::Goto;
                        instr.arg1 = "";
                        instr.arg2 = target;

                        // Keep only the taken successor (succs[0]), remove fall-through (succs[1])
                        if (block.successors.size() > 1)
                        {
                            int deadSucc = block.successors[1];
                            block.successors = {block.successors[0]};

                            // Remove this block from dead successor's predecessors
                            for (auto &b : cfg.blocks)
                            {
                                if (b.id == deadSucc)
                                {
                                    auto &preds = b.predecessors;
                                    preds.erase(std::remove(preds.begin(), preds.end(), block.id), preds.end());

                                    // Remove phi args coming from this block
                                    for (auto &phi : b.instructions)
                                    {
                                        if (phi.type == TACType::Phi)
                                        {
                                            auto &args = phi.phiArgs;
                                            args.erase(
                                                std::remove_if(args.begin(), args.end(),
                                                    [&](const std::pair<std::string, int> &p) {
                                                        return p.second == block.id;
                                                    }),
                                                args.end());
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    else
                    {
                        // Always false -> remove instruction, remove taken edge (succs[0])
                        if (block.successors.size() > 1)
                        {
                            int deadSucc = block.successors[0];
                            block.successors = {block.successors[1]};

                            // Remove this block from dead successor's predecessors
                            for (auto &b : cfg.blocks)
                            {
                                if (b.id == deadSucc)
                                {
                                    auto &preds = b.predecessors;
                                    preds.erase(std::remove(preds.begin(), preds.end(), block.id), preds.end());

                                    for (auto &phi : b.instructions)
                                    {
                                        if (phi.type == TACType::Phi)
                                        {
                                            auto &args = phi.phiArgs;
                                            args.erase(
                                                std::remove_if(args.begin(), args.end(),
                                                    [&](const std::pair<std::string, int> &p) {
                                                        return p.second == block.id;
                                                    }),
                                                args.end());
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                        it = block.instructions.erase(it);
                        continue;
                    }
                }
            }

            ++it;
        }
    }
}