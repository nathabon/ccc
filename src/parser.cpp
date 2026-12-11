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

void print(const UnaryOp& op) {
    const std::vector<std::string> operators = {"-", "~", "!"};

    std::cout << operators[(int)op];
}

void print(const BinaryOp& op) {
    const std::vector<std::string> operators = {"+", "-", "*", "/", "%", "&&", "||", "==", "!=", ">", "<", ">=", "<="};

    std::cout << operators[(int)op];
}

void print(const Unary& u) {
    print(u.op); print(*u.value);
}

void print(const Binary& b) {
    print(*b.left); print(b.op); print(*b.right);
}

void print(const Factor& f) {
    std::visit(overloaded{
        [](const auto& e) { print(e); },
    }, f.node);
}

void print(const std::unique_ptr<Factor>& f) {
    print(*f);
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

// <unop> ::= "-" | "~" | "!"
std::optional<UnaryOp> toUnaryOp(TokenType t) {
    switch (t) {
        case TokenType::ArithmeticMinus:   return UnaryOp::Negate;
        case TokenType::ArithmeticBitwise: return UnaryOp::Bitwise;
        case TokenType::LogicNot:          return UnaryOp::Not;
        default:                           return std::nullopt;
    }
}

// <binop> ::= "-" | "+" | "*" | "/" | "%" | "&&" | "||" | "==" | "!=" | "<" | ">" | "<=" | ">="
std::optional<BinaryOp> toBinaryOp(TokenType t) {
    switch (t) {
        case TokenType::ArithmeticPlus:     return BinaryOp::Add;
        case TokenType::ArithmeticMinus:    return BinaryOp::Subtract;
        case TokenType::ArithmeticMultiply: return BinaryOp::Multiply;
        case TokenType::ArithmeticDivide:   return BinaryOp::Divide;

        case TokenType::LogicAnd:          return BinaryOp::And;
        case TokenType::LogicOr:           return BinaryOp::Or;
        case TokenType::LogicEqual:        return BinaryOp::Equal;
        case TokenType::LogicNotEqual:     return BinaryOp::NotEqual;
        case TokenType::LogicGreater:      return BinaryOp::GreaterThan;
        case TokenType::LogicLess:         return BinaryOp::LessThan;
        case TokenType::LogicGreaterEqual: return BinaryOp::GeaterOrEqual;
        case TokenType::LogicLessEqual:    return BinaryOp::LessOrEqual;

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
            return alt.parse();
    return std::nullopt;
}

// nothing matched -> syntax error
template <typename T>
T Parser::oneOf(const std::string& what, std::initializer_list<Alt<T>> alts) {
    if (auto result = tryOneOf<T>(alts)) return std::move(*result);

    const Token& t = peek();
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

bool Parser::accept(TokenType type) {
    if (pos >= tokens_.size() || tokens_[pos].type != type) return false;
    pos++;
    return true;
}

// <function> ::= "int" <identifier> "(" [ "void" ] ")" "{" <statement> "}"
Function Parser::parseFunction() {
    expect(TokenType::KeyInt);
    std::string name = *expect(TokenType::Identifier).value;
    expect(TokenType::SymParenthesisOpen);
    accept(TokenType::KeyVoid); // optional
    expectSeq(TokenType::SymParenthesisClose, TokenType::SymBraceOpen);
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

static const int precedences[13] = {5, 5, 6, 6, 6, 2, 1, 3, 3, 4, 4, 4, 4};

// <exp> ::= <factor> | <exp> <binop> <exp>
Expr Parser::parseExpr(int minimumPrecedence) {
    Expr left{std::make_unique<Factor>(parseFactor())};

    while (auto op = toBinaryOp(peek().type)) {
        int precedence = precedences[(int)(*op)];
        if (precedence < minimumPrecedence)
            break;

        parseBinop();
        Expr right = parseExpr(precedence + 1);
        left = Expr{Binary{
            *op,
            std::make_unique<Expr>(std::move(left)),
            std::make_unique<Expr>(std::move(right))
        }};
    }

    return left;
}

// <factor> ::= <int> | <unop> <factor> | "(" <exp> ")"
Factor Parser::parseFactor() {
    return oneOf<Factor>("a factor", {

        // <int>
        {
            [](const Token& t) { return t.type == TokenType::LitInt; },
            [this] { return Factor{Constant{std::stoll(*advance().value)}}; }
        },

        // <unop> <factor>
        {
            [](const Token& t) { return toUnaryOp(t.type).has_value(); },
            [this] { return Factor{parseUnop()}; }
        },

        // "(" <exp> ")"
        {
            [](const Token& t) { return t.type == TokenType::SymParenthesisOpen; },
            [this] {
                advance();
                Expr inner = parseExpr();
                expect(TokenType::SymParenthesisClose);
                return Factor{std::move(inner)};
            }
        },
    });
}

// <binop> ::= "-" | "+" | "*" | "/" | "%" | "&&" | "||" | "==" | "!=" | "<" | ">" | "<=" | ">="
BinaryOp Parser::parseBinop() {
    return *toBinaryOp(advance().type);
}

// <unop> ::= "-" | "~"
Unary Parser::parseUnop() {
    UnaryOp op = *toUnaryOp(advance().type);
    return Unary{op, std::make_unique<Factor>(parseFactor())};
}