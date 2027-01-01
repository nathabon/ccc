# ifndef __ARM64_AST__

#define __ARM64_AST__

#include <iostream>

#include "tac.hpp"

namespace backend::arm64 {

// Registers
enum class RegWidth { W, X };

enum class RegId {
    X0, X1, X2, X3, X4, X5, X6, X7, X8, X9, X10, X11, X12, X13, X14,
    X15, X16, X17, X18, X19, X20, X21, X22, X23, X24, X25, X26, X27, X28,
    x29, x30,
    SP,   // stack
    ZR    // wzr / xzr
};

struct AsmRegister {
    RegId id;
    RegWidth width = RegWidth::X;
};

constexpr AsmRegister SP{RegId::SP};
constexpr AsmRegister X29{RegId::x29};

// Operands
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

struct AsmMemOffset { // relative to x29
    int offset; 
}; 

using AsmLoc =     std::variant<AsmRegister, AsmPseudo, AsmMem>;         // Can write
using AsmOperand = std::variant<AsmRegister, AsmPseudo, AsmImm, AsmMem, AsmMemOffset>; // Can read
using _AsmReg =    std::variant<AsmRegister, AsmPseudo, AsmImm, AsmMem, AsmMemOffset, AsmLoc, AsmOperand>;

// == | != | < | <= | > | >= 
enum class AsmCond { EQ, NE, LT, LE, GT, GE, LO, LS, HI, HS };

// Instructions
struct AsmMov      { AsmLoc dst; AsmOperand src; };                   // mov
struct AsmRet      { };                                               // ret

struct AsmUnary    { UnaryOp op; AsmLoc dst; AsmOperand src; };       // neg, mvn

enum class AsmBinaryOp { Add, Sub, Mul, SDiv, And, Or, Eor, Lsl, Asr };
struct AsmBinary   { BinaryOp op; AsmLoc dst; AsmOperand lhs, rhs; }; // add, sub, mul, ...

struct AsmCmp      { AsmOperand lhs, rhs; };                          // cmp
struct AsmSetCond  { AsmCond cond; AsmLoc dst; };                     // cset

struct AsmLabel       { std::string name; };
struct AsmBranch      { std::string target; };                         // b
struct AsmCondBranch  { AsmCond cond; std::string target; };           // b.cond
struct AsmBranchZero  { AsmOperand cond; std::string target; };        // cbz
struct AsmBranchNZero { AsmOperand cond; std::string target; };        // cbnz
struct AsmCall        { std::string target; };                         // bl

struct AsmAllocateStack { int size; };
struct AsmDeallocateStack { int size; };

struct AsmLoad      { AsmLoc dst; AsmMem src; };                      // ldr
struct AsmStore     { AsmLoc src; AsmMem dst; };                      // str
struct AsmLoadPair  { AsmLoc dst1, dst2; AsmMem src; };               // ldp
struct AsmStorePair { AsmLoc src1, src2; AsmMem dst; };               // stp


using AsmInstruction = std::variant<
    AsmRet,
    AsmUnary, AsmBinary,
    AsmCmp, AsmSetCond,
    AsmLabel, AsmBranch, AsmCondBranch, AsmBranchZero, AsmBranchNZero, AsmCall,
    AsmMov, AsmLoad, AsmStore, AsmLoadPair, AsmStorePair
>;

struct AsmFunctionDefinition {
    std::string identifier;
    std::vector<AsmInstruction> instructions;
    int stackSize = 0;
    int outgoingSize = 0;
};

struct AsmProgram {
    std::vector<AsmFunctionDefinition> functions;
};

}

#endif