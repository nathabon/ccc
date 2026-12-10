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

// TODO: change name
struct TacBinary {
    BinaryOp op;
    TacVariable dst;
    TacValue src1;
    TacValue src2;
};

struct TacCopy {
    TacVariable dst;
    TacValue src;
};

struct TacLabel {
    std::string name;
};

using TacInstruction = std::variant<TacCopy, TacBinary, TacUnary, TacReturn>;


struct TacFunction {
    std::string name;
    std::vector<TacInstruction> instructions;
};

struct TacProgram {
    std::vector<TacFunction> functions;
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
std::ostream& operator<<(std::ostream& out, const TacFunction f);
std::ostream& operator<<(std::ostream& out, const TacProgram p);


// MARK: TacGenerator

// Converts the C AST to the TAC
class TacGenerator {
private:
    std::vector<TacInstruction> instructions = {};
    int tempCounter = 0;

    TacVariable makeTemp();

    TacValue    gen(const Constant& c);
    TacValue    gen(const Unary& unary);
    TacValue    gen(const Binary& unary);
    TacValue    gen(const Factor& factor);
    TacValue    gen(const std::unique_ptr<Factor>& factor);
    TacValue    gen(const Expr& expr);
    void        gen(const Return& ret);
    void        gen(const Stmt& stmt);
    TacFunction gen(const Function& func);
    

public:
    TacGenerator() { };

    TacProgram generate(const Program& prog);
};



#endif