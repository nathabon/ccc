#ifndef __X86_64_CODE_EMITTER__

#define __X86_64_CODE_EMITTER__

#include <iostream>

#include "backend/target.hpp"
#include "tac.hpp"
#include "backend/x86_64/ast.hpp"

namespace backend::x86_64 {

template <class T, class... Ts>
std::ostream& operator<<(std::ostream& out, const std::variant<T, Ts...>& v);

std::ostream& operator<<(std::ostream& out, const AsmRegister& r);
std::ostream& operator<<(std::ostream& out, const AsmImm& imm);
std::ostream& operator<<(std::ostream& out, const AsmPseudo& p);

template <typename T>
concept Streamable = requires(std::ostream& os, const T& val) {
    { os << val } -> std::convertible_to<std::ostream&>;
};

template <Streamable TInst, Streamable TArg>
std::string printInst(TInst inst, const TArg& a, std::string deb = "    ");

template <Streamable TInst, Streamable TArg1, Streamable TArg2>
std::string printInst(TInst inst, const TArg1& a, const TArg2& b, std::string deb = "    ");

template <Streamable TInst, Streamable TArg1, Streamable TArg2, Streamable TArg3>
std::string printInst(TInst inst, const TArg1& a, const TArg2& b, const TArg3& c, std::string deb = "    ");


class CodeEmitter {
private:
    std::ostream& out_;
    Target taget;


public:
    explicit CodeEmitter(std::ostream& out, Target taget_ = DEFAULT_TARGET) : out_(out), taget(taget_) {}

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
    CodeEmitter& operator<<(const AsmCdq&);
    CodeEmitter& operator<<(const AsmCqo&);

    CodeEmitter& operator<<(const AsmUnary& u);
    CodeEmitter& operator<<(const AsmBinary& u);

    // CodeEmitter& operator<<(const AsmCmp& c);
    CodeEmitter& operator<<(const AsmLabel& l);
    // CodeEmitter& operator<<(const AsmSetCond& b);
    CodeEmitter& operator<<(const AsmJump& j);
    // CodeEmitter& operator<<(const AsmCondJump& j);
    CodeEmitter& operator<<(const AsmJumpZero& j);
    CodeEmitter& operator<<(const AsmJumpNZero& j);

    CodeEmitter& operator<<(const AsmMov& mov);
    // CodeEmitter& operator<<(const AsmLoad& load);
    // CodeEmitter& operator<<(const AsmStore& store);
    
    
    CodeEmitter& operator<<(const AsmInstruction& instruction);
    CodeEmitter& operator<<(const AsmFunctionDefinition& func);
    CodeEmitter& operator<<(const AsmProgram& program);
};

}


#endif