#include <iostream>

#include "backend/x86_64/ast.hpp"
#include "backend/x86_64/asmPasses.hpp"


namespace backend::x86_64 {

// MARK: First pass

template <typename F>
void fetchEachOperand(AsmMov& mov, F&& f) {
    f(mov.dst);
    f(mov.src);
}

template <typename F>
void fetchEachOperand(AsmRet&, F&&) { }
template <typename F>
void fetchEachOperand(AsmCdq&, F&&) { }
template <typename F>
void fetchEachOperand(AsmCqo&, F&&) { }

template <typename F>
void fetchEachOperand(AsmCmp& cmp, F&& f) {
    f(cmp.lhs);
    f(cmp.rhs);
}

template <typename F>
void fetchEachOperand(AsmUnary& una, F&& f) {
    f(una.src);
}

template <typename F>
void fetchEachOperand(AsmBinary& bin, F&& f) {
    f(bin.dst);
    f(bin.src);
}


template <typename F>
void fetchEachOperand(AsmSetCond& s, F&& f) { 
    f(s.dst);
}

template <typename F>
void fetchEachOperand(AsmLabel&, F&&) { }

template <typename F>
void fetchEachOperand(AsmJump&, F&&) { }

template <typename F>
void fetchEachOperand(AsmJumpZero& j, F&& f) {
    f(j.cond);
}

template <typename F>
void fetchEachOperand(AsmJumpNZero& j, F&& f) {
    f(j.cond);
}


template <typename F>
void forEachOperand(AsmInstruction& inst, F&& f) {
    std::visit([&](auto& i) -> void { fetchEachOperand(i, f); }, inst);
}


constexpr AsmRegister RSP{RegId::rsp};

void pseudoReplacementPass(AsmFunctionDefinition& func) {
    std::map<std::string, int> pseudoMap = {};
    int stack = 0;
    
    for (int i = 0; i < (int)func.instructions.size(); i++) {
        AsmInstruction& inst = func.instructions[i];
        
        forEachOperand(inst, [&] (auto& operand) -> void {
            if (AsmPseudo* p = std::get_if<AsmPseudo>(&operand)) {
                int offset;
                if (pseudoMap.find(p->name) != pseudoMap.end()) { // already used
                    offset = pseudoMap.at(p->name);
                } else { // new pseudo
                    offset = stack;
                    pseudoMap.insert({p->name, stack});
                    stack += 8;   
                }

                operand = AsmMem(RSP, offset);
            }
            
        });
    }

    func.stackSize += (stack / 16 + (int)(stack % 16 != 0)) * 16;
}

void pseudoReplacementPass(AsmProgram& prog) {
    for (AsmFunctionDefinition& func : prog.functions) pseudoReplacementPass(func);
}

// MARK: Second pass


// TODO: optimize
// Accepts Mem | Reg | Imm
AsmRegAll srcMem(const AsmRegAll& op) {
    // If Reg | Mem | Imm, good
    if (auto* r = std::get_if<AsmRegister>(&op)) return *r;
    if (auto* r = std::get_if<AsmMem>(&op)) return *r;
    if (auto* i = std::get_if<AsmImm>(&op)) return *i;

    throw std::logic_error("pseudo in the second pass");
}

// Accepts Reg | Imm
AsmRegImm srcReg(const AsmRegAll& op, AsmRegister scratch, std::vector<AsmInstruction>& out) {
    // If Reg | Imm, good
    if (auto* r = std::get_if<AsmRegister>(&op)) return *r;
    if (auto* i = std::get_if<AsmImm>(&op)) return *i;
    // If Mem, mov first then ok
    if (auto* m = std::get_if<AsmMem>(&op)) { 
        out.push_back(AsmMov{scratch, *m}); 
        return scratch; 
    }

    throw std::logic_error("pseudo in the second pass");
}


constexpr AsmRegister R10{RegId::r10, RegWidth::l};
constexpr AsmRegister R11{RegId::r11, RegWidth::l};

struct DstPlan {
    AsmRegister reg;
    std::optional<AsmMem> mem;
};

DstPlan dstReg(const AsmRegMem& dst, AsmRegister scratch) {
    if (auto* r = std::get_if<AsmRegister>(&dst)) return {*r, std::nullopt};
    if (auto* m = std::get_if<AsmMem>(&dst)) return {scratch, *m};

    throw std::logic_error("Wrong dst");
}

void finishDst(const DstPlan& plan, std::vector<AsmInstruction>& out) {
    if (plan.mem) {
        out.push_back(AsmMov{*plan.mem, plan.reg});
    }
}


// Move needs .dst = Reg | Mem and .src = Reg | Mem | Imm but not both Mem
void fixUp(const AsmMov& mov, std::vector<AsmInstruction>& out) {
    auto* dst = std::get_if<AsmMem>(&mov.dst);
    auto* src = std::get_if<AsmMem>(&mov.src);

    if (dst && src) {
        AsmRegImm reg = srcReg(mov.src, R10, out);
        std::visit([&](const auto& srcReg) {
            out.push_back(AsmMov{*dst, srcReg});
        }, reg);
    } else {
        out.push_back(mov);
    }
}

// Unary needs .src = Reg | Mem
void fixUp(const AsmUnary& u, std::vector<AsmInstruction>& out) {
    out.push_back(u);
}

void fixUpMul(const AsmBinary& b, std::vector<AsmInstruction>& out) {
    std::cout << "fix up mul" << std::endl;
    auto* dst = std::get_if<AsmMem>(&b.dst);

    DstPlan dst_ = dstReg(*dst, R10);
    if (dst_.mem.has_value()) {
        out.push_back(AsmMov(R10, dst_.mem.value()));
        out.push_back(AsmBinary(b.op, R10, b.src));
        finishDst(dst_, out);
    } else {
        throw std::runtime_error("no value");
    }
}

// Binary needs .dst = Reg | Mem and .src = Reg | Mem | Imm but not both Mem
void fixUp(const AsmBinary& b, std::vector<AsmInstruction>& out) {
    auto* dst = std::get_if<AsmMem>(&b.dst);
    auto* src = std::get_if<AsmMem>(&b.src);

    if (b.op == AsmBinaryOp::Imul) {
        fixUpMul(b, out);
    } else if (dst && src) {
        AsmRegImm reg = srcReg(b.src, R10, out);
        std::visit([&](const auto& srcReg) {
            out.push_back(AsmBinary{b.op, *dst, srcReg});
        }, reg);
    } else {
        out.push_back(b);
    }
}

// Comparaisons needs .dst = Reg | Mem and .src = Reg | Mem | Imm but not both Mem
void fixUp(const AsmCmp& c, std::vector<AsmInstruction>& out) {
    auto* left = std::get_if<AsmMem>(&c.lhs);
    auto* right = std::get_if<AsmMem>(&c.rhs);

    if (left && right) {
        AsmRegImm reg = srcReg(c.rhs, R10, out);
        std::visit([&](const auto& srcReg) {
            out.push_back(AsmCmp{*left, srcReg});
        }, reg);
    } else if (auto* left = std::get_if<AsmImm>(&c.lhs)) {
        out.push_back(AsmMov(R10, *left));
        out.push_back(AsmCmp{R10, c.rhs});

    } else {
        out.push_back(c);
    }
}

// SetCond need .dst = Reg 8 bit
void fixUp(const AsmSetCond& s, std::vector<AsmInstruction>& out) {
    if (auto* dst = std::get_if<AsmMem>(&s.dst)) {
        AsmMem mem = *dst;
        mem.base.width = RegWidth::b;
        out.push_back(AsmSetCond{s.cmp, mem});
    } else {
        out.push_back(s);
    }
}

void fixUp(const AsmJumpZero& j, std::vector<AsmInstruction>& out) {
    out.push_back(j);
}

void fixUp(const AsmJumpNZero& j, std::vector<AsmInstruction>& out) {
    out.push_back(j);
}

// do nothing, already good

void fixUp(const AsmRet& r,   std::vector<AsmInstruction>& out) { out.push_back(r); }
void fixUp(const AsmCdq& c,   std::vector<AsmInstruction>& out) { out.push_back(c); }
void fixUp(const AsmCqo& c,   std::vector<AsmInstruction>& out) { out.push_back(c); }
void fixUp(const AsmLabel& l, std::vector<AsmInstruction>& out) { out.push_back(l); }
void fixUp(const AsmJump& j,  std::vector<AsmInstruction>& out) { out.push_back(j); }

// replace instructions by the new ones
void fixUpPass(AsmFunctionDefinition& func) {
    std::vector<AsmInstruction> out;
    out.reserve(func.instructions.size() * 2);
    for (const AsmInstruction& inst : func.instructions) 
        std::visit([&out](const auto& i) { fixUp(i, out); }, inst);

    func.instructions = std::move(out);
}

void fixUpPass(AsmProgram& program) {
    for (AsmFunctionDefinition& f : program.functions) fixUpPass(f);
}

// MARK: Third pass

void prologuePass(AsmFunctionDefinition& func) {
    AsmInstruction prol{AsmBinary(AsmBinaryOp::Sub, RSP, AsmImm(func.stackSize))};
    AsmInstruction epil{AsmBinary(AsmBinaryOp::Add, RSP, AsmImm(func.stackSize))};

    func.instructions.insert(func.instructions.begin(), prol);

    // insert before every Ret
    for (int i = 0; i < (int)func.instructions.size(); i++) {
        if (std::get_if<AsmRet>(&func.instructions[i])) {
            func.instructions.insert(func.instructions.begin() + i, epil);
            i++;
        }
    }
}

void prologuePass(AsmProgram& prog) {
    for (AsmFunctionDefinition& func : prog.functions) prologuePass(func);
}

// MARK: Total pass

void totalPass(AsmProgram& prog) {
    pseudoReplacementPass(prog);
    fixUpPass(prog);
    prologuePass(prog);
}

}