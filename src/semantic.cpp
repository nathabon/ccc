#include <iostream>
#include <utility>

#include "parser.hpp"
#include "semantic.hpp"


// MARK: VariableResolution

Identifier_ VariableResolution::makeTemp(std::string name) {
    return name + "." + std::to_string(temp++);
}

void VariableResolution::variableResolution(Constant&, std::map<Identifier_, std::pair<Identifier_, bool>>&) { }

void VariableResolution::variableResolution(Unary& u, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(*u.value, dict);
}

void VariableResolution::variableResolution(Binary& b, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(*b.left, dict);
    variableResolution(*b.right, dict);
}

void VariableResolution::variableResolution(Var& var, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    if (dict.count(var.name)) var.name = dict.at(var.name).first;
    else throw std::runtime_error("Variable " + var.name + " does not exist");
}

void VariableResolution::variableResolution(VarAssign& var, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    // For left, only variable
    if (Var* v = std::get_if<Var>(&var.left->node)) variableResolution(*v, dict);
    else throw std::runtime_error("Invalid asignment");
    // For right
    variableResolution(*var.right, dict);
}

void VariableResolution::variableResolution(Condition& cond, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(*cond.condition, dict);
    variableResolution(*cond.then, dict);
    variableResolution(*cond.else_, dict);
}

void VariableResolution::variableResolution(Expr& exp, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    std::visit([this, &dict](auto& e) { variableResolution(e, dict); }, exp.node);
}

void VariableResolution::variableResolution(Return& r, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(r.value, dict);
}

void VariableResolution::variableResolution(Null&, std::map<Identifier_, std::pair<Identifier_, bool>>&) { }

void VariableResolution::variableResolution(If& i, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(i.condition, dict);
    variableResolution(*i.then, dict);
    if (i.else_.has_value()) variableResolution(*i.else_.value(), dict);
}

void VariableResolution::variableResolution(Stmt& s, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    std::visit([this, &dict](auto& e) { variableResolution(e, dict); }, s.node);
}

void VariableResolution::variableResolution(VarDecl& var, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    if (dict.count(var.name) && dict.at(var.name).second) throw std::runtime_error("Var " + var.name + " already declared");

    Identifier_ name = makeTemp(var.name);
    std::optional<Expr> init = std::nullopt;
    if (var.init.has_value()) {
        variableResolution(*var.init.value(), dict);
    }
    dict.insert_or_assign(var.name, std::make_pair(name, true));
    var.name = name;
}

void VariableResolution::variableResolution(BlockItem& block, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    std::visit([this, &dict](auto& b) { variableResolution(b, dict); }, block);
}

void VariableResolution::variableResolution(Block& block, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    std::map<Identifier_, std::pair<Identifier_, bool>> newDict = {};
    for (auto& entry : dict) {
        newDict.insert({entry.first, {entry.second.first, false}});
        // entry.second.second = false;
    }

    for (BlockItem& item : block.items) variableResolution(item, newDict);
}

void VariableResolution::variableResolution(Function& func, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(func.body, dict);
}

void VariableResolution::variableResolution(Program& p) {
    std::map<Identifier_, std::pair<Identifier_, bool>> dict = {};
    variableResolution(p.function, dict);
}

// MARK: semantic analysis

void semanticAnalysis(Program& p) {
    VariableResolution res = VariableResolution();

    res.variableResolution(p);
}