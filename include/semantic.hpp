#ifndef __SEMANTIC__

#define __SEMANTIC__

#include <iostream>
#include "parser.hpp"


class VariableResolution {
private: 
    std::map<Identifier_, Identifier_> dict;
    int temp = 0;

    Identifier_ makeTemp(std::string name = "var");

    void variableResolution(Constant& c);
    void variableResolution(Unary& u);
    void variableResolution(Binary& b);
    void variableResolution(Var& var);
    void variableResolution(VarAssign& var);
    void variableResolution(Expr& exp);
    void variableResolution(Return& r);
    void variableResolution(Null& r);
    void variableResolution(VarDecl& var);
    void variableResolution(Stmt& s);
    void variableResolution(BlockItem& block);
    void variableResolution(Function& func);

public:
    VariableResolution() : dict({}) {};

    void variableResolution(Program& p);
};

void semanticAnalysis(Program& p);


#endif