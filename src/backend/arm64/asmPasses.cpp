#include <iostream>
#include <variant>
#include "backend/arm64/ast.hpp"
#include "backend/arm64/asmPasses.hpp"

namespace backend::arm64 {

// MARK: First pass

template <typename F>
void fetchEachOperand(AsmMov& mov, F&& f) {
    f(mov.dst);
    f(mov.src);
}

template <typename F>
void fetchEachOperand(AsmRet&, F&&) { }

template <typename F>
void fetchEachOperand(AsmCmp& cmp, F&& f) {
    f(cmp.lhs);
    f(cmp.rhs);
}

template <typename F>
void fetchEachOperand(AsmUnary& una, F&& f) {
    f(una.dst);
    f(una.src);
}

template <typename F>
void fetchEachOperand(AsmBinary& bin, F&& f) {
    f(bin.dst);
    f(bin.lhs);
    f(bin.rhs);
}

template <typename F>
void fetchEachOperand(AsmLoad&, F&&) {
    throw std::runtime_error("Load should not be here");
}

template <typename F>
void fetchEachOperand(AsmStore&, F&&) {
    throw std::runtime_error("Store should not be here");
}

template <typename F>
void fetchEachOperand(AsmLoadPair&, F&&) {
    throw std::runtime_error("LoadPair should not be here");
}

template <typename F>
void fetchEachOperand(AsmStorePair&, F&&) {
    throw std::runtime_error("StorePair should not be here");
}

template <typename F>
void fetchEachOperand(AsmSetCond& cond, F&& f) {
    f(cond.dst);
}

template <typename F>
void fetchEachOperand(AsmBranchZero& branch, F&& f) {
    f(branch.cond);
}

template <typename F>
void fetchEachOperand(AsmBranchNZero& branch, F&& f) {
    f(branch.cond);
}

template <typename F>
void fetchEachOperand(AsmLabel&, F&&) { }

template <typename F>
void fetchEachOperand(AsmBranch&, F&&) { }

template <typename F>
void fetchEachOperand(AsmCondBranch&, F&&) { }

template <typename F>
void fetchEachOperand(AsmCall&, F&&) { }


template <typename F>
void forEachOperand(AsmInstruction& inst, F&& f) {
    std::visit([&](auto& i) -> void { fetchEachOperand(i, f); }, inst);
}


void pseudoReplacementPass(AsmFunctionDefinition& func) {
    std::map<std::string, int> pseudoMap = {};
    int stack = (func.outgoingSize + 7) & ~7;
    
    for (int i = 0; i < (int)func.instructions.size(); i++) {
        AsmInstruction& inst = func.instructions[i];
        
        forEachOperand(inst, [&](auto& operand) -> void {
            if (AsmPseudo* p = std::get_if<AsmPseudo>(&operand)) {
                int offset;
                if (pseudoMap.find(p->name) != pseudoMap.end()) { // already used
                    offset = pseudoMap.at(p->name);
                } else { // new pseudo
                    offset = stack;
                    pseudoMap.insert({p->name, stack});
                    stack += 8;   
                }

                operand = AsmMem(SP, offset);
            }
            
        });
    }

    func.stackSize = (stack + 15) & ~15;
}

void pseudoReplacementPass(AsmProgram& prog) {
    for (AsmFunctionDefinition& func : prog.functions) pseudoReplacementPass(func);
}

// MARK: Second pass

constexpr AsmRegister W9{RegId::X9,  RegWidth::W};
constexpr AsmRegister W10{RegId::X10, RegWidth::W};


// helper for .src for operations who need op = Reg
// add load / store if op = Mem | Imm
AsmRegister inReg(const AsmOperand& op, AsmRegister scratch, std::vector<AsmInstruction>& out) {
    // If Reg, good
    if (auto* r = std::get_if<AsmRegister>(&op)) return *r;
    // If Mem, Load first, then reg
    if (auto* m = std::get_if<AsmMem>(&op)) { 
        out.push_back(AsmLoad{scratch, *m}); 
        return scratch; 
    }
    // If Imm, Mov first, then reg
    if (auto* i = std::get_if<AsmImm>(&op)) { 
        out.push_back(AsmMov{scratch, *i});  
        return scratch; 
    }

    throw std::logic_error("pseudo in the second pass");
}

// TODO : add for those who need it
AsmOperand inRegImm(const AsmOperand& op, AsmRegister scratch, std::vector<AsmInstruction>& out) {
    // If Reg or Imm, good
    if (auto* r = std::get_if<AsmRegister>(&op)) return *r;
    if (auto* r = std::get_if<AsmImm>(&op)) return *r;
    // If Mem, Load first, then reg
    if (auto* m = std::get_if<AsmMem>(&op)) { 
        out.push_back(AsmLoad{scratch, *m}); 
        return scratch; 
    }

    throw std::logic_error("pseudo in the second pass");
}

// where should write, and if should store after
struct DstPlan {
    AsmRegister reg;
    std::optional<AsmMem> mem; // if .dst in Mem
};

// helper for .dst for operation who need Reg
DstPlan dstReg(const AsmLoc& dst, AsmRegister scratch) {
    // If Reg, no need to store
    if (auto* r = std::get_if<AsmRegister>(&dst)) return { *r, std::nullopt };
    // If Mem, should store after
    if (auto* m = std::get_if<AsmMem>(&dst)) return { scratch, *m };

    throw std::logic_error("pseudo in the second pass");
}

// to apply DstPlan
void finishDst(const DstPlan& plan, std::vector<AsmInstruction>& out) {
    if (plan.mem) out.push_back(AsmStore{plan.reg, *plan.mem});
}


// Move needs .dst = Reg and .src = Reg | Imm
void fixUp(const AsmMov& mov, std::vector<AsmInstruction>& out) {
    DstPlan dst = dstReg(mov.dst, W9);
    // .src was Mem, need to load instead
    if (auto* m = std::get_if<AsmMem>(&mov.src)) out.push_back(AsmLoad{dst.reg, *m});
    // .src was Reg, just mov
    else if (auto* in = std::get_if<AsmMemOffset>(&mov.src))
        out.push_back(AsmLoad{dst.reg, AsmMem(X29, in->offset)});
    else
        out.push_back(AsmMov{dst.reg, mov.src});
    // store if dst was Mem
    finishDst(dst, out);
}

// Unary needs .src = .dst = Reg
void fixUp(const AsmUnary& u, std::vector<AsmInstruction>& out) {
    // src helper : load / store in R9 if needed
    AsmRegister src = inReg(u.src, W9, out);
    // dst helper : load
    DstPlan dst = dstReg(u.dst, W9);
    out.push_back(AsmUnary{u.op, dst.reg, src});
    // store from w9 to stack if needed
    finishDst(dst, out);
}

// Binary needs .dst = Reg, .lhs = Reg and .rhs = Reg | Imm
// first version, .rhs = Reg
void fixUp(const AsmBinary& b, std::vector<AsmInstruction>& out) {
    // src helper : load / store in R9 if needed
    AsmRegister lhs = inReg(b.lhs, W9, out);
    AsmRegister rhs = inReg(b.rhs, W10, out);
    // dst helper : load
    DstPlan dst = dstReg(b.dst, W9);
    out.push_back(AsmBinary{b.op, dst.reg, lhs, rhs});
    // store from w9 to stack if needed
    finishDst(dst, out);
}

// Comparaison needs .lhs = .rhs = Reg | Imm
void fixUp(const AsmCmp& c, std::vector<AsmInstruction>& out) {
    AsmRegister lhs = inReg(c.lhs, W9, out);
    AsmRegister rhs = inReg(c.rhs, W10, out);

    out.push_back(AsmCmp(lhs, rhs));
}

// SetCond zero needs .dst = Reg | Imm
void fixUp(const AsmSetCond& c, std::vector<AsmInstruction>& out) {
    DstPlan dst = dstReg(c.dst, W9);

    out.push_back(AsmSetCond(c.cond, dst.reg));
    finishDst(dst, out);
}

// Branch zero needs .cond = Reg | Imm
void fixUp(const AsmBranchZero& b, std::vector<AsmInstruction>& out) {
    AsmRegister cond = inReg(b.cond, W9, out);

    out.push_back(AsmBranchZero(cond, b.target));
}

// Branch non zero needs .cond = Reg | Imm
void fixUp(const AsmBranchNZero& b, std::vector<AsmInstruction>& out) {
    AsmRegister cond = inReg(b.cond, W9, out);

    out.push_back(AsmBranchNZero(cond, b.target));
}

// do nothing, already good

void fixUp(const AsmRet& r,        std::vector<AsmInstruction>& out) { out.push_back(r); }
void fixUp(const AsmLoad& l,       std::vector<AsmInstruction>& out) { out.push_back(l); }
void fixUp(const AsmLoadPair& l,   std::vector<AsmInstruction>& out) { out.push_back(l); }
void fixUp(const AsmStore& s,      std::vector<AsmInstruction>& out) { out.push_back(s); }
void fixUp(const AsmStorePair& s,  std::vector<AsmInstruction>& out) { out.push_back(s); }
void fixUp(const AsmLabel& l,      std::vector<AsmInstruction>& out) { out.push_back(l); }
void fixUp(const AsmBranch& b,     std::vector<AsmInstruction>& out) { out.push_back(b); }
void fixUp(const AsmCondBranch& b, std::vector<AsmInstruction>& out) { out.push_back(b); }
void fixUp(const AsmCall& c,       std::vector<AsmInstruction>& out) { out.push_back(c); }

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

// MARK: Thrid pass

void prologuePass(AsmFunctionDefinition& func) {
    const AsmRegister X29{RegId::x29, RegWidth::X};
    const AsmRegister X30{RegId::x30, RegWidth::X};

    std::vector<AsmInstruction> prol = {
        AsmStorePair(X29, X30, AsmMem(SP, -16, AddrMode::PostIndex)),
        AsmMov(X29, SP),
        AsmBinary(BinaryOp::Subtract, SP, SP, AsmImm(func.stackSize))

    };
    std::vector<AsmInstruction> epil = {
        AsmMov(SP, X29),
        AsmLoadPair(X29, X30, AsmMem(SP, 16, AddrMode::PreIndex)),
    };

    func.instructions.insert(func.instructions.begin(), prol.begin(), prol.end());

    // insert before every Ret
    for (int i = 0; i < (int)func.instructions.size(); i++) {
        if (std::get_if<AsmRet>(&func.instructions[i])) {
            func.instructions.insert(func.instructions.begin() + i, epil.begin(), epil.end());
            i += (int)epil.size();
        }
    }
}


void prologuePass(AsmProgram& prog) {
    for (AsmFunctionDefinition& func : prog.functions) prologuePass(func);
}

// MARK: Total passes

// TODO: add optimisation flag
void totalPass(AsmProgram& prog) {
    pseudoReplacementPass(prog);
    fixUpPass(prog);
    prologuePass(prog);
}

}