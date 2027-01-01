#ifndef __SEMANTIC__

#define __SEMANTIC__

#include <iostream>
#include <utility>

#include "parser.hpp"

struct IdentifierEntry {
    Identifier_ name;
    bool isFromCurrentScope;
    bool hasExternalLinkage;
};

class VariableResolution {
private: 
    int temp = 0;

    Identifier_ makeTemp(std::string name = "var");

    void identifierResolution(Identifier_& c,     std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Constant& c,        std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Unary& u,           std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Binary& b,          std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Var& var,           std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(VarAssign& var,     std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Condition& cond,    std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(FunctionCall& func, std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Expr& exp,          std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Return& r,          std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Null& r,            std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Continue& r,        std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Break& r,           std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(VarDecl& var,       std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(If& i,              std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(While& w,           std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(DoWhile& w,         std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(For& i,             std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Stmt& s,            std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(BlockItem& block,   std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(Block& block,       std::map<Identifier_, IdentifierEntry>& dict);
    void identifierResolution(FuncDecl& func,     std::map<Identifier_, IdentifierEntry>& dict, bool isTopLevel = false);
    void identifierResolution(Declaration& decl,  std::map<Identifier_, IdentifierEntry>& dict);

public:
    VariableResolution() { }

    void identifierResolution(Program& p);
};

using Int = int32_t;

struct FuncType {
    int paramCount;
    bool defined;
};

using Type = std::variant<Int, FuncType>;


class TypeChecking {
private: 

    template <typename T>
    void typeChecking(std::unique_ptr<T>& t, std::map<Identifier_, Type>& dict);    
    void typeChecking(Constant& c,         std::map<Identifier_, Type>& dict);
    void typeChecking(Unary& u,            std::map<Identifier_, Type>& dict);
    void typeChecking(Binary& b,           std::map<Identifier_, Type>& dict);
    void typeChecking(Var& var,            std::map<Identifier_, Type>& dict);
    void typeChecking(VarAssign& var,      std::map<Identifier_, Type>& dict);
    void typeChecking(Condition& cond,     std::map<Identifier_, Type>& dict);
    void typeChecking(FunctionCall& cond,  std::map<Identifier_, Type>& dict);
    void typeChecking(Expr& exp,           std::map<Identifier_, Type>& dict);
    void typeChecking(Return& r,           std::map<Identifier_, Type>& dict);
    void typeChecking(Null& r,             std::map<Identifier_, Type>& dict);
    void typeChecking(Continue& r,         std::map<Identifier_, Type>& dict);
    void typeChecking(Break& r,            std::map<Identifier_, Type>& dict);
    void typeChecking(VarDecl& var,        std::map<Identifier_, Type>& dict);
    void typeChecking(If& i,               std::map<Identifier_, Type>& dict);
    void typeChecking(While& w,            std::map<Identifier_, Type>& dict);
    void typeChecking(DoWhile& w,          std::map<Identifier_, Type>& dict);
    void typeChecking(For& f,              std::map<Identifier_, Type>& dict);
    void typeChecking(ForInit& f,          std::map<Identifier_, Type>& dict);
    void typeChecking(Stmt& s,             std::map<Identifier_, Type>& dict);
    void typeChecking(Declaration& s,      std::map<Identifier_, Type>& dict);
    void typeChecking(BlockItem& block,    std::map<Identifier_, Type>& dict);
    void typeChecking(Block& block,        std::map<Identifier_, Type>& dict);
    void typeChecking(FuncDecl& func,      std::map<Identifier_, Type>& dict);

public:
    TypeChecking() { }

    void typeChecking(Program& p);
};

class LoopLabeling {
private: 
    int temp = 0;

    void loopLabeling(Constant& c,      std::string label = "");
    void loopLabeling(Unary& u,         std::string label = "");
    void loopLabeling(Binary& b,        std::string label = "");
    void loopLabeling(Var& var,         std::string label = "");
    void loopLabeling(VarAssign& var,   std::string label = "");
    void loopLabeling(Condition& cond,  std::string label = "");
    void loopLabeling(Expr& exp,        std::string label = "");
    void loopLabeling(Return& r,        std::string label = "");
    void loopLabeling(Null& r,          std::string label = "");
    void loopLabeling(Continue& r,      std::string label = "");
    void loopLabeling(Break& r,         std::string label = "");
    void loopLabeling(VarDecl& var,     std::string label = "");
    void loopLabeling(If& i,            std::string label = "");
    void loopLabeling(While& w,         std::string label = "");
    void loopLabeling(DoWhile& w,       std::string label = "");
    void loopLabeling(For& f,           std::string label = "");
    void loopLabeling(Stmt& s,          std::string label = "");
    void loopLabeling(BlockItem& block, std::string label = "");
    void loopLabeling(Block& block,     std::string label = "");
    void loopLabeling(FuncDecl& func,   std::string label = "");

public:
    LoopLabeling() { }

    void loopLabeling(Program& p);
};

void semanticAnalysis(Program& p);


#endif