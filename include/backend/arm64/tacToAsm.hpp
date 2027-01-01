#ifndef __ARM64_TAC_TO_ASM__

#define __ARM64_TAC_TO_ASM__

#include <iostream>
#include "tac.hpp"
#include "backend/arm64/ast.hpp"

namespace backend::arm64 {

class ARM64Lowering {
private:
    int outgoingSize_ = 0;

    std::vector<AsmInstruction> instructions_;

    AsmInstruction push(const AsmInstruction& inst);

    AsmImm     fromTAC(const TacConstant& c);
    AsmPseudo  fromTAC(const TacVariable& v);
    AsmOperand fromTAC(const TacValue& v);
    void       fromTAC(const TacReturn& ret);
    void       fromTAC(const TacUnary& u);
    AsmCond    fromTAC(const BinaryOp& op);
    void       fromTAC(const TacBinary& b);
    void       fromTAC(const TacCopy& c);
    void       fromTAC(const TacLabel& l);
    void       fromTAC(const TacJump& j);
    void       fromTAC(const TacJumpIfZero& j);
    void       fromTAC(const TacJumpIfNotZero& j);
    void       fromTAC(const TacFunctionCall& f);
    void       fromTAC(const TacInstruction& inst);

public:

    ARM64Lowering() : instructions_({}) { };

    AsmFunctionDefinition fromTAC(const TacFunctionDefinition& func);
    AsmProgram fromTAC(const TacProgram& c);

};

AsmProgram FromTAC(const TacProgram& c);

}

#endif