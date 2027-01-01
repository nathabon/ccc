#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <variant>
#include <memory>

#include "parser.hpp"
#include "lexer.hpp"

// MARK: C AST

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
        "==", "!=", ">", "<", ">=", "<=", "?",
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
    std::cout << "int " << v.name;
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

void print(const Condition& cond) {
    print(*cond.condition); std::cout << " ? "; print(*cond.then); std::cout << " : "; print(*cond.else_);
}

void print(const FunctionCall& f) {
    std::cout << f.name << "(";
    for (const Expr& arg : f.args) {
        print(arg);
        std::cout << " ";
    }
    std::cout << ")";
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

void print(const If& if_) {
    std::cout << "if ("; print(if_.condition); std::cout << ") \n";
    print(*if_.then);
    std::cout << "\n";
    if (if_.else_.has_value()) {
        std::cout << "else \n";
        print(*if_.else_.value());
        std::cout << "\n";
    } 
}

void print(const Break&) { std::cout << "break;"; }
void print(const Continue&) { std::cout << "continue;"; }

void print(const While& w) {
    std::cout << "while ("; print(w.condition); std::cout << ")";
    print(*w.body);
}

void print(const DoWhile& w) {
    std::cout << "do "; print(*w.body);
    std::cout << "while ("; print(w.condition); std::cout << ")";
}

void print(const ForInit& fi) {
    std::visit(overloaded{
        [](const auto& e) { print(e); },
    }, fi);
}

void print(const For& f) {
    std::cout << "for ("; print(f.init.value()); std::cout << ";"; print(f.condition.value()); std::cout << ";"; print(f.post.value()); std::cout << ")";
    print(*f.body);
}

void print(const Stmt& s) {
    std::visit(overloaded{
        [](const auto& stmt) { print(stmt); },
    }, s.node); 
}

void print(const FuncDecl& f) {
    std::cout << "int " << f.name << "(";
    for (const Identifier_& arg : f.args) std::cout << arg << " ";
    std::cout << ")";
    if (f.body.has_value()) print(*f.body.value());
    else std::cout << ";";
}

void print(const Declaration& d) {
    std::visit(overloaded{
        [](const auto& decl) { print(decl); },
    }, d); 
}

void print(const BlockItem& b) {
    std::visit(overloaded{
        [](const auto& e) { print(e); std::cout << ";\n"; },
    }, b);
}

void print(const Block& b) {
    std::cout << "b{\n";
    for (const BlockItem& item : b.items) print(item);
    std::cout << "}b\n";
}

void print(const Program& p) {
    for (const FuncDecl& f : p.functions)
        print(f);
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
// | "==" | "!=" | ">" | "<" | ">=" | "<=" | "?"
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
        case TokenType::SymQuestionMark:   return BinaryOp::Condition;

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
        0, 0, 0, 0, 0, 0, 0,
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

// <program> ::= { <function-declaration> }
Program Parser::parseProgram() {
    std::vector<FuncDecl> functions;
    while (pos < tokens_.size()) {
        functions.push_back(parseFunctionDeclaration());
    }
    if (pos != tokens_.size())
        throw std::runtime_error("unexpected tokens after function");
    return Program{ std::move(functions) };
}

// <function> ::= "int" <identifier> "(" "" | "void" | "int" <identifier> { "," "int" <identifier> } ")" ( <block> | ";")
FuncDecl Parser::parseFunctionDeclaration() {
    expect(TokenType::KeyInt);
    Identifier_ name = parseIdentifier();
    expect(TokenType::SymParenthesisOpen);

    std::vector<Identifier_> args;
    while (peek().type != TokenType::KeyVoid && peek().type != TokenType::SymParenthesisClose) {
        if (!args.empty()) expect(TokenType::SymComma);
        expect(TokenType::KeyInt);
        Identifier_ arg = parseIdentifier();
        args.push_back(arg);
    }
    accept(TokenType::KeyVoid);
    expect(TokenType::SymParenthesisClose);

    // No block, just declaration
    if (peek().type == TokenType::SymSemi) {
        expect(TokenType::SymSemi);
        return FuncDecl{ std::move(name), args, std::nullopt };
    }

    // block with definition
    // std::vector<BlockItem> body = {};
    // Token token = peek();
    // while (token.type != TokenType::SymBraceClose) {
    //     body.push_back(parseBlockItem());
    //     token = peek();
    // }
    // expect(TokenType::SymBraceClose);

    Block block = parseBlock();
    return FuncDecl{ std::move(name), args, std::make_unique<Block>(std::move(block)) };
}

// <block> ::= "{" {<block-item>} "}"
Block Parser::parseBlock() {
    expect(TokenType::SymBraceOpen);

    std::vector<BlockItem> items = {};
    while (!accept(TokenType::SymBraceClose)) {
        items.push_back(parseBlockItem());
    }
    // expect(TokenType::SymBraceClose);

    return Block(std::move(items));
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

// <variable-declaration> ::= "int" <identifier> [ "=" <exp> ] ";"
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

// <for-init> ::= <variable-declaration> | [ <exp> ] ";"
ForInit Parser::parseForInit() {
    if (peek().type == TokenType::KeyInt) {
        return parseVarDecl();
    }
    Expr exp = parseExpr();
    expect(TokenType::SymSemi);
    return exp;
}

// <statement> ::= 
// | "return" <exp> ";" 
// | <exp> ";" 
// | "if" "(" <exp> ")" <statement> ["else" <statement>] 
// | <block> 
// | "continue" ";"
// | "break" ";"
// | "while" "(" <exp> ")" <statement>
// | "do" <statement> "while" "(" <exp> ")" ";"
// | "for" "(" <for-init> [ <exp> ] ";" [ <exp> ] ")" <statement>
// | ";"
Stmt Parser::parseStatement() {
    return oneOf<Stmt>("statement", {

        // "return" <exp> ";"
        {
            [](const Token& t) { return t.type == TokenType::KeyReturn; },
            [this] { 
                advance();
                Expr exp = parseExpr();
                expect(TokenType::SymSemi);
                return Stmt(Return(std::move(exp)));
            }
        },

        // ";"
        {
            [](const Token& t) { return t.type == TokenType::SymSemi; },
            [this] { advance(); return Stmt(Null()); }
        },

        // "if" "(" <exp> ")" <statement> ["else" <statement>]
        {
            [](const Token& t) { return t.type == TokenType::KeyIf; },
            [this] {
                expectSeq(TokenType::KeyIf, TokenType::SymParenthesisOpen);
                Expr condition = parseExpr();
                expect(TokenType::SymParenthesisClose);
                std::unique_ptr<Stmt> then = std::make_unique<Stmt>(parseStatement());
                std::optional<std::unique_ptr<Stmt>> else_ = std::nullopt;
                if (accept(TokenType::KeyElse)) {
                    else_ = std::make_unique<Stmt>(parseStatement());
                }

                return Stmt(If(std::move(condition), std::move(then), std::move(else_)));
            }
        },

        // <block>
        {
            [](const Token& t) { return t.type == TokenType::SymBraceOpen; },
            [this] { return Stmt(parseBlock()); }
        },

        // | "continue" ";"
        {
            [](const Token& t) { return t.type == TokenType::KeyContinue; },
            [this] { 
                expectSeq(TokenType::KeyContinue, TokenType::SymSemi);
                return Stmt(Continue()); 
            }
        },

        // | "break" ";"
        {
            [](const Token& t) { return t.type == TokenType::KeyBreak; },
            [this] { 
                expectSeq(TokenType::KeyBreak, TokenType::SymSemi);
                return Stmt(Break()); 
            }
        },

        // | "while" "(" <exp> ")" <statement>
        {
            [](const Token& t) { return t.type == TokenType::KeyWhile; },
            [this] {
                expectSeq(TokenType::KeyWhile, TokenType::SymParenthesisOpen);
                Expr exp = parseExpr();
                expect(TokenType::SymParenthesisClose);
                Stmt stmt = parseStatement();

                return Stmt(While(
                    std::move(exp),
                    std::make_unique<Stmt>(std::move(stmt))
                ));
            }
        },

        // | "do" <statement> "while" "(" <exp> ")" ";"
        {
            [](const Token& t) { return t.type == TokenType::KeyDo; },
            [this] {
                expect(TokenType::KeyDo);
                Stmt stmt = parseStatement();
                expectSeq(TokenType::KeyWhile, TokenType::SymParenthesisOpen);
                Expr exp = parseExpr();
                expectSeq(TokenType::SymParenthesisClose, TokenType::SymSemi);

                return Stmt(DoWhile(
                    std::make_unique<Stmt>(std::move(stmt)),
                    std::move(exp)
                ));
            }
        },

        // | "for" "(" [ <for-init> | ";" ] [ <exp> ] ";" [ <exp> ] ")" <statement>
        {
            [](const Token& t) { return t.type == TokenType::KeyFor; },
            [this] {
                expectSeq(TokenType::KeyFor, TokenType::SymParenthesisOpen);
                // Init
                std::optional<ForInit> init = std::nullopt;
                if (!accept(TokenType::SymSemi)) {
                    init = parseForInit();
                }
                // Condition
                std::optional<Expr> condition = std::nullopt;
                if (peek().type != TokenType::SymSemi) {
                    condition = parseExpr();
                }
                expect(TokenType::SymSemi);
                // Post
                std::optional<Expr> post = std::nullopt;
                if (peek().type != TokenType::SymParenthesisClose) {
                    post = parseExpr();
                }
                expect(TokenType::SymParenthesisClose);
                Stmt stmt = parseStatement();

                return Stmt(For(
                    std::move(init),
                    std::move(condition),
                    std::move(post),
                    std::make_unique<Stmt>(std::move(stmt))
                ));
            }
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
    25, 15, 20,                  // &, |, ^
    1, 1, 1,                     // &=, |=, ^=
    45, 45, 50, 50, 50, 40, 40,  // +, -, *, /, %, <<, >>
    1, 1, 1, 1, 1, 1, 1,         // +=, -=, *=, /=, %=, <<=, >>=
    10, 5,                       // &&, ||
    30, 30, 35, 35, 35, 35, 2, 3, // ==, !=, >, <, >=, <=, ?
    1                            // =
};

// <exp> ::= <factor> | <exp> <binop> <exp> | <exp> "?" <exp> ":" <exp>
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
            // TODO: better optimisation with index rather than if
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
        } else if (op == BinaryOp::Condition) {
            Expr middle = parseExpr();
            expect(TokenType::SymColon);
            Expr right = parseExpr(precedence);
            left = Expr(Condition( 
                std::make_unique<Expr>(std::move(left)), 
                std::make_unique<Expr>(std::move(middle)),
                std::make_unique<Expr>(std::move(right))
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

// <factor> ::= <unop> <factor> | ( "++" | "--" ) <factor> | <primary> { "++" | "--" } | <identifier> "(" [ <exp> { "," <exp> } ] ")"
Factor Parser::parseFactor() {
    return oneOf<Factor>("a factor", {

        // <unop> <factor>
        {
            [](const Token& t) { return toUnaryOp(t.type).has_value(); },
            [this] { return Factor{parseUnop()}; }
        },

        // ( "++" | "--" ) <factor>
        {
            [](const Token& t) { return t.type == TokenType::ArithmeticIncrement || t.type == TokenType::ArithmeticDecrement; },
            [this] { 
                const Token& t = advance();
                Factor f = parseFactor();

                return Expr(VarAssign(
                    std::make_unique<Expr>(std::move(f)),
                    std::make_unique<Expr>(Constant(1)),
                    t.type == TokenType::ArithmeticIncrement ? BinaryOp::Add : BinaryOp::Subtract
                )); 
            },
        },

        // <identifier> "(" [ <exp> { "," <exp> } ] ")"
        // <primary> { "++" | "--" }
        {
            [](const Token&) { return true; },
            [this] {
                // try first function call
                // <identifier> "(" [ <exp> { "," <exp> } ] ")"
                if (peek().type == TokenType::Identifier && pos + 1 < tokens_.size() && tokens_[pos + 1].type == TokenType::SymParenthesisOpen) {
                    Identifier_ name = parseIdentifier();
                    expect(TokenType::SymParenthesisOpen);

                    std::vector<Expr> args;
                    if (peek().type != TokenType::SymParenthesisClose) {
                        do {
                            args.push_back(parseExpr());
                        } while (accept(TokenType::SymComma));
                    }
                    expect(TokenType::SymParenthesisClose);

                    return Expr(FunctionCall(name, std::move(args)));
                }

                // if not, try second
                // <primary> { "++" | "--" }
                Factor primary = parsePrimary();

                const Token& t = peek();
                if (t.type == TokenType::ArithmeticIncrement || t.type == TokenType::ArithmeticDecrement) {
                    advance();
                    Expr assign =  Expr(VarAssign(
                        std::make_unique<Expr>(std::move(primary)),
                        std::make_unique<Expr>(Constant(1)),
                        t.type == TokenType::ArithmeticIncrement ? BinaryOp::Add : BinaryOp::Subtract
                    ));
                    return Expr(Binary(
                        t.type == TokenType::ArithmeticIncrement ? BinaryOp::Subtract : BinaryOp::Add,
                        std::make_unique<Expr>(std::move(assign)),
                        std::make_unique<Expr>(Constant(1))
                    ));
                } else {
                    return primary;
                }
            }
        }
    });
}

// <primary> ::= <int> | <identifier> | "(" <exp> ")"
Factor Parser::parsePrimary() {
    return oneOf<Factor>("a primary ", {

        // <int>
        {
            [](const Token& t) { return t.type == TokenType::LitInt; },
            [this] { return Factor{Constant{std::stoll(*advance().value)}}; }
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
        }
    });
}

// <identifier>
Identifier_ Parser::parseIdentifier() {
    return *expect(TokenType::Identifier).value;
}

// <binop> ::= 
// | "&" | "|" | "^"
// | "&=" | "|=" | "^="
// | "+" | "-" | "*" | "/" | "%" | "<<" | ">>"
// | "+=" | "-=" | "*=" | "/=" | "%=" | "<<=" | ">>="
// | "&&" | "||"
// | "==" | "!=" | ">" | "<" | ">=" | "<="
// | "="
BinaryOp Parser::parseBinop() {
    return *toBinaryOp(advance().type);
}

// <unop> ::= "-" | "~" | "!"
Unary Parser::parseUnop() {
    UnaryOp op = *toUnaryOp(advance().type);
    return Unary{op, std::make_unique<Factor>(parseFactor())};
}