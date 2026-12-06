#ifndef __CODE_GEN__

#define __CODE_GEN__


#include "lexer.hpp"
#include "parser.hpp"


// MARK: Assembly AST
// Registers
enum class RegWidth { W, X };

enum class RegId : uint8_t {
    X0, X1, X2, X3, X4, X5, X6, X7, X8, X9, X10, X11, X12, X13, X14,
    X15, X16, X17, X18, X19, X20, X21, X22, X23, X24, X25, X26, X27, X28,
    FP,   // x29
    LR,   // x30
    SP,
    ZR    // wzr / xzr
};

struct AsmRegister {
    RegId id;
    RegWidth width = RegWidth::X;
};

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


using AsmLoc = std::variant<AsmRegister, AsmPseudo>;             // Can write
using AsmOperand = std::variant<AsmRegister, AsmPseudo, AsmImm>; // Can read

enum class AsmCond { EQ, NE, LT, LE, GT, GE, LO, LS, HI, HS };

// Instructions
struct AsmMov      { AsmLoc dst; AsmOperand src; };                      // mov
struct AsmRet      { };                                                  // ret

enum class AsmUnaryOp { Neg, Mvn };
struct AsmUnary    { AsmUnaryOp op; AsmLoc dst; AsmOperand src; };       // neg, mvn

enum class AsmBinaryOp { Add, Sub, Mul, SDiv, And, Orr, Eor, Lsl, Asr };
struct AsmBinary   { AsmBinaryOp op; AsmLoc dst; AsmOperand lhs, rhs; }; // add, sub, mul, ...

struct AsmCmp      { AsmOperand lhs, rhs; };                             // cmp
struct AsmSetCond  { AsmCond cond; AsmLoc dst; };                        // cset

struct AsmLabel      { std::string name; };
struct AsmBranch     { std::string target; };                            // b
struct AsmCondBranch { AsmCond cond; std::string target; };              // b.cond
struct AsmCall       { std::string target; };                            // bl

struct AsmLoad      { AsmLoc dst; AsmMem src; };                         // ldr
struct AsmStore     { AsmLoc src; AsmMem dst; };                         // str
struct AsmLoadPair  { AsmLoc dst1, dst2; AsmMem src; };                  // ldp
struct AsmStorePair { AsmLoc src1, src2; AsmMem dst; };                  // stp


struct AsmInstruction {
    std::variant<
        AsmMov, AsmRet
        // AsmUnary, AsmBinary,
        // AsmCmp, AsmSetCond,
        // AsmLabel, AsmBranch, AsmCondBranch, AsmCall,
        // AsmLoad, AsmStore, AsmLoadPair, AsmStorePair
    > inst;
};

struct AsmFunctionDefinition {
    std::string identifier;
    std::vector<AsmInstruction> instructions;
};

struct AsmProgram {
    std::vector<AsmFunctionDefinition> functions;
};


// MARK: C AST to Assembly AST
AsmImm AsmFromC(const Constant& c);
AsmOperand AsmFromC(const Expr& exp);
std::vector<AsmInstruction> AsmFromC(const Return& ret);
std::vector<AsmInstruction> AsmFromC(const Stmt& stmt);
AsmFunctionDefinition AsmFromC(const Function& func);
AsmProgram AsmFromC(const Program& c);

// MARK: Emitter
std::ostream& operator<<(std::ostream& out, const AsmRegister& r);
std::ostream& operator<<(std::ostream& out, const AsmImm& imm);
std::ostream& operator<<(std::ostream& out, const AsmPseudo& pseudo);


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

    CodeEmitter& operator<<(const AsmPseudo& p);
    CodeEmitter& operator<<(const AsmMov& mov);
    CodeEmitter& operator<<(const AsmRet&);
    CodeEmitter& operator<<(const AsmInstruction& instruction);
    CodeEmitter& operator<<(const AsmFunctionDefinition& func);
    CodeEmitter& operator<<(const AsmProgram& program);
};

#endif