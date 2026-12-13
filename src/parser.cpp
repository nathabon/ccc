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
    const std::vector<std::string> operators = {"-", "~", "!", "++", "--"};

    std::cout << operators[(int)op];
}

void print(const BinaryOp& op) {
    const std::vector<std::string> operators = {
        "&", "|", "^",
        "&=", "|=", "^=",
        "+", "-", "*", "/", "%", "<<", ">>",
        "+=", "-=", "*=", "/=", "%=", "<<=", ">>=",
        "&&", "||",
        "==", "!=", ">", "<", ">=", "<=",
        "="
    };

    std::cout << operators[(int)op];
}

void print(const Unary& u) {
    print(u.op); print(*u.value);
}

void print(const Binary& b) {
    print(*b.left); print(b.op); print(*b.right);
}

void print(const Var& v) {
    std::cout << v.name;
}

void print(const VarDecl& v) {
    std::cout << v.name;
    if (v.init) {
        std::cout << " = ";
        print(**v.init);
    }
}

void print(const VarAssign& v) {
    print(*v.left);
    if (v.op.has_value()) print(v.op.value());
    else std::cout << " = ";
    print(*v.right);
}

void print(const Expr& e) {
    std::visit(overloaded{
        [](const auto& e) { print(e); },
    }, e.node);
}

void print(const Null&) {}

void print(const Return& r) {
    std::cout << "return "; print(r.value);
}

void print(const Stmt& s) {
    std::visit(overloaded{
        [](const auto& stmt) { print(stmt); },
    }, s.node);
}

void print(const BlockItem& b) {
    std::visit(overloaded{
        [](const auto& e) { print(e); std::cout << "\n"; },
    }, b);
}

void print(const Program& p) {
    std::cout << "int " << p.function.name << "(void) {\n  ";
    for (const BlockItem& b : p.function.body) print(b);
    std::cout << "}\n";
}

// <unop> ::= "-" | "~" | "!"
std::optional<UnaryOp> toUnaryOp(TokenType t) {
    switch (t) {
        case TokenType::ArithmeticMinus:   return UnaryOp::Sub;
        case TokenType::ArithmeticBitwiseNot: return UnaryOp::BitwiseNot;
        case TokenType::LogicNot:          return UnaryOp::Not;
        default:                           return std::nullopt;
    }
}

// TODO: optimise with index rather than if

// <binop> ::= 
// | "&" | "|" | "^"
// | "&=" | "|=" | "^="
// | "+" | "-" | "*" | "/" | "%" | "<<" | ">>"
// | "+=" | "-=" | "*=" | "/=" | "%=" | "<<=" | ">>="
// | "&&" | "||"
// | "==" | "!=" | ">" | "<" | ">=" | "<="
// | "="
std::optional<BinaryOp> toBinaryOp(TokenType t) {
    switch (t) {
        case TokenType::ArithmeticBitwiseAnd:  return BinaryOp::BitwiseAnd;
        case TokenType::ArithmeticBitwiseOr:   return BinaryOp::BitwiseOr;
        case TokenType::ArithmeticBitwiseXor:  return BinaryOp::BitwiseXor;

        case TokenType::ArithmeticPlus:       return BinaryOp::Add;
        case TokenType::ArithmeticMinus:      return BinaryOp::Subtract;
        case TokenType::ArithmeticMultiply:   return BinaryOp::Multiply;
        case TokenType::ArithmeticDivide:     return BinaryOp::Divide;
        case TokenType::ArithmeticPercent:    return BinaryOp::Remainder;
        case TokenType::ArithmeticShiftLeft:  return BinaryOp::ShiftLeft;
        case TokenType::ArithmeticShiftRight: return BinaryOp::ShiftRight;

        case TokenType::ArithmeticIBitwiseAnd: return BinaryOp::IBitwiseAnd;
        case TokenType::ArithmeticIBitwiseOr:  return BinaryOp::IBitwiseOr;
        case TokenType::ArithmeticIBitwiseXor: return BinaryOp::IBitwiseXor;
        case TokenType::ArithmeticIPlus:       return BinaryOp::IAdd;
        case TokenType::ArithmeticIMinus:      return BinaryOp::ISubtract;
        case TokenType::ArithmeticIMultiply:   return BinaryOp::IMultiply;
        case TokenType::ArithmeticIDivide:     return BinaryOp::IDivide;
        case TokenType::ArithmeticIPercent:    return BinaryOp::IRemainder;
        case TokenType::ArithmeticIShiftLeft:  return BinaryOp::IShiftLeft;
        case TokenType::ArithmeticIShiftRight: return BinaryOp::IShiftRight;

        case TokenType::LogicAnd:          return BinaryOp::And;
        case TokenType::LogicOr:           return BinaryOp::Or;
        case TokenType::LogicEqual:        return BinaryOp::Equal;
        case TokenType::LogicNotEqual:     return BinaryOp::NotEqual;
        case TokenType::LogicGreater:      return BinaryOp::GreaterThan;
        case TokenType::LogicLess:         return BinaryOp::LessThan;
        case TokenType::LogicGreaterEqual: return BinaryOp::GeaterOrEqual;
        case TokenType::LogicLessEqual:    return BinaryOp::LessOrEqual;

        case TokenType::SymEqual:          return BinaryOp::Assign;

        default:                           return std::nullopt;
    }
}

bool isBinaryOpAssign(const BinaryOp& op) {
    const int bools[] = {
        0, 0, 0,
        1, 1, 1,
        0, 0, 0, 0, 0, 0, 0,
        1, 1, 1, 1, 1, 1, 1,
        0, 0,
        0, 0, 0, 0, 0, 0,
        1
    };

    return (bool)(bools[(int)op]);
}

// MARK: Parser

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

// <program> ::= <function>
Program Parser::parseProgram() {
    Function fn = parseFunction();
    if (pos != tokens_.size())
        throw std::runtime_error("unexpected tokens after function");
    return Program{ std::move(fn) };
}

// <function> ::= "int" <identifier> "(" [ "void" ] ")" "{" {<block-item>} "}"
Function Parser::parseFunction() {
    expect(TokenType::KeyInt);
    Identifier_ name = parseIdentifier();
    expect(TokenType::SymParenthesisOpen);
    accept(TokenType::KeyVoid);
    expectSeq(TokenType::SymParenthesisClose, TokenType::SymBraceOpen);

    std::vector<BlockItem> body = {};
    Token token = peek();
    while (token.type != TokenType::SymBraceClose) {
        body.push_back(parseBlockItem());
        token = peek();
    }
    expect(TokenType::SymBraceClose);
    return Function{ std::move(name), std::move(body) };
}

// <block-item> ::= <statement> | <declaration>
BlockItem Parser::parseBlockItem() {
    return oneOf<BlockItem>("a block item", {

        // <declaration>
        {
            [](const Token& t) { return t.type == TokenType::KeyInt; },
            [this] {
                return parseVarDecl();
            }
        },

        // <statement>
        {
            // TODO: change true
            [](const Token&) { return true; },
            [this] {
                return parseStatement();
            }
        },
    });
}

// <declaration> ::= "int" <identifier> ["=" <exp>] ";"
VarDecl Parser::parseVarDecl() {
    expect(TokenType::KeyInt);
    Identifier_ name = parseIdentifier();

    std::optional<std::unique_ptr<Expr>> exp = std::nullopt;
    if (accept(TokenType::SymEqual)) {
        exp = std::make_unique<Expr>(parseExpr());
    }
    expect(TokenType::SymSemi);

    return VarDecl(name, std::move(exp));
}

// <statement> ::= "return" <exp> ";" | <exp> ";" | ";"
Stmt Parser::parseStatement() {
    return oneOf<Stmt>("statement", {

        // "return" <exp> ";"
        {
            [](const Token& t) { return t.type == TokenType::KeyReturn; },
            [this] { 
                advance();
                Expr exp = parseExpr();
                expect(TokenType::SymSemi);
                return Stmt(Return(Expr(std::move(exp))));
            }
        },

        // ";"
        {
            [](const Token& t) { return t.type == TokenType::SymSemi; },
            [this] { advance(); return Stmt(Null()); }
        },

        // <exp> ";"
        {
            // TODO: change to expect token
            [](const Token&) { return true; },
            [this] { 
                Expr exp = parseExpr();
                expect(TokenType::SymSemi);
                return Stmt(Expr(std::move(exp)));
            }
        },
    });
}

static constexpr int precedences[] = {
    6, 4, 5,                  // &, |, ^
    1, 1, 1,                  // &=, |=, ^=
    10, 10, 11, 11, 11, 9, 9, // +, -, *, /, %, <<, >>
    1, 1, 1, 1, 1, 1, 1,      // compound assignments
    3, 2,                     // &&, ||
    7, 7, 8, 8, 8, 8,         // ==, !=, >, <, >=, <=
    1                         // =
};

// <exp> ::= <factor> | <exp> <binop> <exp>
Expr Parser::parseExpr(int minimumPrecedence) {
    Expr left{parseFactor()};

    while (auto op = toBinaryOp(peek().type)) {
        int precedence = precedences[(int)(*op)];
        if (precedence < minimumPrecedence)
            break;

        advance();
        if(isBinaryOpAssign(*op)) {
            Expr right = parseExpr(precedence);
            std::optional<BinaryOp> op_ = std::nullopt;
            switch (*op)
            {
                case BinaryOp::Assign: break;
                case BinaryOp::IBitwiseAnd: op_ = BinaryOp::BitwiseAnd; break;
                case BinaryOp::IBitwiseOr:  op_ = BinaryOp::BitwiseOr; break;
                case BinaryOp::IBitwiseXor: op_ = BinaryOp::BitwiseXor; break;
                case BinaryOp::IAdd:        op_ = BinaryOp::Add; break;
                case BinaryOp::ISubtract:   op_ = BinaryOp::Subtract; break;
                case BinaryOp::IMultiply:   op_ = BinaryOp::Multiply; break;
                case BinaryOp::IDivide:     op_ = BinaryOp::Divide; break;
                case BinaryOp::IRemainder:  op_ = BinaryOp::Remainder; break;
                case BinaryOp::IShiftLeft:  op_ = BinaryOp::ShiftLeft; break;
                case BinaryOp::IShiftRight: op_ = BinaryOp::ShiftRight; break;
                
                default: 
                    throw std::runtime_error("Binary op should not be here");
                
            }

            left = Expr(VarAssign(
                std::make_unique<Expr>(std::move(left)), 
                std::make_unique<Expr>(std::move(right)),
                op_
            ));
        } else {
            Expr right = parseExpr(precedence + 1);
            left = Expr{Binary{
                *op,
                std::make_unique<Expr>(std::move(left)),
                std::make_unique<Expr>(std::move(right))
            }};
        }
    }

    return left;
}

// <factor> ::= <int> | <unop> <factor> | "(" <exp> ")" | <identifier>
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

        // <identifier>
        {
            // TODO: change to expect token
            [](const Token&) { return true; },
            [this] { 
                Identifier_ name = parseIdentifier();
                return Factor(Var(name)); 
            }
        },
    });
}

// <identifier>
Identifier_ Parser::parseIdentifier() {
    return *expect(TokenType::Identifier).value;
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