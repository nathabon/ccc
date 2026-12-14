#ifndef __SEMANTIC__

#define __SEMANTIC__

#include <iostream>
#include <utility>

#include "parser.hpp"


class VariableResolution {
private: 
    int temp = 0;

    Identifier_ makeTemp(std::string name = "var");

    void variableResolution(Constant& c,      std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Unary& u,         std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Binary& b,        std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Var& var,         std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(VarAssign& var,   std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Condition& cond,  std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Expr& exp,        std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Return& r,        std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Null& r,          std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Continue& r,      std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Break& r,         std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(VarDecl& var,     std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(If& i,            std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(While& w,         std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(DoWhile& w,       std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(For& i,           std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Stmt& s,          std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(BlockItem& block, std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Block& block,     std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Function& func,   std::map<Identifier_, std::pair<Identifier_, bool>>& dict);

public:
    VariableResolution() { }

    void variableResolution(Program& p);
};

class LoopLabeling {
private: 
    int temp = 0;

    Identifier_ makeTemp(std::string name = "var");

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
    void loopLabeling(Function& func,   std::string label = "");

public:
    LoopLabeling() { }

    void loopLabeling(Program& p);
};

void semanticAnalysis(Program& p);


#endif