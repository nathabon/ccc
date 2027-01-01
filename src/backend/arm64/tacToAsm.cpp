#include <iostream>

#include "tac.hpp"
#include "backend/target.hpp"
#include "backend/arm64/ast.hpp"
#include "backend/arm64/tacToAsm.hpp"

// MARK: ARM64Lowering

namespace backend::arm64 {

AsmCond ARM64Lowering::fromTAC(const BinaryOp& op) {
    switch (op)
    {
    case BinaryOp::Equal:         return AsmCond::EQ; 
    case BinaryOp::NotEqual:      return AsmCond::NE; 
    case BinaryOp::GreaterThan:   return AsmCond::GT; 
    case BinaryOp::LessThan:      return AsmCond::LT; 
    case BinaryOp::GeaterOrEqual: return AsmCond::GE; 
    case BinaryOp::LessOrEqual:   return AsmCond::LE;
    
    default:
        print(op);
        throw std::runtime_error("This binary operator not comparaison should not be here");
    }
}

AsmInstruction ARM64Lowering::push(const AsmInstruction& inst) {
    instructions_.push_back(inst);

    return inst;
}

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

void ARM64Lowering::fromTAC(const TacReturn& ret) {
    AsmMov mov{ AsmRegister{ RegId::X0, RegWidth::W }, fromTAC(ret.value) };
    push(mov);
    push(AsmRet());
}

void ARM64Lowering::fromTAC(const TacUnary& u) {
    push(AsmUnary(u.op, fromTAC(u.dst), fromTAC(u.src)));
}

// TODO: optimise with index rather than if
void ARM64Lowering::fromTAC(const TacBinary& b) {
    switch (b.op)
    {
    // Comparaisons
    case BinaryOp::And:
    case BinaryOp::Or:
    case BinaryOp::Equal:
    case BinaryOp::NotEqual:
    case BinaryOp::GreaterThan:
    case BinaryOp::LessThan:
    case BinaryOp::GeaterOrEqual:
    case BinaryOp::LessOrEqual:
        push(AsmCmp(fromTAC(b.left), fromTAC(b.right)));
        push(AsmSetCond(fromTAC(b.op), fromTAC(b.dst)));
        break;
    
    default:
       push(AsmBinary(b.op, fromTAC(b.dst), fromTAC(b.left), fromTAC(b.right)));
    }
}

void ARM64Lowering::fromTAC(const TacCopy& c) {
    push(AsmMov(fromTAC(c.dst), fromTAC(c.src)));
}


void ARM64Lowering::fromTAC(const TacLabel& l) {
    push(AsmLabel(l.name));
}

void ARM64Lowering::fromTAC(const TacJump& l) {
    push(AsmBranch(l.target));
}

void ARM64Lowering::fromTAC(const TacJumpIfZero& l) {
    push(AsmBranchZero(fromTAC(l.condition), l.target));
}

void ARM64Lowering::fromTAC(const TacJumpIfNotZero& l) {
    push(AsmBranchNZero(fromTAC(l.condition), l.target));
}

void ARM64Lowering::fromTAC(const TacFunctionCall& f) {
    int size = (int)f.args.size();
    std::vector<RegId> regs = {RegId::X0, RegId::X1, RegId::X2, RegId::X3, RegId::X4, RegId::X5, RegId::X6,RegId::X7};
    for (int i = 0; i < std::min(size, 8); i++) {
        push(AsmMov(AsmRegister(regs[i], RegWidth::W), fromTAC(f.args[i])));
    }

    const int slot = 4; // TODO: 8 on Linux
    for (int i = 8; i < size; i++) {
        push(AsmMov(AsmMem(SP, (i - 8) * 4), fromTAC(f.args[i])));
    }

    outgoingSize_ = std::max(outgoingSize_, std::max(0, size - 8) * slot);
    
    push(AsmCall(f.name));
    push(AsmMov(std::get<AsmPseudo>(fromTAC(f.dst)), AsmRegister(RegId::X0, RegWidth::W)));
}

void ARM64Lowering::fromTAC(const TacInstruction& inst) {
    std::visit([this](const auto& n) -> void { fromTAC(n); }, inst);
}

AsmFunctionDefinition ARM64Lowering::fromTAC(const TacFunctionDefinition& func) {
    instructions_.clear();
    outgoingSize_ = 0;

    int size = (int)func.params.size();
    std::vector<RegId> regs = {RegId::X0, RegId::X1, RegId::X2, RegId::X3, RegId::X4, RegId::X5, RegId::X6,RegId::X7};
    for (int i = 0; i < std::min(size, 8); i++) {
        push(AsmMov(AsmPseudo(func.params[i]), AsmRegister(regs[i], RegWidth::W)));
    }
    
    const int slot = 4; // TODO: 8 on Linux
    for (int i = 8; i < size; i++) {
        push(AsmMov(AsmPseudo(func.params[i]), AsmMemOffset{16 + (i - 8) * slot}));
    }

    for (const TacInstruction& inst : func.instructions) fromTAC(inst);
        
    return AsmFunctionDefinition(func.name, std::move(instructions_), 0, outgoingSize_);
}

AsmProgram ARM64Lowering::fromTAC(const TacProgram& c) {
    std::vector<AsmFunctionDefinition> functions;
    functions.reserve(c.functions.size());

    for (const TacFunctionDefinition& function : c.functions)
        functions.push_back(fromTAC(function));

    return AsmProgram(functions);
}


// MARK: FromTAC

AsmProgram FromTAC(const TacProgram& p) {
    ARM64Lowering lower;

    return lower.fromTAC(p);
}


}