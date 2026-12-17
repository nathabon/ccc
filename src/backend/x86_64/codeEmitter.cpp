#include <iostream>

#include "backend/x86_64/ast.hpp"
#include "backend/x86_64/codeEmitter.hpp"

namespace backend::x86_64 {

template <class T, class... Ts>
std::ostream& operator<<(std::ostream& out, const std::variant<T, Ts...>& v) {
    std::visit([&out](const auto& val) { out << val; }, v);
    return out;
}

std::ostream& operator<<(std::ostream& out, const AsmRegister& r) {
    const std::vector<std::string> names = {
        "ax", "bx", "cx", "dx", "si", "di",
        "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15",
        "rbp", "rsp"
    };
    
    std::string pre  = "";
    std::string base = names[(int)r.id];
    std::string post = "";
    if ((int)r.id < (int)RegId::r8) {
        switch (r.width)
        {
        case RegWidth::l:
            pre = "e";
            break;

        case RegWidth::q:
            pre = "r";
            break;

        case RegWidth::b:
            throw std::runtime_error("byte register not supported");
        
        default:
            break;
        }
    } else if ((int)r.id < (int)RegId::rbp) {
        switch (r.width)
        {
        case RegWidth::l:
            post = "d";
            break;

        case RegWidth::w:
            post = "w";
            break;

        case RegWidth::b:
            post = "b";
            break;
        
        default:
            break;
        }
    }

    out << pre << base << post;

    return out;
}


std::ostream& operator<<(std::ostream& out, const AsmImm& imm) {
    return out << imm.value;
}

std::ostream& operator<<(std::ostream& out, const AsmPseudo& p) {
    // throw std::runtime_error("pseudo-register '" + p.name + "' reached the emitter");
    return out << p.name;
}

std::ostream& operator<<(std::ostream& out, const AsmMem& m) {
    std::string size;
    switch (m.base.width)
    {
    case RegWidth::l: size = "dword"; break;
    case RegWidth::q: size = "qword"; break;
    
    default:
        break;
    }
    return out << size << " [" << m.base << "+" << m.offset << "]";
}

template <Streamable TInst, Streamable TArg>
std::string printInst(TInst inst, const TArg& a, std::string deb) {
    std::ostringstream out;
    out << deb << inst << " " << a;
    return out.str();
}

template <Streamable TInst, Streamable TArg1, Streamable TArg2>
std::string printInst(TInst inst, const TArg1& a, const TArg2& b, std::string deb) {
    std::ostringstream out;
    out << deb << inst << " " << a << ", " << b;
    return out.str();
}

template <Streamable TInst, Streamable TArg1, Streamable TArg2, Streamable TArg3>
std::string printInst(TInst inst, const TArg1& a, const TArg2& b, const TArg3& c, std::string deb) {
    std::ostringstream out;
    out << deb << inst << " " << a << ", " << b << ", " << c;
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

CodeEmitter& CodeEmitter::operator<<(const AsmRet&) {
    return add("    ", "ret");
}

CodeEmitter& CodeEmitter::operator<<(const AsmCdq&) {
    return add("    ", "cdq");
}

CodeEmitter& CodeEmitter::operator<<(const AsmCqo&) {
    return add("    ", "cqo");
}

CodeEmitter& CodeEmitter::operator<<(const AsmLabel& l) {
    return *this << l.name;
}


CodeEmitter& CodeEmitter::operator<<(const AsmRegister& r) {
    out_ << r;
    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmImm& imm) {
    return add("#", imm.value);
}

CodeEmitter& CodeEmitter::operator<<(const AsmMov& mov) {
    return add(printInst("mov", mov.dst, mov.src));
}

std::ostream& operator<<(std::ostream& out, const AsmUnaryOp& op) {
    const std::vector<std::string> names = {"neg", "not", "idiv", "inc", "dec"};

    return out << names[(int)op];
}

CodeEmitter& CodeEmitter::operator<<(const AsmUnary& u) {
    return add("    ", u.op, " ", u.src);
}

std::ostream& operator<<(std::ostream& out, const AsmBinaryOp& op) {
    const std::vector<std::string> names = {"add", "sub", "imul", "and", "or", "xor", "shl", "shr"};

    return out << names[(int)op];
}

CodeEmitter& CodeEmitter::operator<<(const AsmJump&) {
    throw std::runtime_error("AsmJump Not implemented");
    // return add(printInst(b.op, b.dst, b.src));
}

CodeEmitter& CodeEmitter::operator<<(const AsmJumpZero&) {
    throw std::runtime_error("AsmJumpZero Not implemented");
    // return add(printInst(b.op, b.dst, b.src));
}

CodeEmitter& CodeEmitter::operator<<(const AsmJumpNZero&) {
    throw std::runtime_error(" AsmJumpNZeroNot implemented");
    // return add(printInst(b.op, b.dst, b.src));
}

CodeEmitter& CodeEmitter::operator<<(const AsmBinary& b) {
    std::cerr << b.op << std::endl;
    // throw std::runtime_error(" AsmBinaryNot implemented");
    return add(printInst(b.op, b.dst, b.src));
}

// CodeEmitter* 


CodeEmitter& CodeEmitter::operator<<(const AsmInstruction& instruction) {
    return std::visit([this](const auto& inst) -> CodeEmitter& { return *this << inst; }, instruction);
}

CodeEmitter& CodeEmitter::operator<<(const AsmFunctionDefinition& func) {
    const std::string name = func.identifier == "main" ? "_main" : func.identifier;
    *this   << "global " << name << "\n\n"
            << "section .text\n\n"
            << name << ":\n";
    for (const AsmInstruction& instruction : func.instructions) {
        *this << instruction;
    }

    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmProgram& program) {
    for (const AsmFunctionDefinition& func : program.functions)
        *this << func;
    
    return *this;
}

}