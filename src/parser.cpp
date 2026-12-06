#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <variant>

#include "parser.hpp"
#include "lexer.hpp"

// MARK: C AST


// TODO: pretty print
void print(const Expr& e) {
    std::visit(overloaded{
        [](const Constant& c) { std::cout << c.value; },
    }, e.node);
}

void print(const Stmt& s) {
    std::visit(overloaded{
        // [](const Return& r) { std::cout << "return "; print(r.value); std::cout << ";\n"; },
        [](const Return& r) { std::cout << "return " << r.value.value << ";\n"; },
    }, s.node);
}

void print(const Program& p) {
    std::cout << "int " << p.function.name << "(void) {\n  ";
    print(p.function.body);
    std::cout << "}\n";
}

// MARK: Parser
// <program> ::= <function>
Program Parser::parseProgram() {
    Function fn = parseFunction();
    if (pos_ != tokens_.size())
        throw std::runtime_error("unexpected tokens after function");
    return Program{ std::move(fn) };
}

const Token& Parser::peek() const {
    if (pos_ >= tokens_.size())
        throw std::runtime_error("unexpected end of input");
    return tokens_[pos_];
}

Token Parser::expect(TokenType type) {
    const Token& t = peek();
    if (t.type != type) {
        std::ostringstream msg;
        msg << "expected " << type << " but got " << t.type;
        throw std::runtime_error(msg.str());
    }
    ++pos_;
    return t;
}

// <function> ::= "int" <identifier> "(" "void" ")" "{" <statement> "}"
Function Parser::parseFunction() {
    expect(TokenType::KeyInt);
    std::string name = *expect(TokenType::Identifier).value;
    expectSeq(TokenType::SymParenthesisOpen, TokenType::KeyVoid,
                TokenType::SymParenthesisClose, TokenType::SymBraceOpen);
    Stmt body = parseStatement();
    expect(TokenType::SymBraceClose);
    return Function{ std::move(name), std::move(body) };
}

// <statement> ::= "return" <exp> ";"
Stmt Parser::parseStatement() {
    expect(TokenType::KeyReturn);
    // Expr value = parseExpr();
    Token value = expect(TokenType::LitInt);
    expect(TokenType::SymSemi);
    return Stmt{ Return{ Constant{ std::stoll(*value.value) } } };
}

// <exp> ::= <int>
Expr Parser::parseExpr() {
    Token t = expect(TokenType::LitInt);
    return Expr{ Constant{ std::stoll(*t.value) } };
}