#include <iostream>

#include "tac.hpp"
#include "parser.hpp"

// MARK: TAC

// std::ostream& operator<<(std::ostream& out, const TacConstant c) {
//     return out << "TConstant(" << c.value << ")";
// }

// std::ostream& operator<<(std::ostream& out, const TacVariable v) {
//     return out << "TVariable(" << v.name << ")";
// }

// std::ostream& operator<<(std::ostream& out, const TacValue v) {
//     return std::visit([&out](const auto& e) -> std::ostream& { return out << e; }, v);
// }

// std::ostream& operator<<(std::ostream& out, const TacReturn r) {
//     return out << "TReturn(" << r.value << ")";
// }

// std::ostream& operator<<(std::ostream& out, const TacUnary u) {
//     return out << "TUnary(" << (int)u.op << ", " << u.src << ")";
// }

// // std::ostream& operator<<(std::ostream& out, const TacBinary b) {
// //     return out << "TBinary(" << b.dst << b.op <<
// // }

// std::ostream& operator<<(std::ostream& out, const TacCopy c) {
//     return out << c.dst << " = " << c.src;
// }
// // std::ostream& operator<<(std::ostream& out, const TacLabel l);

// std::ostream& operator<<(std::ostream& out, const TacInstruction i) {
//     return std::visit([&out](const auto& e) -> std::ostream& { return out << e; }, i);
// }

// std::ostream& operator<<(std::ostream& out, const TacFunctionDefinition f) {
//     out << "TFunc(" << f.name << " -> [";
//     for (std::size_t i = 0; i < f.instructions.size(); ++i) {
//         if (i != 0) out << ", ";
//         out << f.instructions[i];
//     }
//     return out << "])";
// }

// std::ostream& operator<<(std::ostream& out, const TacProgram p) {
//     for (const TacFunctionDefinition& f : p.functions) out << f << "\n";

//     return out;
// }

// MARK: TacGenerator

TacInstruction TacGenerator::push(const TacInstruction& inst) {
    instructions.push_back(inst);

    return inst;
}

TacVariable TacGenerator::makeTemp() {
    return TacVariable{"tmp." + std::to_string(tempCounter++)};
}

TacValue TacGenerator::gen(const Constant& constant) {
    return TacConstant{constant.value};
}

TacValue TacGenerator::gen(const Unary& unary) {
    TacValue src = gen(*unary.value);
    TacVariable dst = makeTemp();
    push(TacUnary{unary.op, dst, src});
    return dst;
}

TacValue TacGenerator::gen(const VarAssign& var) {
    TacValue res = gen(*var.right);
    TacVariable v;
    if (Var* v_ = std::get_if<Var>(&var.left->node)) v = TacVariable(v_->name);
    else throw std::runtime_error("Expr should not be in left or var assign");

    // compound assignment
    if (var.op.has_value()) {
        push(TacBinary(var.op.value(), v, v, res));
    } else {
        push(TacCopy(v, res));
    }

    return v;
} 

TacValue TacGenerator::gen(const Var& var) {
    return TacVariable{var.name};
}

// TODO: make on func for both 
// TODO: optimise better conditions

TacValue TacGenerator::genAnd(const Expr& left, const Expr& right) {
    TacVariable result = makeTemp();
    std::string labelFalseName = "false_label" + std::to_string(labelCounter++);
    std::string labelEndName = "end_label" + std::to_string(labelCounter);

    // left expression
    TacValue a = gen(left);
    TacJumpIfZero jump1{a, labelFalseName};
    push(jump1);

    // right expression
    TacValue b = gen(right);
    TacJumpIfZero jump2{b, labelFalseName};
    push(jump2);

    // true
    TacCopy res1{result, TacConstant(1)};
    TacJump jumpE{labelEndName};
    push(res1);
    push(jumpE);

    // false
    TacLabel labelFalse{labelFalseName};
    TacCopy res2{result, TacConstant(0)};
    push(labelFalse);
    push(res2);

    // end
    TacLabel labelEnd{labelEndName};
    push(labelEnd);

    return result;
}

TacValue TacGenerator::genOr(const Expr& left, const Expr& right) {
    TacVariable result = makeTemp();
    std::string labelTrueName = "true_label" + std::to_string(labelCounter++);
    std::string labelEndName = "end_label" + std::to_string(labelCounter);

    // left expression
    TacValue a = gen(left);
    TacJumpIfNotZero jump1{a, labelTrueName};
    push(jump1);

    // right expression
    TacValue b = gen(right);
    TacJumpIfNotZero jump2{b, labelTrueName};
    push(jump2);

    // false
    TacCopy res2{result, TacConstant(0)};
    TacJump jumpE{labelEndName};
    push(res2);
    push(jumpE);

    // true
    TacLabel labelTrue{labelTrueName};
    TacCopy res1{result, TacConstant(1)};
    
    push(labelTrue);
    push(res1);

    // end
    TacLabel labelEnd{labelEndName};
    push(labelEnd);

    return result;
}

TacValue TacGenerator::gen(const Binary& binary) {
    switch (binary.op)
    {
    case BinaryOp::And: return genAnd(*binary.left, *binary.right);
    case BinaryOp::Or:  return genOr(*binary.left, *binary.right);
    
    default:
       TacValue a = gen(*binary.left);
        TacValue b = gen(*binary.right);
        
        TacVariable dst = makeTemp();
        if (binary.op == BinaryOp::Assign) {
            if (const Var* var = std::get_if<Var>(&binary.left->node)) dst = TacVariable{var->name};
            else throw std::runtime_error("Assignment target must be a variable");
        }
        push(TacBinary{binary.op, dst, a, b});
        return dst;
    }
}

TacValue TacGenerator::gen(const Condition& cond) {
    TacValue c = gen(*cond.condition);
    std::string nameEnd = "end" + std::to_string(labelCounter);
    std::string nameElse = "else" + std::to_string(labelCounter);
    TacVariable res{"tmp." + std::to_string(tempCounter++)};

    // true -> if
    TacJumpIfZero jmpIf{c, nameElse};
    push(jmpIf);
    TacValue res1 = gen(*cond.then);
    TacCopy copy1{res, res1};
    TacJump jmp(nameEnd);
    push(copy1);
    push(jmp);

    // false -> else
    TacLabel lbl{nameElse};
    push(lbl);
    TacValue res2 = gen(*cond.else_);
    TacCopy copy2{res, res2};
    push(copy2);

    // end
    TacLabel lblEnd{nameEnd};
    push(lblEnd);

    return res;
}

TacValue TacGenerator::gen(const FunctionCall& func) {
    std::vector<TacValue> args;
    for (const Expr& arg : func.args)
        args.push_back(gen(arg));
    
    TacVariable res = makeTemp();
    push(TacFunctionCall(func.name, args, res));
    return res;
}

TacValue TacGenerator::gen(const Expr& expr) {
    return std::visit([this](const auto& e) -> TacValue{return gen(e);}, expr.node);
}

void TacGenerator::gen(const Null&) { }

void TacGenerator::gen(const Continue& c) {
    push(TacJump("continue_" + c.label));
}

void TacGenerator::gen(const Break& b) {
    push(TacJump("break_" + b.label));
}

void TacGenerator::gen(const Return& ret) {
    TacValue v = gen(ret.value);
    push(TacReturn{ v });
}

void TacGenerator::gen(const If& i) {
    TacValue c = gen(i.condition);
    std::string nameEnd = "end" + std::to_string(labelCounter++);
    std::string nameElse = "else" + std::to_string(labelCounter++);

    // true -> if
    TacJumpIfZero jmpIf{c, nameElse};
    push(jmpIf);
    gen(*i.then);
    TacJump jmp(nameEnd);
    push(jmp);

    // false -> else
    TacLabel lbl{nameElse};
    push(lbl);
    if (i.else_.has_value()) {
        gen(*i.else_.value());
    }

    // end
    TacLabel lblEnd{nameEnd};
    push(lblEnd);
}

void TacGenerator::gen(const ForInit& f) {
    std::visit([this](const auto& e) { gen(e); }, f);
}

void TacGenerator::gen(const For& f) {
    // Init
    if (f.init.has_value()) gen(f.init.value());
    

    // Condition
    push(TacLabel("continue." + f.label));
    if (f.condition.has_value()) {
        TacValue a = gen(f.condition.value());
        push(TacJumpIfZero(a, "break." + f.label));
    }

    // Body
    gen(*f.body);

    // Post
    if (f.post.has_value()) {
        gen(f.post.value());
    }
    push(TacJump("continue." + f.label));

    // End
    push(TacLabel("break." + f.label));
}

void TacGenerator::gen(const While& w) {
    // Condition
    push(TacLabel("continue." + w.label));
    TacValue a = gen(w.condition);
    push(TacJumpIfZero(a, "break_" + w.label));

    // Body
    gen(*w.body);
    push(TacJump("continue." + w.label));
 
    // End
    push(TacLabel("break." + w.label));
}

void TacGenerator::gen(const DoWhile& w) {
    // Begin
    TacLabel beginLabel{"begin." + w.label};
    push(beginLabel);

    // Body
    push(TacLabel("continue." + w.label));
    gen(*w.body);

    // Condition
    TacValue a = gen(w.condition);
    push(TacJumpIfNotZero(a, beginLabel.name));
    push(TacLabel("break." + w.label));
}

void TacGenerator::gen(const Stmt& stmt) {
    std::visit([this](const auto& s) { gen(s); }, stmt.node);
}

void TacGenerator::gen(const VarDecl& var) {
    // only emits if init
    if (!var.init.has_value()) return;

    TacValue value = gen(*var.init.value());
    push(TacCopy(TacVariable(var.name), value));
}

void TacGenerator::gen(const Declaration& decl) {
    std::visit([this](const auto& d) { gen(d); }, decl);
}

void TacGenerator::gen(const BlockItem& block) {
    std::visit([this](const auto& s) { gen(s); }, block);
}

void TacGenerator::gen(const Block& block) {
    for (const BlockItem& item : block.items) gen(item);
}

TacFunctionDefinition TacGenerator::gen(const FuncDecl& func) {
    if (!func.body.has_value()) throw std::runtime_error("Empty function") ;
    tempCounter = 0;
    instructions.clear();

    gen(*func.body.value());

    // return 0 at the end if not specified
    push(TacReturn(TacConstant(0)));
    
    TacFunctionDefinition f{ func.name, func.args, std::move(instructions) };
    instructions.clear();
    return f;
}

TacProgram TacGenerator::generate(const Program& prog) {
    std::vector<TacFunctionDefinition> functions;
    for (const FuncDecl& func : prog.functions) {
        if (func.body.has_value()) functions.push_back(gen(func));
    }

    return TacProgram{ functions };
}