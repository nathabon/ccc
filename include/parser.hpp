#pragma once

#ifndef __PARSER__

#define __PARSER__

#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <variant>

#include "lexer.hpp"


struct Constant {
    long long value;
};

struct Expr {
    std::variant<Constant /*, Unary, Binary, ... */> node;
};

struct Return {
    // Expr value;
    Constant value;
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

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    Program parseProgram();

private:
    std::vector<Token> tokens_;
    size_t pos_ = 0;

    const Token& peek() const;

    Token expect(TokenType type);

    template <typename... Ts>
    void expectSeq(Ts... types) { (expect(types), ...); }

    // <function> ::= "int" <identifier> "(" "void" ")" "{" <statement> "}"
    Function parseFunction();
    // <statement> ::= "return" <exp> ";"
    Stmt parseStatement();
    // <exp> ::= <int>
    Expr parseExpr();
};


#endif