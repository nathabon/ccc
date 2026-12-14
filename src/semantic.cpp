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

void VariableResolution::variableResolution(Continue&, std::map<Identifier_, std::pair<Identifier_, bool>>&) { }

void VariableResolution::variableResolution(Break&, std::map<Identifier_, std::pair<Identifier_, bool>>&) { }

void VariableResolution::variableResolution(While& w, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(w.condition, dict);
    variableResolution(*w.body, dict);
}

void VariableResolution::variableResolution(DoWhile& w, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    variableResolution(*w.body, dict);
    variableResolution(w.condition, dict);
}

// void VariableResolution::variableResolution(ForInit& f, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
//     std::visit([this, &dict](auto& e) { variableResolution(e, dict); }, f);
// }

void VariableResolution::variableResolution(For& f, std::map<Identifier_, std::pair<Identifier_, bool>>& dict) {
    std::map<Identifier_, std::pair<Identifier_, bool>> newDict = {};
    for (auto& entry : dict) {
        newDict.insert({entry.first, {entry.second.first, false}});
    }
    if (f.init.has_value()) {
        std::visit([this, &newDict](auto& init) { variableResolution(init, newDict); }, f.init.value());
    }   
    if (f.condition.has_value()) variableResolution(f.condition.value(), newDict);
    if (f.post.has_value()) variableResolution(f.post.value(), newDict);
    variableResolution(*f.body, newDict);
}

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

// MARK: LoopLabeling
void LoopLabeling::loopLabeling(Constant&, std::string) {}
void LoopLabeling::loopLabeling(Unary&, std::string) {}
void LoopLabeling::loopLabeling(Binary&, std::string) {}
void LoopLabeling::loopLabeling(Var&, std::string) {}
void LoopLabeling::loopLabeling(VarAssign&, std::string) {}
void LoopLabeling::loopLabeling(Condition&, std::string) {}
void LoopLabeling::loopLabeling(Expr&, std::string) {}
void LoopLabeling::loopLabeling(Return&, std::string) {}
void LoopLabeling::loopLabeling(Null&, std::string) {}
void LoopLabeling::loopLabeling(VarDecl&, std::string) {}

void LoopLabeling::loopLabeling(If& i, std::string label) { 
    loopLabeling(*i.then, label);
    if (i.else_.has_value()) loopLabeling(*i.else_.value(), label);
}

void LoopLabeling::loopLabeling(Continue& c, std::string label) {
    if (label == "") throw std::runtime_error("Continue keyword should not be outside loop");

    c.label = label;
}

void LoopLabeling::loopLabeling(Break& r, std::string label) {
    if (label == "") throw std::runtime_error("Break keyword should not be outside loop");

    r.label = label;
}

void LoopLabeling::loopLabeling(While& w, std::string) {
    w.label = "while_" + std::to_string(temp++);
    loopLabeling(*w.body, w.label);
}

void LoopLabeling::loopLabeling(DoWhile& w, std::string) {
    w.label = "dowhile_" + std::to_string(temp++);
    loopLabeling(*w.body, w.label);
}

void LoopLabeling::loopLabeling(For& f, std::string) {
    f.label = "for_" + std::to_string(temp++);
    // std::cout << "setting label to " << f.label;
    loopLabeling(*f.body, f.label);
}

void LoopLabeling::loopLabeling(Stmt& s, std::string label) {
    // std::cout << "receiving " << label;
    std::visit([this, &label](auto& node) { loopLabeling(node, label); }, s.node);
}

void LoopLabeling::loopLabeling(BlockItem& block, std::string label) {
    if (auto* stmt = std::get_if<Stmt>(&block)) loopLabeling(*stmt, label);
}
void LoopLabeling::loopLabeling(Block& block, std::string label) {
    for (BlockItem& item : block.items) loopLabeling(item, label);
}
void LoopLabeling::loopLabeling(Function& func, std::string) {
    loopLabeling(func.body);
}

void LoopLabeling::loopLabeling(Program& p) {
    loopLabeling(p.function);
}

// MARK: semantic analysis

void semanticAnalysis(Program& p) {
    VariableResolution res = VariableResolution();
    res.variableResolution(p);

    LoopLabeling l = LoopLabeling();
    l.loopLabeling(p);
}