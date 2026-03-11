# 🔧 SSA-Based Optimizing Compiler with Adaptive Pass Scheduling

**This is a Vibe coded project with basic understanding of theory required.**
A complete optimizing compiler built from scratch in **C++17** that transforms a simple imperative language into **SSA (Static Single Assignment)** form and applies advanced optimization passes. Features a novel **Adaptive Pass Manager** that dynamically schedules optimization passes using IR analysis and a feedback loop — outperforming traditional fixed-order pass pipelines.

---

## 📋 Table of Contents

- [Features](#-features)
- [Architecture](#-architecture)
- [Compiler Pipeline](#-compiler-pipeline)
- [Optimization Passes](#-optimization-passes)
- [Adaptive Pass Scheduling](#-adaptive-pass-scheduling)
- [Benchmark Results](#-benchmark-results)
- [Build & Run](#-build--run)
- [Project Structure](#-project-structure)
- [Tech Stack](#-tech-stack)

---

## ✨ Features

- **Full Compiler Frontend** — Lexer, Recursive Descent Parser, AST construction, and Semantic Analysis
- **Three-Address Code (TAC)** generation from AST
- **Control Flow Graph (CFG)** construction from TAC
- **Dominator Tree & Dominance Frontier** computation
- **SSA Form Conversion** with Phi function insertion and variable renaming
- **3 Optimization Passes** — SCCP, DCE, and CFG Simplification
- **Pass Manager Framework** — modular, extensible pass registration and execution
- **Adaptive Pass Manager** — heuristic-driven dynamic scheduling with feedback loop
- **Comparison Framework** — benchmarks Adaptive vs Fixed vs Reverse pass orderings across 10 programs

---

## 🏗 Architecture

```
Source Code
    │
    ▼
┌─────────┐    ┌──────────┐    ┌───────────────────┐    ┌──────────────┐
│  Lexer  │───▶│  Parser  │───▶│ Semantic Analyzer │───▶│ TAC Generator│
└─────────┘    └──────────┘    └───────────────────┘    └──────┬───────┘
                                                               │
                                                               ▼
                                                       ┌──────────────┐
                                                       │ CFG Builder  │
                                                       └──────┬───────┘
                                                               │
                                                               ▼
                                                      ┌────────────────┐
                                                      │ Dominator Tree │
                                                      └───────┬────────┘
                                                               │
                                                               ▼
                                                       ┌──────────────┐
                                                       │ SSA Builder  │
                                                       └──────┬───────┘
                                                               │
                                                               ▼
                                                  ┌─────────────────────┐
                                                  │ Optimization Passes │
                                                  │  (Adaptive / Fixed) │
                                                  └─────────────────────┘
```

---

## ⚙ Compiler Pipeline

| Stage | Component | Description |
|-------|-----------|-------------|
| 1 | **Lexer** | Tokenizes source code into a stream of tokens |
| 2 | **Parser** | Recursive descent parser builds an Abstract Syntax Tree (AST) |
| 3 | **Semantic Analyzer** | Type checking and scope validation |
| 4 | **TAC Generator** | Converts AST to Three-Address Code (intermediate representation) |
| 5 | **CFG Builder** | Constructs Control Flow Graph from TAC instructions |
| 6 | **Dominator Tree** | Computes dominators, immediate dominators, and dominance frontiers |
| 7 | **SSA Builder** | Inserts Phi functions and renames variables into SSA form |
| 8 | **Optimizer** | Applies optimization passes via the Pass Manager |

---

## 🚀 Optimization Passes

### Sparse Conditional Constant Propagation (SCCP)
- Performs **constant folding** for arithmetic expressions
- Resolves **constant branch conditions** and prunes unreachable edges
- Handles **Phi node resolution** when inputs become constant
- Uses a worklist-based lattice algorithm for efficient propagation

### Dead Code Elimination (DCE)
- Identifies and removes **unused variable definitions**
- Eliminates instructions whose results are never consumed
- Cleans up dead assignments left behind by SCCP

### CFG Simplification
- Removes **unreachable basic blocks**
- Eliminates **empty blocks** and redirects edges
- Merges **single-successor/single-predecessor** block pairs
- Simplifies **unconditional gotos** and removes redundant jumps

---

## 🧠 Adaptive Pass Scheduling

The key innovation of this project. Instead of running passes in a fixed order, the **Adaptive Pass Manager** dynamically decides which pass to run next based on the current state of the IR.

### How it works:

1. **IR Analysis** — The `IRAnalyzer` computes metrics on the current CFG:
   - Total instructions, blocks, binary ops, branches, phi nodes
   - Dead code ratio, constant density, phi density
   - Unreachable/empty block counts, goto counts

2. **Benefit Heuristics** — Each pass implements `estimateBenefit(IRMetrics)` returning a score (0.0–1.0):
   - **SCCP**: High benefit when binary ops, branches, and phi nodes are present
   - **DCE**: High benefit when dead code ratio is elevated
   - **CFG Simplification**: High benefit when unreachable/empty blocks or excessive gotos exist

3. **Feedback Loop** — After each pass:
   - Re-analyze the IR to get updated metrics
   - Re-rank all passes by their estimated benefit
   - Pick the highest-benefit pass to run next
   - Stop when no pass produces any change (fixpoint)

4. **Result** — The adaptive scheduler often matches or outperforms fixed orderings, and automatically adapts to different program characteristics.

---

## 📊 Benchmark Results

The framework compares **3 strategies** across **10 benchmarks**:

| Strategy | Description |
|----------|-------------|
| **Fixed (SCCP→DCE→CFG)** | Traditional forward pass ordering |
| **Reverse (CFG→DCE→SCCP)** | Reversed pass ordering |
| **Adaptive (feedback)** | Dynamic scheduling with heuristic feedback |

Benchmarks range from small constant-heavy programs to large-scale stress tests with deep nesting, wide branching, and mixed optimization opportunities (B1–B10).

---

## 🛠 Build & Run

### Prerequisites
- **C++17** compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- **CMake** 3.10+

### Build

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### Run

```bash
./compiler        # Linux/macOS
compiler.exe      # Windows
```

The executable runs all 10 benchmarks and prints a comparison table for each, showing pass runs, final instruction count, and execution time across all three scheduling strategies.

---

## 📁 Project Structure

```
compiler/
├── CMakeLists.txt
├── README.md
├── include/
│   └── frontend/
│       ├── AST.h                    # Abstract Syntax Tree nodes
│       ├── Token.h                  # Token definitions
│       ├── Lexer.h                  # Lexical analyzer
│       ├── Parser.h                 # Recursive descent parser
│       ├── SemanticAnalyzer.h       # Semantic analysis
│       ├── IR.h                     # Intermediate representation
│       ├── TACGenerator.h           # Three-Address Code generator
│       ├── CFG.h                    # Control Flow Graph structures
│       ├── CFGBuilder.h             # CFG construction
│       ├── Dominator.h              # Dominator tree computation
│       ├── SSABuilder.h             # SSA form conversion
│       ├── SCCP.h                   # Sparse Conditional Constant Propagation
│       ├── DCE.h                    # Dead Code Elimination
│       ├── CFGSimplification.h      # CFG simplification pass
│       ├── IRAnalyzer.h             # IR metrics analyzer
│       ├── PassManager.h            # Fixed-order pass manager
│       └── AdaptivePassManager.h    # Adaptive pass scheduler
└── src/
    ├── main.cpp                     # Entry point + benchmarks
    └── frontend/
        ├── Lexer.cpp
        ├── Parser.cpp
        ├── SemanticAnalyzer.cpp
        ├── TACGenerator.cpp
        ├── CFGBuilder.cpp
        ├── Dominator.cpp
        ├── SSABuilder.cpp
        ├── SCCP.cpp
        ├── DCE.cpp
        ├── CFGSimplification.cpp
        ├── IRAnalyzer.cpp
        ├── PassManager.cpp
        └── AdaptivePassManager.cpp
```

---

## 🧰 Tech Stack

- **Language:** C++17
- **Build System:** CMake
- **Paradigm:** Object-Oriented + Modular Pass Framework
- **Algorithms:** Dominator trees, SSA construction, lattice-based dataflow analysis, worklist algorithms

---

## 📄 License

This project is open source and available under the [MIT License](LICENSE).

---

<p align="center">
  Built with ❤️ by <a href="https://github.com/Adik-09">Aditya Kasture</a>
</p>
