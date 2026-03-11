#include <iostream>
#include <iomanip>
#include <functional>
#include "../include/frontend/Lexer.h"
#include "../include/frontend/Parser.h"
#include "../include/frontend/SemanticAnalyzer.h"
#include "../include/frontend/TACGenerator.h"
#include "../include/frontend/CFGBuilder.h"
#include "../include/frontend/Dominator.h"
#include "../include/frontend/SSABuilder.h"
#include "../include/frontend/SCCP.h"
#include "../include/frontend/DCE.h"
#include "../include/frontend/CFGSimplification.h"
#include "../include/frontend/PassManager.h"
#include "../include/frontend/AdaptivePassManager.h"
#include "../include/frontend/IRAnalyzer.h"

// ==================== Pass Wrappers with Benefit Heuristics ====================

class SCCPPass : public Pass
{
public:
    std::string name() const override { return "SCCP"; }

    double estimateBenefit(const IRMetrics &m) const override
    {
        // No benefit if there's nothing SCCP can act on
        if (m.binaryOps == 0 && m.branchCount == 0 && m.phiCount == 0)
            return 0.0;

        double score = 0.0;

        // More binary ops = more folding opportunities
        if (m.totalInstructions > 0)
            score += 0.4 * ((double)m.binaryOps / m.totalInstructions);

        // Branches present = potential for edge pruning
        if (m.branchCount > 0)
            score += 0.3;

        // Phi nodes present = potential for phi resolution
        if (m.phiCount > 0)
            score += 0.2;

        // Bonus if constant density is low (room to improve)
        if (m.binaryOps > 0)
            score += 0.1 * (1.0 - m.constantDensity);

        return std::min(score, 1.0);
    }

    bool run(CFG &cfg) override
    {
        // Snapshot instruction state before
        auto snapshot = [&]() {
            std::vector<std::vector<std::string>> state;
            for (auto &b : cfg.blocks) {
                std::vector<std::string> block;
                for (auto &i : b.instructions)
                    block.push_back(i.result + i.arg1 + i.op + i.arg2 +
                                    std::to_string((int)i.type));
                state.push_back(block);
            }
            return state;
        };

        auto before = snapshot();
        SCCP sccp(cfg);
        sccp.run();
        auto after = snapshot();

        return before != after;
    }
};

class DCEPass : public Pass
{
public:
    std::string name() const override { return "DCE"; }

    double estimateBenefit(const IRMetrics &m) const override
    {
        // High benefit when: high dead code ratio
        double score = 0.0;

        // Dead code ratio is the primary signal
        score += 0.7 * m.deadCodeRatio;

        // Constant assignments often produce dead original defs
        score += 0.2 * m.constantDensity;

        // Phi nodes that might be dead
        if (m.totalInstructions > 0)
            score += 0.1 * m.phiDensity;

        return std::min(score, 1.0);
    }

    bool run(CFG &cfg) override
    {
        int before = 0;
        for (auto &b : cfg.blocks)
            before += (int)b.instructions.size();

        DeadCodeElimination dce;
        dce.run(cfg);

        int after = 0;
        for (auto &b : cfg.blocks)
            after += (int)b.instructions.size();

        return after < before;
    }
};

class CFGSimplificationPass : public Pass
{
public:
    std::string name() const override { return "CFG Simplification"; }

    double estimateBenefit(const IRMetrics &m) const override
    {
        // High benefit when: unreachable/empty blocks, or many gotos (merge candidates)
        double score = 0.0;

        // Unreachable blocks can be removed
        if (m.totalBlocks > 0)
            score += 0.4 * ((double)m.unreachableBlocks / m.totalBlocks);

        // Empty blocks can be eliminated
        if (m.totalBlocks > 0)
            score += 0.3 * ((double)m.emptyBlocks / m.totalBlocks);

        // Gotos indicate potential merge candidates
        if (m.totalInstructions > 0)
            score += 0.3 * ((double)m.gotoCount / m.totalInstructions);

        return std::min(score, 1.0);
    }

    bool run(CFG &cfg) override
    {
        CFGSimplification simplify;
        return simplify.run(cfg);
    }
};

// ==================== Helper: Build SSA-ready CFG from source ====================

struct CompilerResult
{
    CFG cfg;
    bool success;
};

CompilerResult compileToSSA(const std::string &source, bool quiet = false)
{
    CompilerResult result;
    result.success = false;

    try
    {
        Lexer lexer(source);
        Parser parser(lexer);
        auto program = parser.parseProgram();

        SemanticAnalyzer analyzer;
        analyzer.analyze(program);

        TACGenerator generator;
        auto tac = generator.generate(program);

        CFGBuilder builder;
        result.cfg = builder.build(tac);

        DominatorTree dom;
        dom.compute(result.cfg);
        dom.computeImmediateDominators(result.cfg);
        dom.computeDominanceFrontier(result.cfg);

        SSABuilder ssa;
        ssa.insertPhiFunctions(result.cfg);
        ssa.renameVariables(result.cfg);

        result.success = true;

        if (!quiet)
            std::cout << "[Frontend] Compiled to SSA ("
                      << result.cfg.blocks.size() << " blocks, "
                      << IRAnalyzer::analyze(result.cfg).totalInstructions
                      << " instructions)\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "Compilation Error: " << e.what() << "\n";
    }

    return result;
}

// ==================== Helper: Clone a CFG (deep copy) ====================

CFG cloneCFG(const CFG &src)
{
    CFG copy;
    copy.blocks = src.blocks; // BasicBlock is value type, so this is a deep copy
    copy.dominators = src.dominators;
    copy.idom = src.idom;
    copy.domTree = src.domTree;
    copy.dominanceFrontier = src.dominanceFrontier;
    return copy;
}

// ==================== Comparison Framework ====================

struct StrategyResult
{
    std::string name;
    int passesRun;
    int finalInstrs;
    double totalMs;
};

void printComparisonTable(const std::string &programName,
                          const std::vector<StrategyResult> &results)
{
    std::cout << "\n+============================================================+\n";
    std::cout << "| Comparison: " << std::left << std::setw(45) << programName << "|\n";
    std::cout << "+-----------------------------+------+--------+-----------+\n";
    std::cout << "| Strategy                    | Runs | Instrs | Time (ms) |\n";
    std::cout << "+-----------------------------+------+--------+-----------+\n";

    for (auto &r : results)
    {
        std::cout << "| " << std::left << std::setw(28) << r.name
                  << "| " << std::setw(5) << r.passesRun
                  << "| " << std::setw(7) << r.finalInstrs
                  << "| " << std::setw(10) << std::fixed << std::setprecision(3) << r.totalMs
                  << "|\n";
    }
    std::cout << "+-----------------------------+------+--------+-----------+\n";
}

void runComparison(const std::string &programName, const std::string &source)
{
    std::cout << "\n####################################################################\n";
    std::cout << "## Benchmark: " << programName << "\n";
    std::cout << "####################################################################\n";

    auto compiled = compileToSSA(source, false);
    if (!compiled.success)
        return;

    std::vector<StrategyResult> results;

    // ---- Strategy 1: Fixed order (SCCP -> DCE -> CFG Simplify) ----
    {
        CFG cfg = cloneCFG(compiled.cfg);
        PassManager pm;
        pm.registerPass(std::make_unique<SCCPPass>());
        pm.registerPass(std::make_unique<DCEPass>());
        pm.registerPass(std::make_unique<CFGSimplificationPass>());
        pm.runAll(cfg, false);

        double totalMs = 0;
        for (auto &s : pm.getStats())
            totalMs += s.elapsedMs;

        int finalInstrs = 0;
        for (auto &b : cfg.blocks)
            finalInstrs += (int)b.instructions.size();

        results.push_back({"Fixed (SCCP->DCE->CFG)", 3, finalInstrs, totalMs});
    }

    // ---- Strategy 2: Reverse order (CFG Simplify -> DCE -> SCCP) ----
    {
        CFG cfg = cloneCFG(compiled.cfg);
        PassManager pm;
        pm.registerPass(std::make_unique<CFGSimplificationPass>());
        pm.registerPass(std::make_unique<DCEPass>());
        pm.registerPass(std::make_unique<SCCPPass>());
        pm.runAll(cfg, false);

        double totalMs = 0;
        for (auto &s : pm.getStats())
            totalMs += s.elapsedMs;

        int finalInstrs = 0;
        for (auto &b : cfg.blocks)
            finalInstrs += (int)b.instructions.size();

        results.push_back({"Reverse (CFG->DCE->SCCP)", 3, finalInstrs, totalMs});
    }

    // ---- Strategy 3: Adaptive scheduling ----
    {
        CFG cfg = cloneCFG(compiled.cfg);
        AdaptivePassManager apm;
        apm.registerPass(std::make_unique<SCCPPass>());
        apm.registerPass(std::make_unique<DCEPass>());
        apm.registerPass(std::make_unique<CFGSimplificationPass>());

        std::cout << "\n--- Adaptive Scheduling Trace ---\n";
        apm.run(cfg, true);
        apm.printTrace();

        int finalInstrs = 0;
        for (auto &b : cfg.blocks)
            finalInstrs += (int)b.instructions.size();

        results.push_back({"Adaptive (feedback)", apm.getTotalPassesRun(),
                           finalInstrs, apm.getTotalTimeMs()});
    }

    printComparisonTable(programName, results);
}

// ==================== Main ====================

int main()
{
    std::cout << "====================================================================\n";
    std::cout << "  Adaptive Pass Scheduling — Comparison Framework (10 Benchmarks)\n";
    std::cout << "====================================================================\n";

    // ==================== Small Benchmarks (6) ====================

    // B1: Constant-heavy — SCCP folds arithmetic and resolves branch
    runComparison(
        "B1-Constant-Heavy",
        "int x = 5 + 10 * 2; "
        "if (x) { x = x - 1; }");

    // B2: Dead code only — no branches/binary ops, just unused variables
    runComparison(
        "B2-Dead-Code-Heavy",
        "int a = 1; int b = 2; int c = a + b; "
        "int d = 10; int e = 20; int f = d + e;");

    // B3: Nested branches with constant conditions
    runComparison(
        "B3-Branch-Heavy",
        "int x = 1; "
        "if (x) { int y = 2; if (y) { int z = 3; } }");

    // B4: Chained constant propagation through 5 variables
    runComparison(
        "B4-Chained-Dependencies",
        "int a = 2; int b = a + 3; int c = b + 4; "
        "int d = c + 5; int e = d + 6;");

    // B5: Diamond CFG — if/else with different constants
    runComparison(
        "B5-Diamond-CFG",
        "int x = 1; int y = 0; "
        "if (x) { y = 10; } else { y = 20; }");

    // B6: Mixed small — constants + dead code + branch
    runComparison(
        "B6-Mixed-Small",
        "int a = 5; int b = 10; int c = a + b; "
        "int dead = 99; "
        "if (c) { int d = c - 1; }");

    // ==================== Large Benchmarks (4) ====================

    // B7: Large arithmetic chain — 25 binary ops, all foldable to constants
    //     Tests SCCP's ability to propagate through long chains at scale
    runComparison(
        "B7-Large-Arithmetic",
        "int a = 1; int b = 2; int c = 3; int d = 4; int e = 5; "
        "int f = a + b; int g = c + d; int h = e + f; int i = g + h; int j = i + a; "
        "int k = j + b; int l = k + c; int m = l + d; int n = m + e; int o = n + f; "
        "int p = o + g; int q = p + h; int r = q + i; int s = r + j; int t = s + k; "
        "int u = t + l; int v = u + m; int w = v + n; int x = w + o; int y = x + p; "
        "int z = y + q; "
        "int r1 = z + r; int r2 = r1 + s; int r3 = r2 + t; int r4 = r3 + u;");

    // B8: Deep nesting — 3-level nested ifs with constant conditions
    //     Tests SCCP branch resolution + CFG simplification at depth
    runComparison(
        "B8-Deep-Nesting",
        "int a = 1; int b = 2; int c = 3; int d = 4; int e = 5; "
        "int f = a + b; int g = c * d; int h = e + f; "
        "if (a) { "
        "  int i = 10; int j = 20; int k = i + j; int l = k + g; int m = l + h; "
        "  int n = m + f; int o = n + 1; "
        "  if (b) { "
        "    int p = 30; int q = 40; int r = p + q; int s = r + k; int t = s + l; "
        "    int u = t + m; int v = u + 2; "
        "    if (c) { "
        "      int w = 50; int x = 60; int y = w + x; int z = y + r; "
        "      int aa = z + s; int ab = aa + t; int ac = ab + u; "
        "    } "
        "  } "
        "}");

    // B9: Wide branching — 4 sequential if-blocks, testing multiple independent
    //     branch resolutions. b and d are 0, so those blocks are dead.
    runComparison(
        "B9-Wide-Branching",
        "int a = 1; int b = 0; int c = 1; int d = 0; "
        "int e = a + 10; int f = e + 20; int g = f + 5; "
        "if (a) { int h = 100; int i = h + f; int j = i + e; int k = j + g; int l = k + 1; } "
        "if (b) { int m = 200; int n = m + f; int o = n + e; int p = o + g; int q = p + 2; } "
        "if (c) { int r = 300; int s = r + f; int t = s + e; int u = t + g; int v = u + 3; } "
        "if (d) { int w = 400; int x = w + f; int y = x + e; int z = y + g; int aa = z + 4; }");

    // B10: Full pipeline stress — constants + dead code + branches combined at scale
    //      Exercises all three passes with realistic optimization opportunities
    runComparison(
        "B10-Full-Pipeline",
        "int a = 3; int b = 7; int c = a + b; int d = c * 2; int e = d + 1; "
        "int dead1 = 99; int dead2 = 88; int dead3 = dead1 + dead2; "
        "int f = e + a; int g = f + b; int h = g + c; "
        "if (d) { "
        "  int i = h + 10; int j = i + 20; int k = j + d; "
        "  int l = k + e; int m = l + f; "
        "  if (e) { "
        "    int n = m + 30; int o = n + 40; int p = o + g; "
        "    int dead4 = 77; int dead5 = 66; int dead6 = dead4 + dead5; "
        "  } "
        "} "
        "int q = h + 5; int r = q + 6; int s = r + 7; "
        "int dead7 = 55; int dead8 = dead7 + 44; "
        "int t = s + a; int u = t + b; "
        "if (a) { int v = u + 100; int w = v + 200; }");

    std::cout << "\n====================================================================\n";
    std::cout << "  All benchmarks complete.\n";
    std::cout << "====================================================================\n";

    return 0;
}