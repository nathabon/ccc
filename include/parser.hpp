#ifndef __PARSER__

#define __PARSER__

#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <variant>
#include <functional>
#include <initializer_list>
#include <memory>
#include <optional>
#include <utility>

#include "lexer.hpp"

// MARK: C AST
struct Constant {
    long long value;
};

enum class UnaryOp {
    Sub, BitwiseNot, Not,
};

struct Expr;
struct Block;
struct Stmt;

struct Unary {
    UnaryOp op;
    std::unique_ptr<Expr> value;
};

enum class BinaryOp {
    BitwiseAnd, BitwiseOr, BitwiseXor,
    IBitwiseAnd, IBitwiseOr, IBitwiseXor,
    Add, Subtract, Multiply, Divide, Remainder, ShiftLeft, ShiftRight,
    IAdd, ISubtract, IMultiply, IDivide, IRemainder, IShiftLeft, IShiftRight,
    And, Or,
    Equal, NotEqual, GreaterThan, LessThan, GeaterOrEqual, LessOrEqual, Condition,
    Assign
};

struct Binary {
    BinaryOp op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
};

using Identifier_ = std::string;

struct Var {
    Identifier_ name;
};

struct VarAssign {
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    std::optional<BinaryOp> op;
};

struct VarDecl {
    Identifier_ name;
    std::optional<std::unique_ptr<Expr>> init;
};

struct FuncDecl {
    Identifier_ name;
    std::vector<Identifier_> args;
    std::optional<std::unique_ptr<Block>> body;
};

using Declaration = std::variant<VarDecl, FuncDecl>;

struct Condition {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> then;
    std::unique_ptr<Expr> else_;
};

struct FunctionCall {
    Identifier_ name;
    std::vector<Expr> args;
};

struct Expr {
    std::variant<Constant, Unary, Var, Binary, VarAssign, Condition, FunctionCall>node;
};

using Factor = Expr;

struct Return {
    Expr value;
};

struct Null { };
struct Break {
    Identifier_ label = "";
};
struct Continue { 
    Identifier_ label = "";
};

struct While {
    Expr condition;
    std::unique_ptr<Stmt> body;
    Identifier_ label = "";
};

struct DoWhile {
    std::unique_ptr<Stmt> body;
    Expr condition;
    Identifier_ label = "";
};

using ForInit = std::variant<VarDecl, Expr>;

struct For {
    std::optional<ForInit> init;
    std::optional<Expr> condition;
    std::optional<Expr> post;
    std::unique_ptr<Stmt> body;
    Identifier_ label = "";
};

using BlockItem = std::variant<Stmt, Declaration>;

struct Block {
    std::vector<BlockItem> items;
};

struct If {
    Expr condition;
    std::unique_ptr<Stmt> then;
    std::optional<std::unique_ptr<Stmt>> else_;
};

struct Stmt {
    std::variant<Return, Expr, Null, If, Block, While, DoWhile, For, Break, Continue> node;
};

struct Program {
    std::vector<FuncDecl> functions;
};

template <class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
template <class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

void print(const Constant& c);
void print(const UnaryOp& op);
void print(const BinaryOp& op);
void print(const Unary& u);
void print(const Binary& b);
void print(const Expr& e);
void print(const Condition& cond);
void print(const If& i);
void print(const Stmt& s);
void print(const BlockItem& b);
void print(const Block& b);
void print(const Program& p);


// MARK: Parser

// <unop> ::= "-" | "~" | "!"
std::optional<UnaryOp> toUnaryOp(TokenType t);
// <binop> ::= 
// | "&" | "|" | "^"
// | "&=" | "|=" | "^="
// | "+" | "-" | "*" | "/" | "%" | "<<" | ">>"
// | "+=" | "-=" | "*=" | "/=" | "%=" | "<<=" | ">>="
// | "&&" | "||"
// | "==" | "!=" | ">" | "<" | ">=" | "<="
// | "="
std::optional<BinaryOp> toBinaryOp(TokenType t);

template <typename T>
struct Alt {
    std::function<bool(const Token&)> matches;
    std::function<T()> parse;
};

// convert the Tokens to the C AST
class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

    // <program> ::= { <function-declaration> }
    Program parseProgram();

private:
    std::vector<Token> tokens_;
    size_t pos = 0;

    const Token& peek() const;

    Token advance();
    template <typename T> std::optional<T> tryOneOf(std::initializer_list<Alt<T>> alts);
    template <typename T> T oneOf(const std::string& what, std::initializer_list<Alt<T>> alts);

    Token expect(TokenType type);
    bool accept(TokenType type);

    template <typename... Ts>
    void expectSeq(Ts... types) { (expect(types), ...); }

    // <function> ::= "int" <identifier> "(" "" | "void" | "int" <identifier> { "," "int" <identifier> } ")" ( <block> | ";")
    FuncDecl parseFunctionDeclaration();

    // <block> ::= "{" {<block-item>} "}"
    Block parseBlock();

    // <block-item> ::= <statement> | <declaration>
    BlockItem parseBlockItem();

    // <variable-declaration> ::= "int" <identifier> [ "=" <exp> ] ";"
    VarDecl parseVarDecl();

    // <for-init> ::= <variable-declaration> | [ <exp> ] ";"
    ForInit parseForInit();

    // <statement> ::= 
    // | "return" <exp> ";" 
    // | <exp> ";" 
    // | "if" "(" <exp> ")" <statement> ["else" <statement>] 
    // | <block> 
    // | "continue" ";"
    // | "break" ";"
    // | "while" "(" <exp> ")" <statement>
    // | "do" <statement> "while" "(" <exp> ")" ";"
    // | "for" "(" [ <for-init> | ";" ] [ <exp> ] ";" [ <exp> ] ")" <statement>
    // | ";"
    Stmt parseStatement();

    // <exp> ::= <factor> | <exp> <binop> <exp> | <exp> "?" <exp> ":" <exp>
    Expr parseExpr(int minimumPrecedence = 0);

    // <factor> ::= <unop> <factor> | ( "++" | "--" ) <factor> | <primary> { "++" | "--" } | <identifier> "(" [ <exp> { "," <exp> } ] ")"
    Factor parseFactor();

    // <primary> ::= <int> | <identifier> | "(" <exp> ")"
    Factor parsePrimary();

    // <identifier>
    Identifier_ parseIdentifier();

    // <binop> ::= 
    // | "&" | "|" | "^"
    // | "&=" | "|=" | "^="
    // | "+" | "-" | "*" | "/" | "%" | "<<" | ">>"
    // | "+=" | "-=" | "*=" | "/=" | "%=" | "<<=" | ">>="
    // | "&&" | "||"
    // | "==" | "!=" | ">" | "<" | ">=" | "<="
    // | "="
    BinaryOp parseBinop();

    // <unop> ::= "-" | "~" | "!"
    Unary parseUnop();

};


#endif