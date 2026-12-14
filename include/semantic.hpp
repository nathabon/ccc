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
    void variableResolution(VarDecl& var,     std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(If& i,            std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Stmt& s,          std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(BlockItem& block, std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Block& block,     std::map<Identifier_, std::pair<Identifier_, bool>>& dict);
    void variableResolution(Function& func,   std::map<Identifier_, std::pair<Identifier_, bool>>& dict);

public:
    VariableResolution() { }

    void variableResolution(Program& p);
};

void semanticAnalysis(Program& p);


#endif