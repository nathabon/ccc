#ifndef __ARM64__CODE_EMITTER__

#define __ARM64__CODE_EMITTER__


#include "backend/arm64/ast.hpp"


// MARK: Emitter


template <class T, class... Ts>
std::ostream& operator<<(std::ostream& out, const std::variant<T, Ts...>& v);

std::ostream& operator<<(std::ostream& out, const AsmRegister& r);
std::ostream& operator<<(std::ostream& out, const AsmImm& imm);
std::ostream& operator<<(std::ostream& out, const AsmPseudo& p);

std::string printInst(std::string inst, const _AsmReg& a, std::string deb = "    ");
std::string printInst(std::string inst, const _AsmReg& a, const _AsmReg& b, std::string deb = "    ");
std::string printInst(std::string inst, const _AsmReg& a, const _AsmReg& b, const _AsmReg& c, std::string deb = "    ");

class CodeEmitter {
private:
    std::ostream& out_;
    bool isMacOS;

    std::string symbolPrefix_;
    std::string labelPrefix_;

public:
    explicit CodeEmitter(std::ostream& out, bool isMacOS_ = true) : out_(out), isMacOS(isMacOS_), symbolPrefix_(isMacOS_ ? "_" : ""), labelPrefix_(isMacOS_ ? "L" : "L") {}

    template <class T>
    requires requires(std::ostream& o, const T& v) { o << v; }
    inline CodeEmitter& operator<<(const T& v) { out_ << v; return *this; }

    template <class... Ts>
    CodeEmitter& add(Ts&&... insts);

    // variants
    template <class T, class... Ts>
    CodeEmitter& operator<<(const std::variant<Ts...>& v);

    CodeEmitter& operator<<(const AsmRegister& r);
    CodeEmitter& operator<<(const AsmImm& imm);
    CodeEmitter& operator<<(const AsmPseudo& p);

    CodeEmitter& operator<<(const AsmRet&);

    CodeEmitter& operator<<(const AsmUnary& u);
    CodeEmitter& operator<<(const AsmBinary& u);

    CodeEmitter& operator<<(const AsmCmp& c);
    CodeEmitter& operator<<(const AsmLabel& l);
    CodeEmitter& operator<<(const AsmSetCond& b);
    CodeEmitter& operator<<(const AsmBranch& b);
    CodeEmitter& operator<<(const AsmCondBranch& b);
    CodeEmitter& operator<<(const AsmBranchZero& b);
    CodeEmitter& operator<<(const AsmBranchNZero& b);

    CodeEmitter& operator<<(const AsmMov& mov);
    CodeEmitter& operator<<(const AsmLoad& load);
    CodeEmitter& operator<<(const AsmStore& store);
    
    
    CodeEmitter& operator<<(const AsmInstruction& instruction);
    CodeEmitter& operator<<(const AsmFunctionDefinition& func);
    CodeEmitter& operator<<(const AsmProgram& program);
};

// TODO: function that does the 3

#endif