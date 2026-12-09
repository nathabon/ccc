#ifndef __PARSER__

#define __PARSER__

#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <variant>

#include "lexer.hpp"

// MARK: C AST
struct Constant {
    long long value;
};

enum class UnaryOp {
    Negate, Bitwise, Not
};

struct Expr;

// TODO: change std::unique_ptr
struct Unary {
    UnaryOp op;
    std::unique_ptr<Expr> value;
};

enum class BinaryOp {
    Add, Subtract, Multiply
};

struct Binary {
    BinaryOp op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
};

struct Expr {
    std::variant<Constant, Unary, Binary> node;
};

struct Return {
    Expr value;
};

struct Stmt {
    std::variant<Return /*, VarDecl, If, While, ... */> node;
};

struct Function {
    std::string name;
    Stmt body;
};

struct Program {
    Function function;
};

template <class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
template <class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

void print(const Expr& e);
void print(const Stmt& s);
void print(const Program& p);


// MARK: Parser
std::optional<UnaryOp> toUnaryOp(TokenType t);

template <typename T>
struct Alt {
    std::function<bool(const Token&)> matches;
    std::function<T()> parse;
};

// convert the Tokens to the C AST
class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    // <program> ::= <function>
    Program parseProgram();

private:
    std::vector<Token> tokens_;
    size_t pos = 0;

    const Token& peek() const;

    Token advance();
    template <typename T> std::optional<T> tryOneOf(std::initializer_list<Alt<T>> alts);
    template <typename T> T oneOf(const std::string& what, std::initializer_list<Alt<T>> alts);

    Token expect(TokenType type);
    // template <typename... Ts>
    // void expect(Ts... types) { (expect(types), ...); }
    // TODO: expect optional

    template <typename... Ts>
    void expectSeq(Ts... types) { (expect(types), ...); }

    // <function> ::= "int" <identifier> "(" "void" ")" "{" <statement> "}"
    Function parseFunction();

    // <statement> ::= "return" <exp> ";"
    Stmt parseStatement();

    // <exp> ::= <int> | <unop> <exp> | "(" <exp> ")"
    Expr parseExpr();

    // <unop> ::= "-" | "~"
    Unary parseUnary();

};


#endif