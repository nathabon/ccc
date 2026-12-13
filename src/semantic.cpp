#include <iostream>

#include "parser.hpp"
#include "semantic.hpp"


// MARK: VariableResolution

Identifier_ VariableResolution::makeTemp(std::string name) {
    return name + "." + std::to_string(temp++);
}

void VariableResolution::variableResolution(Constant&) { }

void VariableResolution::variableResolution(Unary& u) {
    variableResolution(*u.value);
}

void VariableResolution::variableResolution(Binary& b) {
    variableResolution(*b.left);
    variableResolution(*b.right);
}

void VariableResolution::variableResolution(Var& var) {
    if (dict.count(var.name)) var.name = dict.at(var.name);
    else throw std::runtime_error("Variable " + var.name + " does not exist");
}

void VariableResolution::variableResolution(VarAssign& var) {
    // For left, only variable
    if (Var* v = std::get_if<Var>(&var.left->node)) variableResolution(*v);
    else throw std::runtime_error("Invalid asignment");
    // For right
    variableResolution(*var.right);
}


void VariableResolution::variableResolution(Expr& exp) {
    std::visit([this](auto& e) { variableResolution(e); }, exp.node);
}

void VariableResolution::variableResolution(Return& r) {
    variableResolution(r.value);
}

void VariableResolution::variableResolution(Null&) { }

void VariableResolution::variableResolution(Stmt& s) {
    std::visit([this](auto& e) { variableResolution(e); }, s.node);
}

void VariableResolution::variableResolution(VarDecl& var) {
    if (dict.count(var.name)) throw std::runtime_error("Var " + var.name + " already declared");

    Identifier_ name = makeTemp(var.name);
    dict.insert({var.name, name});
    var.name = name;
    std::optional<Expr> init = std::nullopt;
    if (var.init.has_value()) {
        variableResolution(*var.init.value());
    }
}

void VariableResolution::variableResolution(BlockItem& block) {
    std::visit([this](auto& b) { variableResolution(b); }, block);
}

void VariableResolution::variableResolution(Function& func) {
    for (BlockItem& block : func.body) {
        variableResolution(block);
    }
}

void VariableResolution::variableResolution(Program& p) {
    variableResolution(p.function);
}

// MARK: semantic analysis

void semanticAnalysis(Program& p) {
    VariableResolution res = VariableResolution();

    res.variableResolution(p);
}