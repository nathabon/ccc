#ifndef __TAC__

#define __TAC__

#include <iostream>

#include "parser.hpp"

// MARK: TAC
struct TacConstant {
    long long value;
};

struct TacVariable {
    std::string name;
};

using TacValue = std::variant<TacConstant, TacVariable>;

struct TacReturn {
    TacValue value;
};

struct TacUnary {
    UnaryOp op;
    TacVariable dst;
    TacValue src;
};

struct TacBinary {
    BinaryOp op;
    TacVariable dst;
    TacValue left, right;
};

struct TacCopy {
    TacVariable dst;
    TacValue src;
};

struct TacLabel {
    std::string name;
};

struct TacJump {
    std::string target;
};

struct TacJumpIfZero {
    TacValue condition;
    std::string target;
};

struct TacJumpIfNotZero {
    TacValue condition;
    std::string target;
};

struct TacFunctionCall {
    std::string name;
    std::vector<TacValue> args;
    TacValue dst;
};

using TacInstruction = std::variant<
    TacReturn, 
    TacCopy, 
    TacBinary, TacUnary, 
    TacLabel, TacJump, TacJumpIfZero, TacJumpIfNotZero,
    TacFunctionCall
>;


struct TacFunctionDefinition {
    std::string name;
    std::vector<std::string> params;
    std::vector<TacInstruction> instructions;
};

struct TacProgram {
    std::vector<TacFunctionDefinition> functions;
};


std::ostream& operator<<(std::ostream& out, const TacConstant c);
std::ostream& operator<<(std::ostream& out, const TacVariable v);
std::ostream& operator<<(std::ostream& out, const TacValue v);
std::ostream& operator<<(std::ostream& out, const TacReturn r);
std::ostream& operator<<(std::ostream& out, const TacUnary u);
// std::ostream& operator<<(std::ostream& out, const TacBinary b);
std::ostream& operator<<(std::ostream& out, const TacCopy c);
// std::ostream& operator<<(std::ostream& out, const TacLabel l);
std::ostream& operator<<(std::ostream& out, const TacInstruction i);
std::ostream& operator<<(std::ostream& out, const TacFunctionDefinition f);
std::ostream& operator<<(std::ostream& out, const TacProgram p);


// MARK: TacGenerator

// Converts the C AST to the TAC
class TacGenerator {
private:
    std::vector<TacInstruction> instructions = {};
    int tempCounter = 0;
    int labelCounter = 0;

    TacInstruction push(const TacInstruction& inst);

    TacVariable makeTemp();

    TacValue    gen(const Constant& c);
    TacValue    gen(const Unary& unary);
    TacValue    gen(const VarAssign& var);
    TacValue    gen(const Var& var);
    TacValue    genAnd(const Expr& left, const Expr& right);
    TacValue    genOr(const Expr& left, const Expr& right);
    TacValue    gen(const Binary& binary);
    TacValue    gen(const Condition& cond);
    TacValue    gen(const FunctionCall& func);
    TacValue    gen(const Expr& expr);
    void        gen(const Null&);
    void        gen(const Continue& c);
    void        gen(const Break& b);
    void        gen(const Return& ret);
    void        gen(const If& i);
    void        gen(const ForInit& f);
    void        gen(const For& f);
    void        gen(const While& w);
    void        gen(const DoWhile& w);
    void        gen(const Stmt& stmt);
    void        gen(const VarDecl& var);
    void        gen(const Declaration& decl);
    void        gen(const BlockItem& block);
    void        gen(const Block& block);
    TacFunctionDefinition gen(const FuncDecl& func);

public:
    TacGenerator() { };

    TacProgram generate(const Program& prog);
};



#endif