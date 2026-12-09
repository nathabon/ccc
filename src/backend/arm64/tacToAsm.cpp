#include <iostream>

#include "backend/arm64/ast.hpp"
#include "tac.hpp"
#include "backend/arm64/tacToAsm.hpp"

// MARK: ARM64Lowering

AsmImm ARM64Lowering::fromTAC(const TacConstant& c) {
    return AsmImm(c.value);
}

AsmPseudo ARM64Lowering::fromTAC(const TacVariable& v) {
    return AsmPseudo(v.name);
}

AsmOperand ARM64Lowering::fromTAC(const TacValue& v) {
    return std::visit(
        [this](const auto& n) -> AsmOperand { return fromTAC(n); },
        v);
}

void ARM64Lowering::fromTAC(const TacUnary& u) {
    instructions_.push_back(AsmInstruction(AsmUnary(u.op, fromTAC(u.dst), fromTAC(u.src))));
}

void ARM64Lowering::fromTAC(const TacBinary& b) {
    instructions_.push_back(AsmInstruction(AsmBinary(b.op, fromTAC(b.dst), fromTAC(b.src1), fromTAC(b.src2))));
}

void ARM64Lowering::fromTAC(const TacCopy& c) {
    instructions_.push_back(AsmInstruction(AsmMov{fromTAC(c.dst), fromTAC(c.src)}));
}

void ARM64Lowering::fromTAC(const TacReturn& ret) {
    AsmMov mov{ AsmRegister{ RegId::X0, RegWidth::W }, fromTAC(ret.value) };
    instructions_.push_back(AsmInstruction(mov));
    instructions_.push_back(AsmInstruction(AsmRet()));
}

void ARM64Lowering::fromTAC(const TacInstruction& inst) {
    std::visit([this](const auto& n) -> void { fromTAC(n); }, inst);
}

void ARM64Lowering::fromTAC(const std::vector<TacInstruction>& insts) {
    for (const TacInstruction& inst : insts) fromTAC(inst);
}

AsmFunctionDefinition ARM64Lowering::fromTAC(const TacFunction& func) {
    instructions_.clear();
    fromTAC(func.instructions);
        
    return AsmFunctionDefinition(func.name, std::move(instructions_));
}

AsmProgram ARM64Lowering::fromTAC(const TacProgram& c) {
    std::vector<AsmFunctionDefinition> functions;
    functions.reserve(c.functions.size());
    for (const TacFunction& function : c.functions)
        functions.push_back(fromTAC(function));
    return AsmProgram(functions);
}


// MARK: ARM64FromTAC

AsmProgram ARM64FromTAC(const TacProgram& p) {
    ARM64Lowering lower;

    return lower.fromTAC(p);
}

AsmRegister AsmPC = AsmRegister{RegId::SP};