#include <iostream>

#include "tac.hpp"
#include "parser.hpp"

// MARK: TAC

std::ostream& operator<<(std::ostream& out, const TacConstant c) {
    return out << "TConstant(" << c.value << ")";
}

std::ostream& operator<<(std::ostream& out, const TacVariable v) {
    return out << "TVariable(" << v.name << ")";
}

std::ostream& operator<<(std::ostream& out, const TacValue v) {
    return std::visit([&out](const auto& e) -> std::ostream& { return out << e; }, v);
}

std::ostream& operator<<(std::ostream& out, const TacReturn r) {
    return out << "TReturn(" << r.value << ")";
}

std::ostream& operator<<(std::ostream& out, const TacUnary u) {
    return out << "TUnary(" << (int)u.op << ", " << u.src << ")";
}

// std::ostream& operator<<(std::ostream& out, const TacBinary b) {
//     return out << "TBinary(" << b.dst << b.op <<
// }

std::ostream& operator<<(std::ostream& out, const TacCopy c) {
    return out << c.dst << " = " << c.src;
}
// std::ostream& operator<<(std::ostream& out, const TacLabel l);

std::ostream& operator<<(std::ostream& out, const TacInstruction i) {
    return std::visit([&out](const auto& e) -> std::ostream& { return out << e; }, i);
}

std::ostream& operator<<(std::ostream& out, const TacFunction f) {
    out << "TFunc(" << f.name << " -> [";
    for (std::size_t i = 0; i < f.instructions.size(); ++i) {
        if (i != 0) out << ", ";
        out << f.instructions[i];
    }
    return out << "])";
}

std::ostream& operator<<(std::ostream& out, const TacProgram p) {
    for (const TacFunction& f : p.functions) out << f << "\n";

    return out;
}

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
    instructions.push_back(TacUnary{unary.op, dst, src});
    return dst;
}

// TODO: change name of labels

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
        instructions.push_back(TacBinary{binary.op, dst, a, b});
        return dst;
    }
    
}

TacValue TacGenerator::gen(const Factor& factor) {
    return std::visit([this](const auto& node) -> TacValue { return gen(node); }, factor.node);
}

TacValue TacGenerator::gen(const std::unique_ptr<Factor>& factor) {
    return gen(*factor);
}

TacValue TacGenerator::gen(const Expr& expr) {
    return std::visit([this](const auto& e) -> TacValue{return gen(e);}, expr.node);
}

void TacGenerator::gen(const Return& ret) {
    TacValue v = gen(ret.value);
    instructions.push_back(TacReturn{ v });
}

void TacGenerator::gen(const Stmt& stmt) {
    std::visit([this](const auto& s) { gen(s); }, stmt.node);
}


TacFunction TacGenerator::gen(const Function& func) {
    tempCounter = 0;
    instructions.clear();
    gen(func.body);
    TacFunction f{ func.name, std::move(instructions) };
    instructions.clear();
    return f;
}

TacProgram TacGenerator::generate(const Program& prog) {
    return TacProgram{ { gen(prog.function) } };
}