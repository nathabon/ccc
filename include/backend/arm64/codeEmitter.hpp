#ifndef __ARM64__CODE_EMITTER__

#define __ARM64__CODE_EMITTER__


#include "backend/target.hpp"
#include "backend/arm64/ast.hpp"

namespace backend::arm64 {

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
    Target target;
    bool isMacOS;

    std::string symbolPrefix_;
    std::string labelPrefix_;

public:
    explicit CodeEmitter(std::ostream& out, const Target& target_ = DEFAULT_TARGET) : out_(out), target(target_), isMacOS(target_.os == OperatingSystem::MacOS), symbolPrefix_(target_.os == OperatingSystem::MacOS ? "_" : ""), labelPrefix_(target_.os == OperatingSystem::MacOS ? ".L" : "L") {
        if (target.arch != Architecture::ARM64) throw std::runtime_error("Invalid architecture for ARM64 emitter");
    }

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
    CodeEmitter& operator<<(const AsmCall& c);

    CodeEmitter& operator<<(const AsmMov& mov);
    CodeEmitter& operator<<(const AsmLoad& load);
    CodeEmitter& operator<<(const AsmStore& store);

    CodeEmitter& operator<<(const AsmLoadPair& load);
    CodeEmitter& operator<<(const AsmStorePair& store);
    
    CodeEmitter& operator<<(const AsmInstruction& instruction);
    CodeEmitter& operator<<(const AsmFunctionDefinition& func);
    CodeEmitter& operator<<(const AsmProgram& program);
};

}

#endif