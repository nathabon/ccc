#include <iostream>
#include <utility>

#include "backend/arm64/ast.hpp"
#include "backend/arm64/codeEmitter.hpp"

namespace backend::arm64 {


template <class T, class... Ts>
std::ostream& operator<<(std::ostream& out, const std::variant<T, Ts...>& v) {
    std::visit([&out](const auto& val) { out << val; }, v);
    return out;
}

std::ostream& operator<<(std::ostream& out, const AsmRegister& r) {
    if (r.id == RegId::SP) return out << "sp";
    if (r.id == RegId::ZR) return out << (r.width == RegWidth::W ? "wzr" : "xzr");

    out << (r.width == RegWidth::W ? 'w' : 'x') << static_cast<int>(r.id);

    return out;
}

// todo: deal with offset mode
std::ostream& operator<<(std::ostream& out, const AsmMem& mem) {
    out << '[' << mem.base;
    switch (mem.mode)
    {
    case AddrMode::Offset:
        out << ", #" << mem.offset << ']';
        break;

    case AddrMode::PostIndex:
        out << ", #" << mem.offset << ']' << "!";
        break;

    case AddrMode::PreIndex:
        out << "], " << mem.offset;
        break;
    }
    
    return out;
}

std::ostream& operator<<(std::ostream& out, const AsmImm& imm) {
    return out << '#' << imm.value;
}

std::ostream& operator<<(std::ostream& out, const AsmPseudo& p) {
    throw std::runtime_error("pseudo-register '" + p.name + "' reached the emitter");
}

std::ostream& operator<<(std::ostream& out, const AsmMemOffset& mem) {
    return out << "[x29, #" << mem.offset << ']';
}

std::string printInst(std::string inst, const _AsmReg& a, std::string deb) {
    std::ostringstream out;
    out << deb << inst << " ";
    std::visit([&out](const auto& operand) { out << operand; }, a);
    return out.str();
}

std::string printInst(std::string inst, const _AsmReg& a, const _AsmReg& b, std::string deb) {
    std::ostringstream out;
    out << deb << inst << " ";
    std::visit([&out](const auto& operand) { out << operand; }, a);
    out << ", ";
    std::visit([&out](const auto& operand) { out << operand; }, b);
    return out.str();
}

std::string printInst(std::string inst, const _AsmReg& a, const _AsmReg& b, const _AsmReg& c, std::string deb) {
    std::ostringstream out;
    out << deb << inst << " ";
    std::visit([&out](const auto& operand) { out << operand; }, a);
    out << ", ";
    std::visit([&out](const auto& operand) { out << operand; }, b);
    out << ", ";
    std::visit([&out](const auto& operand) { out << operand; }, c);
    return out.str();
}


template <class... Ts>
CodeEmitter& CodeEmitter::add(Ts&&... insts) {
    ((*this << std::forward<Ts>(insts)), ...);
    return *this << "\n";
}

template <class T, class... Ts>
CodeEmitter& CodeEmitter::operator<<(const std::variant<Ts...>& v) {
    std::visit([this](const auto& val) { *this << val; }, v);
    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmRegister& r) {
    if (r.id == RegId::SP) return *this << "sp";
    if (r.id == RegId::ZR) return *this << (r.width == RegWidth::W ? "wzr" : "xzr");

    *this << (r.width == RegWidth::W ? 'w' : 'x') << static_cast<int>(r.id);

    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmImm& imm) {
    return add("#", imm.value);
}

CodeEmitter& CodeEmitter::operator<<(const AsmPseudo& p) {
    throw std::runtime_error("pseudo-register '" + p.name + "' reached the emitter");
    // return *this << p.name;
}

CodeEmitter& CodeEmitter::operator<<(const AsmMov& mov) {
    return add(printInst("mov", mov.dst, mov.src));
}

CodeEmitter& CodeEmitter::operator<<(const AsmLoad& load) {
    return add(printInst("ldr", load.dst, load.src));
}

CodeEmitter& CodeEmitter::operator<<(const AsmStore& store) {
    return add(printInst("str", store.src, store.dst));
}

CodeEmitter& CodeEmitter::operator<<(const AsmLoadPair& load) {
    return add(printInst("ldp", load.dst1, load.dst2, load.src));
}

CodeEmitter& CodeEmitter::operator<<(const AsmStorePair& store) {
    return add(printInst("stp", store.src1, store.src2, store.dst));
}

CodeEmitter& CodeEmitter::operator<<(const AsmRet&) {
    return add("    ", "ret");
}

CodeEmitter& CodeEmitter::operator<<(const AsmUnary& u) {
    switch (u.op)
    {
    case UnaryOp::Sub:
        return add(printInst("neg", u.dst, u.src));

    case UnaryOp::BitwiseNot:
        return add(printInst("mvn", u.dst, u.src));
    
    default:
        throw std::runtime_error("Unary operation not supported");
    }
}

std::string printInst(const BinaryOp& op) {
    switch (op)
    {
    case BinaryOp::BitwiseAnd: return "and";
    case BinaryOp::BitwiseOr:  return "orr";
    case BinaryOp::BitwiseXor: return "eor";
    case BinaryOp::Add:        return "add";
    case BinaryOp::Subtract:   return "sub";
    case BinaryOp::Multiply:   return "mul";
    case BinaryOp::Divide:     return "sdiv";
    case BinaryOp::ShiftLeft:  return "lsl";
    case BinaryOp::ShiftRight: return "lsr";
    
    default:
        throw std::runtime_error("Binary operation not supported");
    }
}

CodeEmitter& CodeEmitter::operator<<(const AsmBinary& b) {
    return add(printInst(printInst(b.op), b.dst, b.lhs, b.rhs));
}

CodeEmitter& CodeEmitter::operator<<(const AsmCmp& c) {
    return add(printInst("cmp", c.lhs, c.rhs));
}

CodeEmitter& CodeEmitter::operator<<(const AsmLabel& l) {
    return add("    ", labelPrefix_, l.name, ":");
}

CodeEmitter& CodeEmitter::operator<<(const AsmBranch& b) {
    return add("    ", "b ", labelPrefix_, b.target);
}

std::ostream& operator<<(std::ostream& out, const AsmCond& c) {
    switch (c)
    {
    case AsmCond::EQ: return out << "eq";
    case AsmCond::NE: return out << "ne";
    case AsmCond::LT: return out << "lt";
    case AsmCond::LE: return out << "le";
    case AsmCond::GT: return out << "gt";
    case AsmCond::GE: return out << "ge";
    
    default:
        throw std::runtime_error("Condition not supported");
    }
}


CodeEmitter& CodeEmitter::operator<<(const AsmSetCond& c) {
    return add("    ", "cset ", c.dst, ", ", c.cond);
}

CodeEmitter& CodeEmitter::operator<<(const AsmCondBranch& b) {
    return add("    ", "b.", b.cond, " ", labelPrefix_, b.target);
}

CodeEmitter& CodeEmitter::operator<<(const AsmBranchZero& b) {
    return add("    ", "cbz ", b.cond, ", ", labelPrefix_, b.target);
}

CodeEmitter& CodeEmitter::operator<<(const AsmBranchNZero& b) {
    return add("    ", "cbnz ", b.cond, ", ", labelPrefix_, b.target);
}

CodeEmitter& CodeEmitter::operator<<(const AsmCall& c) {
    return add("    ", "bl ", symbolPrefix_, c.target);
}


// CodeEmitter* 

CodeEmitter& CodeEmitter::operator<<(const AsmInstruction& instruction) {
    return std::visit([this](const auto& inst) -> CodeEmitter& { return *this << inst; }, instruction);
}

CodeEmitter& CodeEmitter::operator<<(const AsmFunctionDefinition& func) {
    const std::string name = symbolPrefix_ + func.identifier;
    *this   << "    .globl " << name << '\n'
            << "    .p2align 2\n";
    if (!isMacOS) {
        *this << ".type " << name << ", \%function\n";
    }
    *this   << name << ":\n";
    for (const AsmInstruction& instruction : func.instructions) {
        *this << instruction;
    }

    if (!isMacOS) *this << ".size main, .-main\n";

    *this << "\n\n";
    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmProgram& program) {
    *this << "    .text\n";
    for (const AsmFunctionDefinition& func : program.functions)
        *this << func;
    
    if (!isMacOS) *this << ".section .note.GNU-stack,\"\",\%progbits\n";
    return *this;
}

}