# Minimum CMake version required
cmake_minimum_required(VERSION 3.10)

# Name of your research project
project(Compiler)

# We are using modern C++ features (std::unique_ptr, etc.)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Tell the compiler where to find the .h files
include_directories(include)

# Define all the .cpp files that need to be compiled
set(SOURCES
    src/main.cpp
    src/frontend/Lexer.cpp
    src/frontend/Parser.cpp
    src/frontend/SemanticAnalyzer.cpp
    src/frontend/TACGenerator.cpp
    src/frontend/CFGBuilder.cpp
    src/frontend/Dominator.cpp
    src/frontend/SSABuilder.cpp
    src/frontend/SCCP.cpp
    src/frontend/DCE.cpp
    src/frontend/CFGSimplification.cpp
    src/frontend/PassManager.cpp
    src/frontend/IRAnalyzer.cpp
    src/frontend/AdaptivePassManager.cpp
)

# Create the final compiler executable named 'compiler'
add_executable(compiler ${SOURCES})