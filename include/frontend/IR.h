#pragma once
#include <string>
#include <vector>
#include <utility>

enum class TACType
{
    Assign,
    Binary,
    IfGoto,
    Goto,
    Label,
    Phi
};

struct TACInstruction
{
    TACType type;

    std::string result;
    std::string arg1;
    std::string op;
    std::string arg2;

    // Each phi arg is (value, predecessor block ID)
    std::vector<std::pair<std::string, int>> phiArgs;
};

class TACProgram
{
public:
    std::vector<TACInstruction> instructions;

    void add(TACType type,
             const std::string &result = "",
             const std::string &arg1 = "",
             const std::string &op = "",
             const std::string &arg2 = "")
    {
        instructions.push_back({type, result, arg1, op, arg2});
    }

    void addPhi(const std::string &result)
    {
        TACInstruction instr;
        instr.type = TACType::Phi;
        instr.result = result;
        instructions.push_back(instr);
    }
};