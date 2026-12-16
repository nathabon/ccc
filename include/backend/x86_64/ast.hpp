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

using AsmLoc = std::variant<AsmRegister, AsmPseudo>;             // Can write
using AsmOperand = std::variant<AsmRegister, AsmPseudo, AsmImm>; // Can read
using _AsmReg = std::variant<AsmRegister, AsmPseudo, AsmImm, AsmMem, AsmLoc, AsmOperand>;


// Instructions
struct AsmMov      { AsmRegister dst; AsmOperand src; };                   // mov
struct AsmRet      { };       

enum class AsmUnaryOp { Negate, Idiv, Increment, Decrement };
struct AsmUnary       { AsmUnaryOp op; _AsmReg src; };       // neg, idiv, inc, dec

enum class AsmBinaryOp { Add, Sub, Imul, And, Or, Xor, Shl, Shr };
struct AsmBinary       { AsmBinaryOp op; AsmLoc dst; _AsmReg src; };


struct AsmLabel { std::string name; };
struct AsmJump  { std::string target; };                       // jmp
// struct AsmCondJump  { AsmCond cond; std::string target; };     // jcc
struct AsmJumpZero  { _AsmReg cond; std::string target; }; // je / jz
struct AsmJumpNZero { _AsmReg cond; std::string target; }; // jne / jnz


using AsmInstruction = std::variant<
    AsmRet,
    AsmUnary, AsmBinary,
    // AsmCmp, AsmSetCond,
    AsmLabel, //AsmBranch, AsmCondBranch, AsmBranchZero, AsmBranchNZero, AsmCall,
    AsmMov //AsmLoad, AsmStore, AsmLoadPair, AsmStorePair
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