#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <variant>

#include "parser.hpp"
#include "lexer.hpp"

// MARK: C AST
// TODO: pretty print

void print(const Constant& c) {
    std::cout << c.value;
}

void print(const Unary& u) {
    std::cout << (int)u.op; print(*u.value);
}

void print(const Binary& b) {
    print(*b.left); std::cout << (int)b.op; print(*b.right);
}

void print(const Expr& e) {
    std::visit(overloaded{
        [](const auto& e) { print(e); },
    }, e.node);
}

void print(const Stmt& s) {
    std::visit(overloaded{
        [](const Return& r) { std::cout << "return "; print(r.value); std::cout << ";\n"; },
    }, s.node);
}

void print(const Program& p) {
    std::cout << "int " << p.function.name << "(void) {\n  ";
    print(p.function.body);
    std::cout << "}\n";
}

std::optional<UnaryOp> toUnaryOp(TokenType t) {
    switch (t) {
        case TokenType::ArithmeticMinus:   return UnaryOp::Negate;
        case TokenType::ArithmeticBitwise: return UnaryOp::Bitwise;
        default:                           return std::nullopt;
    }
}

// MARK: Parser
// <program> ::= <function>
Program Parser::parseProgram() {
    Function fn = parseFunction();
    if (pos != tokens_.size())
        throw std::runtime_error("unexpected tokens after function");
    return Program{ std::move(fn) };
}

const Token& Parser::peek() const {
    if (pos >= tokens_.size())
        throw std::runtime_error("unexpected end of input");
    return tokens_[pos];
}

Token Parser::advance() {
    Token t = peek();
    ++pos;
    return t;
}

template <typename T>
std::optional<T> Parser::tryOneOf(std::initializer_list<Alt<T>> alts) {
    if (pos >= tokens_.size()) return std::nullopt;
    const Token& next = tokens_[pos];
    for (const Alt<T>& alt : alts)
        if (alt.matches(next))
            return alt.parse();            // decided: from here on, errors are real syntax errors
    return std::nullopt;
}

// Required version: nothing matched -> syntax error
template <typename T>
T Parser::oneOf(const std::string& what, std::initializer_list<Alt<T>> alts) {
    if (auto result = tryOneOf<T>(alts)) return std::move(*result);

    const Token& t = peek();               // throws "unexpected end of input" at the end
    std::ostringstream msg;
    msg << "expected " << what << " but got " << t.type;
    throw std::runtime_error(msg.str());
}

Token Parser::expect(TokenType type) {
    const Token& t = peek();
    if (t.type != type) {
        std::ostringstream msg;
        msg << "expected " << type << " but got " << t.type;
        throw std::runtime_error(msg.str());
    }
    ++pos;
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
    Expr exp = parseExpr();
    expect(TokenType::SymSemi);
    return Stmt{Return{std::move(exp)}};
}

// <exp> ::= <int> | <unop> <exp> | "(" <exp> ")"
Expr Parser::parseExpr() {
    return oneOf<Expr>("an expression", {

        // <int>
        { [](const Token& t) { return t.type == TokenType::LitInt; },
          [this] { return Expr{ Constant{ std::stoll(*advance().value) } }; } },

        // <unop> <exp>
        { [](const Token& t) { return toUnaryOp(t.type).has_value(); },
          [this] {
              UnaryOp op = *toUnaryOp(advance().type);
              return Expr{ Unary{ op, std::make_unique<Expr>(parseExpr()) } };
          } },

        // "(" <exp> ")"
        { [](const Token& t) { return t.type == TokenType::SymParenthesisOpen; },
          [this] {
              advance();
              Expr inner = parseExpr();
              expect(TokenType::SymParenthesisClose);
              return inner;                 // parentheses leave no node in the tree
          } },
    });
}