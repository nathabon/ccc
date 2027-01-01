#include <iostream>
#include <utility>

#include "parser.hpp"
#include "semantic.hpp"


// MARK: VariableResolution
std::map<Identifier_, IdentifierEntry> createNewScopeDict(const std::map<Identifier_, IdentifierEntry>& dict) {
    std::map<Identifier_, IdentifierEntry> newDict = {};
    for (auto& entry : dict) {
        newDict.insert({entry.first, {entry.second.name, false, entry.second.hasExternalLinkage}});
    }

    return newDict;
}


Identifier_ VariableResolution::makeTemp(std::string name) {
    return name + "." + std::to_string(temp++);
}

void VariableResolution::identifierResolution(Identifier_& name, std::map<Identifier_, IdentifierEntry>& dict) { 
    if (dict.count(name) && dict.at(name).isFromCurrentScope) throw std::runtime_error("Var " + name + " already declared");

    Identifier_ newName = makeTemp(name);
    std::optional<Expr> init = std::nullopt;
    dict.insert_or_assign(name, IdentifierEntry{newName, true, false});
    name = newName;
}

void VariableResolution::identifierResolution(Constant&, std::map<Identifier_, IdentifierEntry>&) { }

void VariableResolution::identifierResolution(Unary& u, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(*u.value, dict);
}

void VariableResolution::identifierResolution(Binary& b, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(*b.left, dict);
    identifierResolution(*b.right, dict);
}

void VariableResolution::identifierResolution(Var& var, std::map<Identifier_, IdentifierEntry>& dict) {
    if (dict.count(var.name)) var.name = dict.at(var.name).name;
    else throw std::runtime_error("Variable " + var.name + " does not exist");
}

void VariableResolution::identifierResolution(VarAssign& var, std::map<Identifier_, IdentifierEntry>& dict) {
    // For left, only variable
    if (Var* v = std::get_if<Var>(&var.left->node)) identifierResolution(*v, dict);
    else throw std::runtime_error("Invalid asignment");
    // For right
    identifierResolution(*var.right, dict);
}

void VariableResolution::identifierResolution(Condition& cond, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(*cond.condition, dict);
    identifierResolution(*cond.then, dict);
    identifierResolution(*cond.else_, dict);
}

void VariableResolution::identifierResolution(FunctionCall& func, std::map<Identifier_, IdentifierEntry>& dict) {
    if (dict.count(func.name)) {
        func.name = dict.at(func.name).name;
        for (Expr& arg : func.args)
            identifierResolution(arg, dict);
    }
    else throw std::runtime_error("Funciton " + func.name + " not in scope or does not exist");
}

void VariableResolution::identifierResolution(Expr& exp, std::map<Identifier_, IdentifierEntry>& dict) {
    std::visit([this, &dict](auto& e) { identifierResolution(e, dict); }, exp.node);
}

void VariableResolution::identifierResolution(Return& r, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(r.value, dict);
}

void VariableResolution::identifierResolution(Null&, std::map<Identifier_, IdentifierEntry>&) {}
void VariableResolution::identifierResolution(Continue&, std::map<Identifier_, IdentifierEntry>&) {}
void VariableResolution::identifierResolution(Break&, std::map<Identifier_, IdentifierEntry>&) {}

void VariableResolution::identifierResolution(While& w, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(w.condition, dict);
    identifierResolution(*w.body, dict);
}

void VariableResolution::identifierResolution(DoWhile& w, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(*w.body, dict);
    identifierResolution(w.condition, dict);
}

void VariableResolution::identifierResolution(For& f, std::map<Identifier_, IdentifierEntry>& dict) {
    std::map<Identifier_, IdentifierEntry> newDict = createNewScopeDict(dict);
    if (f.init.has_value()) {
        std::visit([this, &newDict](auto& init) { identifierResolution(init, newDict); }, f.init.value());
    }   
    if (f.condition.has_value()) identifierResolution(f.condition.value(), newDict);
    if (f.post.has_value()) identifierResolution(f.post.value(), newDict);
    identifierResolution(*f.body, newDict);
}

void VariableResolution::identifierResolution(If& i, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(i.condition, dict);
    identifierResolution(*i.then, dict);
    if (i.else_.has_value()) identifierResolution(*i.else_.value(), dict);
}

void VariableResolution::identifierResolution(Stmt& s, std::map<Identifier_, IdentifierEntry>& dict) {
    std::visit([this, &dict](auto& e) { identifierResolution(e, dict); }, s.node);
}

void VariableResolution::identifierResolution(VarDecl& var, std::map<Identifier_, IdentifierEntry>& dict) {
    identifierResolution(var.name, dict);

    if (var.init.has_value()) {
        identifierResolution(*var.init.value(), dict);
    }
}

void VariableResolution::identifierResolution(BlockItem& block, std::map<Identifier_, IdentifierEntry>& dict) {
    std::visit([this, &dict](auto& b) { identifierResolution(b, dict); }, block);
}

void VariableResolution::identifierResolution(Block& block, std::map<Identifier_, IdentifierEntry>& dict) {
    std::map<Identifier_, IdentifierEntry> newDict = createNewScopeDict(dict);

    for (BlockItem& item : block.items) identifierResolution(item, newDict);
}

void VariableResolution::identifierResolution(FuncDecl& func, std::map<Identifier_, IdentifierEntry>& dict, bool isTopLevel) {
    if (dict.count(func.name)) {
        IdentifierEntry entry = dict.at(func.name);
        if (entry.isFromCurrentScope && !entry.hasExternalLinkage) {
            throw std::runtime_error("Function " + func.name + " already declared");
        }
    }

    dict.insert_or_assign(func.name, IdentifierEntry{func.name, true, true});

    std::map<Identifier_, IdentifierEntry> newDict = createNewScopeDict(dict);

    for (Identifier_& arg : func.args) {
        identifierResolution(arg, newDict);
    }

    if (!isTopLevel && func.body.has_value()) throw std::runtime_error("cannot allow nested functions");
    if (func.body.has_value()) identifierResolution(*func.body.value(), newDict);
}

void VariableResolution::identifierResolution(Declaration& decl, std::map<Identifier_, IdentifierEntry>& dict) {
    std::visit([this, &dict](auto& d) { identifierResolution(d, dict); }, decl);
}

void VariableResolution::identifierResolution(Program& p) {
    std::map<Identifier_, IdentifierEntry> dict = {};
    for (FuncDecl& func : p.functions) identifierResolution(func, dict, true);
}

// MARK: TypeChecking
template <typename T>
void TypeChecking::typeChecking(std::unique_ptr<T>& t, std::map<Identifier_, Type>& dict) {
    typeChecking(*t, dict);
}

void TypeChecking::typeChecking(Constant&, std::map<Identifier_, Type>&) {}

void TypeChecking::typeChecking(Unary& u, std::map<Identifier_, Type>& dict) {
    typeChecking(*u.value, dict);
}

void TypeChecking::typeChecking(Binary& b, std::map<Identifier_, Type>& dict) {
    typeChecking(*b.left, dict);
    typeChecking(*b.right, dict);
}

void TypeChecking::typeChecking(Var& var, std::map<Identifier_, Type>& dict) {
    if (dict.count(var.name)) {
        if (auto* type = std::get_if<Int>(&dict.at(var.name))) {}
        else throw std::runtime_error("Function name used as variable");
    }
}

void TypeChecking::typeChecking(VarAssign& var, std::map<Identifier_, Type>& dict) {
    typeChecking(var.right, dict);
}

void TypeChecking::typeChecking(FunctionCall& func, std::map<Identifier_, Type>& dict) {
    if (auto* t = std::get_if<Int>(&dict.at(func.name)))
        throw std::runtime_error("Variable name used as function call");

    FuncType funcType = *std::get_if<FuncType>(&dict.at(func.name));

    if (funcType.paramCount != func.args.size())
        throw std::runtime_error("Wrong number of arguments");

    for (Expr& e : func.args)
        typeChecking(e, dict);

}

void TypeChecking::typeChecking(Condition& cond, std::map<Identifier_, Type>& dict) {
    typeChecking(*cond.condition, dict);
    typeChecking(*cond.then, dict);
    typeChecking(*cond.else_, dict);
}

void TypeChecking::typeChecking(Expr& exp, std::map<Identifier_, Type>& dict) {
    std::visit([this, &dict](auto& e) { typeChecking(e, dict); }, exp.node);
}

void TypeChecking::typeChecking(Return& r, std::map<Identifier_, Type>& dict) {
    typeChecking(r.value, dict);
}

void TypeChecking::typeChecking(Null&, std::map<Identifier_, Type>&) {}
void TypeChecking::typeChecking(Continue&, std::map<Identifier_, Type>&) {}
void TypeChecking::typeChecking(Break&, std::map<Identifier_, Type>&) {}

void TypeChecking::typeChecking(VarDecl& var, std::map<Identifier_, Type>& dict) {
    dict.insert({var.name, Int{}});

    if (var.init.has_value()) {
        typeChecking(*var.init.value(), dict);
    }
}

void TypeChecking::typeChecking(If& i, std::map<Identifier_, Type>& dict) {
    typeChecking(i.condition, dict);
    typeChecking(i.then, dict);
    if (i.else_.has_value()) typeChecking(i.else_.value(), dict);
}

void TypeChecking::typeChecking(While& w, std::map<Identifier_, Type>& dict) {
    typeChecking(w.condition, dict);
    typeChecking(*w.body, dict);
}

void TypeChecking::typeChecking(DoWhile& w, std::map<Identifier_, Type>& dict) {
    typeChecking(w.condition, dict);
    typeChecking(w.body, dict);
}

void TypeChecking::typeChecking(ForInit& f, std::map<Identifier_, Type>& dict) {
    std::visit([this, &dict](auto& f) { typeChecking(f, dict); }, f);
}

void TypeChecking::typeChecking(For& f, std::map<Identifier_, Type>& dict) {
    if (f.init.has_value()) typeChecking(f.init.value(), dict);
    if (f.condition.has_value()) typeChecking(f.condition.value(), dict);
    if (f.post.has_value()) typeChecking(f.post.value(), dict);
    typeChecking(f.body, dict);
}

void TypeChecking::typeChecking(Stmt& s, std::map<Identifier_, Type>& dict) {
    std::visit([this, &dict](auto& e) { typeChecking(e, dict); }, s.node);
}

void TypeChecking::typeChecking(Declaration& decl, std::map<Identifier_, Type>& dict) {
    std::visit([this, &dict](auto& d) { typeChecking(d, dict); }, decl);
}

void TypeChecking::typeChecking(BlockItem& block, std::map<Identifier_, Type>& dict) {
    std::visit([this, &dict](auto& b) { typeChecking(b, dict); }, block);
}

void TypeChecking::typeChecking(Block& block, std::map<Identifier_, Type>& dict) {
    for (BlockItem& item : block.items) typeChecking(item, dict);
}
void TypeChecking::typeChecking(FuncDecl& func, std::map<Identifier_, Type>& dict) {
    FuncType funcType{(int)func.args.size()};
    bool hasBody = func.body.has_value();
    bool alreadyDefined = false;

    if (dict.count(func.name)) {
        FuncType* oldType = std::get_if<FuncType>(&dict.at(func.name));
        if (oldType->paramCount != funcType.paramCount)
            throw std::runtime_error("Incompatible function declaration");
        alreadyDefined = oldType->defined;
        if (alreadyDefined && hasBody)
            throw std::runtime_error("Function defined more than once");
    }

    dict.insert({func.name, FuncType{(int)func.args.size(), alreadyDefined || hasBody}});

    if (hasBody) {
        for (Identifier_ arg : func.args)
            dict.insert({arg, Int{}});
        typeChecking(func.body.value(), dict);
    }
}

void TypeChecking::typeChecking(Program& p) {
    std::map<Identifier_, Type> dict = {};
    for (FuncDecl& func : p.functions) typeChecking(func, dict);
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
    loopLabeling(*f.body, f.label);
}

void LoopLabeling::loopLabeling(Stmt& s, std::string label) {
    std::visit([this, &label](auto& node) { loopLabeling(node, label); }, s.node);
}

void LoopLabeling::loopLabeling(BlockItem& block, std::string label) {
    if (auto* stmt = std::get_if<Stmt>(&block)) loopLabeling(*stmt, label);
}
void LoopLabeling::loopLabeling(Block& block, std::string label) {
    for (BlockItem& item : block.items) loopLabeling(item, label);
}
void LoopLabeling::loopLabeling(FuncDecl& func, std::string) {
    if (func.body.has_value()) loopLabeling(*func.body.value());
}

void LoopLabeling::loopLabeling(Program& p) {
    for (FuncDecl& func : p.functions) loopLabeling(func);
}

// MARK: semantic analysis

void semanticAnalysis(Program& p) {
    VariableResolution res = VariableResolution();
    res.identifierResolution(p);

    TypeChecking typeCheck = TypeChecking();
    typeCheck.typeChecking(p);

    LoopLabeling l = LoopLabeling();
    l.loopLabeling(p);
}