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

AsmRegAll X86_64Lowering::fromTAC(const TacValue& v) {
    return std::visit([this](auto& value) -> AsmRegAll { return fromTAC(value); }, v);
}


void X86_64Lowering::fromTAC(const TacReturn& ret) {
    AsmRegAll op = fromTAC(ret.value);
    push(AsmMov(AsmRegister(RegId::rax), op));
    push(AsmRet());
}

AsmUnaryOp X86_64Lowering::fromTAC(const UnaryOp& op) {
    switch (op)
    {
    case UnaryOp::BitwiseNot: return AsmUnaryOp::BitwiseNot;
    case UnaryOp::Sub: return AsmUnaryOp::Negate;
    
    default:
        throw std::runtime_error("Unary op not supported");
    }
}

void X86_64Lowering::fromTAC(const TacUnary& u) {
    AsmPseudo dst = fromTAC(u.dst);
    push(AsmMov(dst, fromTAC(u.src)));
    push(AsmUnary{fromTAC(u.op), dst});
}

// TODO: do same for ARM64 
// 0 : None - 1 : AsmBinaryOP - 2 : Assign - 3 : Comp - 4 : AsmUnaryOp
constexpr int binaryOpCategory[] = { 
    1, 1, 1,             // BitwiseAnd, BitwiseOr, BitwiseXor,
    2, 2, 2,             // IBitwiseAnd, IBitwiseOr, IBitwiseXor,
    1, 1, 1, 4, 4, 1, 1, // Add, Subtract, Multiply, Divide, Remainder, ShiftLeft, ShiftRight,
    2, 2, 2, 2, 2, 2, 2, // IAdd, ISubtract, IMultiply, IDivide, IRemainder, IShiftLeft, IShiftRight,
    3, 3,                // And, Or,
    3, 3, 3, 3, 3, 3,    // Equal, NotEqual, GreaterThan, LessThan, GeaterOrEqual, LessOrEqual, Condition,
    3                    // Assign
};

const std::vector<std::variant<AsmBinaryOp, AsmUnaryOp, AsmCmpOp>> binaryOpSwitch = {
    AsmBinaryOp::BitwiseAnd, AsmBinaryOp::BitwiseOr, AsmBinaryOp::BitwiseXor,
    AsmBinaryOp::BitwiseAnd, AsmBinaryOp::BitwiseOr, AsmBinaryOp::BitwiseXor,
    AsmBinaryOp::Add, AsmBinaryOp::Sub, AsmBinaryOp::Imul, AsmUnaryOp::Idiv, AsmUnaryOp::Idiv, AsmBinaryOp::Shl, AsmBinaryOp::Shr,
    AsmBinaryOp::Add, AsmBinaryOp::Sub, AsmBinaryOp::Imul, AsmUnaryOp::Idiv, AsmUnaryOp::Idiv, AsmBinaryOp::Shl, AsmBinaryOp::Shr,
    AsmBinaryOp::Add, AsmBinaryOp::Add, // placeholders
    AsmCmpOp::Equal, AsmCmpOp::NotEqual, AsmCmpOp::Greater, AsmCmpOp::Less, AsmCmpOp::GreaterEqual, AsmCmpOp::LessEqual,
    AsmBinaryOp::Add,
};

AsmBinaryOp X86_64Lowering::fromTAC(const BinaryOp& op) {
    const auto index = static_cast<std::size_t>(op);
    if (index < binaryOpSwitch.size()) {
        if (const auto* b = std::get_if<AsmBinaryOp>(&binaryOpSwitch[index])) return *b;
    }
    throw std::runtime_error("This element is not an AsmBinaryOp or not implemented"); 
}


void X86_64Lowering::fromTAC(const TacBinary& b) {
    switch (binaryOpCategory[(int)b.op])
    {
    // AsmBinaryOp
    case 1:
    {
        // We want .dst = .left
        AsmPseudo dst = fromTAC(b.dst);

        // Move .left into .dst
        push(AsmMov(dst, fromTAC(b.left)));
        // Apply binary operation with right operand
        push(AsmBinary{fromTAC(b.op), dst, fromTAC(b.right)});
        break;
    }
    
    // Comparaison
    case 3:
        push(AsmCmp(fromTAC(b.left), fromTAC(b.right)));
        if (auto* op = std::get_if<AsmCmpOp>(&binaryOpSwitch[(int)(b.op)])) {
            AsmPseudo dst = fromTAC(b.dst);
            push(AsmMov(dst, AsmImm(0)));
            push(AsmSetCond(*op, dst));
        }
        std::cout << "here " << std::endl;
        break;

    // AsmUnaryOp
    case 4:
    {
        AsmRegister EAX{RegId::rax, RegWidth::l};
        AsmRegister ECX{RegId::rcx, RegWidth::l};

        push(AsmMov(EAX, fromTAC(b.left)));
        push(AsmCdq());
        push(AsmMov(ECX, fromTAC(b.right)));

        push(AsmUnary(AsmUnaryOp::Idiv, ECX));
        push(AsmMov(fromTAC(b.dst), b.op == BinaryOp::Divide ? EAX : ECX ));
        break;
    }
    
    default:
        throw std::runtime_error("BinaryOp not implemented");
    }
}

void X86_64Lowering::fromTAC(const TacCopy& c) {
    push(AsmMov(fromTAC(c.dst), fromTAC(c.src)));
}

void X86_64Lowering::fromTAC(const TacLabel& l) {
    push(AsmLabel(l.name));
}

void X86_64Lowering::fromTAC(const TacJump& j) {
    push(AsmJump(j.target));
}

// TODO: optimize !
void X86_64Lowering::fromTAC(const TacJumpIfZero& j) {
    push(AsmCmp(fromTAC(j.condition), AsmImm(0)));
    push(AsmJumpZero(fromTAC(j.condition), j.target));
}

// TODO: optimize !
void X86_64Lowering::fromTAC(const TacJumpIfNotZero& j) {
    push(AsmCmp(fromTAC(j.condition), AsmImm(0)));
    push(AsmJumpNZero(fromTAC(j.condition), j.target));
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