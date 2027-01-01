#ifndef __X86_64_TAC_TO_ASM__

#define __X86_64_TAC_TO_ASM__

#include <iostream>
#include "tac.hpp"
#include "backend/x86_64/ast.hpp"

namespace backend::x86_64 {

class X86_64Lowering {
private:
    std::vector<AsmInstruction> instructions_;

    AsmInstruction push(const AsmInstruction& inst);

    AsmImm      fromTAC(const TacConstant& c);   
    AsmPseudo   fromTAC(const TacVariable& v);
    AsmRegAll   fromTAC(const TacValue& v);
    AsmUnaryOp  fromTAC(const UnaryOp& op);
    AsmBinaryOp fromTAC(const BinaryOp& op);
    void        fromTAC(const TacReturn& ret);
    void        fromTAC(const TacUnary& u);
    void        fromTAC(const TacBinary& b);
    void        fromTAC(const TacCopy& c);
    void        fromTAC(const TacLabel& l);
    void        fromTAC(const TacJump& j);
    void        fromTAC(const TacJumpIfZero& j);
    void        fromTAC(const TacJumpIfNotZero& j);
    void        fromTAC(const TacInstruction& inst);
    void        fromTAC(const std::vector<TacInstruction>& insts);

public:

    X86_64Lowering() : instructions_({}) { };

    AsmFunctionDefinition fromTAC(const TacFunctionDefinition& func);
    AsmProgram fromTAC(const TacProgram& c);

};


AsmProgram FromTAC(const TacProgram& p);

}

#endif