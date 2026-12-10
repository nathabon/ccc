#include <iostream>

#include "backend/arm64/ast.hpp"
#include "backend/arm64/codeEmitter.hpp"


template <class... Ts>
std::ostream& operator<<(std::ostream& out, const std::variant<Ts...>& v) {
    std::visit([&out](const auto& val) { out << val; }, v);
    return out;
}

std::ostream& operator<<(std::ostream& out, const AsmRegister& r) {
    if (r.id == RegId::SP) return out << "sp";
    if (r.id == RegId::ZR) return out << (r.width == RegWidth::W ? "wzr" : "xzr");

    out << (r.width == RegWidth::W ? 'w' : 'x') << static_cast<int>(r.id);

    return out;
}

// todo: deal with mode
std::ostream& operator<<(std::ostream& out, const AsmMem& mem) {
    return out << '[' << mem.base << ", #" << mem.offset << ']'; 
}

std::ostream& operator<<(std::ostream& out, const AsmImm& imm) {
    return out << '#' << imm.value;
}

std::ostream& operator<<(std::ostream& out, const AsmPseudo& p) {
    // throw std::runtime_error("pseudo-register '" + p.name + "' reached the emitter");
    return out << p.name;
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
    return *this << '#' << imm.value;
}

CodeEmitter& CodeEmitter::operator<<(const AsmPseudo& p) {
    // throw std::runtime_error("pseudo-register '" + p.name + "' reached the emitter");
    return *this << p.name;
}

CodeEmitter& CodeEmitter::operator<<(const AsmMov& mov) {
    return *this << printInst("mov", mov.dst, mov.src) << "\n";
}

CodeEmitter& CodeEmitter::operator<<(const AsmLoad& load) {
    return *this << printInst("ldr", load.dst, load.src) << "\n";
}

CodeEmitter& CodeEmitter::operator<<(const AsmStore& store) {
    return *this << printInst("str", store.src, store.dst) << "\n";
}

CodeEmitter& CodeEmitter::operator<<(const AsmRet&) {
    return *this << "    ret\n";
}

CodeEmitter& CodeEmitter::operator<<(const AsmUnary& u) {
    switch (u.op)
    {
    case UnaryOp::Negate:
        return *this << "    neg " << u.dst << ", " << u.src << "\n";

    case UnaryOp::Bitwise:
        return *this << "    mvn " << u.dst << ", " << u.src << "\n";
    
    default:
        throw std::runtime_error("Unary operation not supported");
    }
}

CodeEmitter& CodeEmitter::operator<<(const AsmBinary& b) {
    switch (b.op)
    {
    case BinaryOp::Add:
        return *this << printInst("add", b.dst, b.lhs, b.rhs) << "\n";

    case BinaryOp::Subtract:
        return *this << printInst("sub", b.dst, b.lhs, b.rhs) << "\n";
    
    case BinaryOp::Multiply:
        return *this << printInst("mul", b.dst, b.lhs, b.rhs) << "\n";

    case BinaryOp::Divide:
        return *this << printInst("sdiv", b.dst, b.lhs, b.rhs) << "\n";

    // case BinaryOp::Remainder:
    //     *this << 
    //     return *this << printInst("mul", b.dst, b.lhs, b.rhs) << "\n";

    default:
        throw std::runtime_error("Binary operation not supported");
    }
}

CodeEmitter& CodeEmitter::operator<<(const AsmInstruction& instruction) {
    return std::visit([this](const auto& inst) -> CodeEmitter& { return *this << inst; }, instruction);
}

CodeEmitter& CodeEmitter::operator<<(const AsmFunctionDefinition& func) {
    const std::string name = symbolPrefix_ + func.identifier;
    *this   << "    .globl " << name << '\n'
            << "    .p2align 2\n"
            << name << ":\n";
    for (const AsmInstruction& instruction : func.instructions) {
        *this << instruction;
    }
    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmProgram& program) {
    *this << "    .text\n";
    for (const AsmFunctionDefinition& func : program.functions)
        *this << func;
    return *this;
}