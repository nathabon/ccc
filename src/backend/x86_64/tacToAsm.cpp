#include <iostream>

#include "tac.hpp"
#include "backend/x86_64/ast.hpp"
#include "backend/x86_64/tacToAsm.hpp"

namespace backend::x86_64 {

AsmInstruction X86_64Lowering::push(const AsmInstruction& inst) {
    instructions_.push_back(inst);

    return inst;
}

AsmImm X86_64Lowering::fromTAC(const TacConstant& c) {
    return AsmImm(c.value);
} 

AsmPseudo X86_64Lowering::fromTAC(const TacVariable& v) {
    return AsmPseudo(v.name);
}

AsmOperand X86_64Lowering::fromTAC(const TacValue& v) {
    return std::visit([this](auto& value) -> AsmOperand { return fromTAC(value); }, v);
}

void X86_64Lowering::fromTAC(const TacReturn& ret) {
    std::cout << "here" << std::endl;
    AsmOperand op = fromTAC(ret.value);
    std::cout << "op get" << std::endl;
    push(AsmMov(AsmRegister(RegId::rax), op));
    push(AsmRet());
    std::cout << "pushed" << std::endl;
}

void X86_64Lowering::fromTAC(const TacUnary&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const BinaryOp&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacBinary&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacCopy&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacLabel&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacJump&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacJumpIfZero&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacJumpIfNotZero&) {
    throw std::runtime_error("Not implemented");
}

void X86_64Lowering::fromTAC(const TacInstruction& inst) {
    std::visit([this](const auto& n) -> void { fromTAC(n); }, inst);
}

void X86_64Lowering::fromTAC(const std::vector<TacInstruction>& insts) {
    for (const TacInstruction& inst : insts) fromTAC(inst);
}

AsmFunctionDefinition X86_64Lowering::fromTAC(const TacFunction& func) {
    instructions_.clear();
    fromTAC(func.instructions);
        
    return AsmFunctionDefinition(func.name, std::move(instructions_));
}

AsmProgram X86_64Lowering::fromTAC(const TacProgram& c) {
    std::vector<AsmFunctionDefinition> functions;
    functions.reserve(c.functions.size());
    for (const TacFunction& function : c.functions)
        functions.push_back(fromTAC(function));
    return AsmProgram(functions);
}

AsmProgram FromTAC(const TacProgram& p) {
    X86_64Lowering lower;

    return lower.fromTAC(p);
}

}