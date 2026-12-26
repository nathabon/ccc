#ifndef __X86_64_AST__

#define __X86_64_AST__

#include <iostream>

#include "tac.hpp"

namespace backend::x86_64 {

// byte, word, long, quadword
enum class RegWidth { b, w, l, q };

enum class RegId {
    rax, rbx, rcx, rdx, rsi, rdi,
    r8, r9, r10, r11, r12, r13, r14, r15,
    rbp, rsp,
};

struct AsmRegister {
    RegId id;
    RegWidth width = RegWidth::l;
};

struct AsmImm {
    int64_t value;
};

struct AsmPseudo {
    std::string name;
};

enum class AddrMode { Offset, PreIndex, PostIndex };

struct AsmMem {
    AsmRegister base;
    int64_t offset = 0;
    AddrMode mode = AddrMode::Offset;
};

using AsmRegImm = std::variant<AsmPseudo, AsmRegister, AsmImm>;
using AsmRegAll = std::variant<AsmPseudo, AsmRegister, AsmImm, AsmMem>;
using AsmRegMem = std::variant<AsmPseudo, AsmRegister, AsmMem>;


// Instructions
// Instructions

struct AsmMov { AsmRegMem dst; AsmRegAll src; bool zeroExtend = false; };

struct AsmRet { };

struct AsmCdq { };
struct AsmCqo { };

// Unary instructions
enum class AsmUnaryOp {
    Negate, BitwiseNot, Idiv, Increment, Decrement
};

struct AsmUnary { AsmUnaryOp op; AsmRegMem src; };

// Binary instructions
enum class AsmBinaryOp {
    Add, Sub, Imul,
    BitwiseAnd, BitwiseOr, BitwiseXor,
    Shl, Shr,
};

struct AsmBinary {
    AsmBinaryOp op;
    AsmRegMem dst;
    AsmRegAll src;
};

struct AsmCmp {
    AsmRegAll lhs;
    AsmRegAll rhs;
};

struct AsmTest {
    AsmRegAll lhs;
    AsmRegAll rhs;
};


enum class AsmCmpOp { Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual };

struct AsmSetCond {
    AsmCmpOp cmp;
    AsmRegAll dst;
};

struct AsmLabel { std::string name; };
struct AsmJump { std::string target; };
struct AsmJumpZero { 
    AsmRegAll cond;
    std::string target; 
};
struct AsmJumpNZero { 
    AsmRegAll cond;
    std::string target; 
};

struct AsmCondJump {
    AsmCmpOp cmp;
    std::string target;
};

using AsmInstruction = std::variant<
    AsmRet, AsmCdq, AsmCqo,
    AsmUnary, AsmBinary,
    AsmCmp, AsmSetCond,
    AsmLabel, AsmJump, AsmJumpZero, AsmJumpNZero, //AsmCondJump, AsmCall,
    AsmMov
>;


struct AsmFunctionDefinition {
    std::string identifier;
    std::vector<AsmInstruction> instructions;
    int stackSize = 0;
};

struct AsmProgram {
    std::vector<AsmFunctionDefinition> functions;
};


}

#endif