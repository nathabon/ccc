#ifndef __ARM64__CODE_EMITTER__

#define __ARM64__CODE_EMITTER__


#include "backend/arm64/ast.hpp"


// MARK: Emitter


template <class... Ts>
std::ostream& operator<<(std::ostream& out, const std::variant<Ts...>& v);

std::ostream& operator<<(std::ostream& out, const AsmRegister& r);
std::ostream& operator<<(std::ostream& out, const AsmImm& imm);
std::ostream& operator<<(std::ostream& out, const AsmPseudo& p);

std::string printInst(std::string inst, const _AsmReg& a, std::string deb = "    ");
std::string printInst(std::string inst, const _AsmReg& a, const _AsmReg& b, std::string deb = "    ");
std::string printInst(std::string inst, const _AsmReg& a, const _AsmReg& b, const _AsmReg& c, std::string deb = "    ");


class CodeEmitter {
private:
    std::ostream& out_;
    std::string symbolPrefix_;

public:
    explicit CodeEmitter(std::ostream& out, std::string symbolPrefix = "_") : out_(out), symbolPrefix_(std::move(symbolPrefix)) {}

    template <class T>
    requires requires(std::ostream& o, const T& v) { o << v; }
    inline CodeEmitter& operator<<(const T& v) { out_ << v; return *this; }

    // variants
    template <class... Ts>
    CodeEmitter& operator<<(const std::variant<Ts...>& v);

    CodeEmitter& operator<<(const AsmRegister& r);
    CodeEmitter& operator<<(const AsmImm& imm);
    CodeEmitter& operator<<(const AsmPseudo& p);
    CodeEmitter& operator<<(const AsmMov& mov);
    CodeEmitter& operator<<(const AsmLoad& load);
    CodeEmitter& operator<<(const AsmStore& store);
    CodeEmitter& operator<<(const AsmRet&);
    CodeEmitter& operator<<(const AsmUnary& u);
    CodeEmitter& operator<<(const AsmBinary& u);
    CodeEmitter& operator<<(const AsmInstruction& instruction);
    CodeEmitter& operator<<(const AsmFunctionDefinition& func);
    CodeEmitter& operator<<(const AsmProgram& program);
};

// TODO: function that does the 3

#endif