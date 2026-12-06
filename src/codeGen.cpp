#include <iostream>

#include "codeGen.hpp"
#include "parser.hpp"


// MARK: C AST to Assembly AST
// TODO: change to class
AsmImm AsmFromC(const Constant& c) {
    return { c.value };
}

AsmOperand AsmFromC(const Expr& exp) {
    return std::visit(
        [](const auto& n) -> AsmOperand { return AsmFromC(n); },
        exp.node);
}

std::vector<AsmInstruction> AsmFromC(const Return& ret) {
    AsmMov mov{ AsmRegister{ RegId::X0, RegWidth::W }, AsmFromC(ret.value) };
    return { AsmInstruction{ mov }, AsmInstruction{ AsmRet{} } };
}

std::vector<AsmInstruction> AsmFromC(const Stmt& stmt) {
    return std::visit(
        [](const auto& n) -> std::vector<AsmInstruction> { return AsmFromC(n); },
        stmt.node);
}

AsmFunctionDefinition AsmFromC(const Function& func) {
    return { func.name, AsmFromC(func.body) };
}

AsmProgram AsmFromC(const Program& c) {
    std::vector<AsmFunctionDefinition> functions = {AsmFromC(c.function)};
    return {functions};
}



// MARK: Emitter
std::ostream& operator<<(std::ostream& out, const AsmRegister& r) {
    if (r.id == RegId::SP) return out << "sp";
    if (r.id == RegId::ZR) return out << (r.width == RegWidth::W ? "wzr" : "xzr");

    return out << (r.width == RegWidth::W ? 'w' : 'x') << static_cast<int>(r.id);
}

std::ostream& operator<<(std::ostream& out, const AsmImm& imm) {
    return out << '#' << imm.value;
}

std::ostream& operator<<(std::ostream& out, const AsmPseudo& pseudo) {
    return out << pseudo.name;
}


template <class... Ts>
CodeEmitter& CodeEmitter::operator<<(const std::variant<Ts...>& v) {
    std::visit([this](const auto& val) { *this << val; }, v);
    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmPseudo& p) {
        throw std::logic_error("pseudo-register '" + p.name + "' reached the emitter");
    }

CodeEmitter& CodeEmitter::operator<<(const AsmMov& mov) {
    return *this << "    mov " << mov.dst << ", " << mov.src << '\n';
}

CodeEmitter& CodeEmitter::operator<<(const AsmRet&) {
    return *this << "    ret\n";
}

CodeEmitter& CodeEmitter::operator<<(const AsmInstruction& instruction) {
    return *this << instruction.inst;
}

CodeEmitter& CodeEmitter::operator<<(const AsmFunctionDefinition& func) {
    const std::string name = symbolPrefix_ + func.identifier;
    *this   << "    .globl " << name << '\n'
            << "    .p2align 2\n"
            << name << ":\n";
    for (const AsmInstruction& instruction : func.instructions)
        *this << instruction;
    return *this;
}

CodeEmitter& CodeEmitter::operator<<(const AsmProgram& program) {
    *this << "    .text\n";
    for (const AsmFunctionDefinition& func : program.functions)
        *this << func;
    return *this;
}