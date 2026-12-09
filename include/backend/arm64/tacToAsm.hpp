#ifndef __ARM64_TAC_TO_ASM__

#define __ARM64_TAC_TO_ASM__

#include <iostream>
#include "tac.hpp"
#include "backend/arm64/ast.hpp"


class ARM64Lowering {
private:
    std::vector<AsmInstruction> instructions_;

    AsmImm     fromTAC(const TacConstant& c);
    AsmPseudo  fromTAC(const TacVariable& v);
    AsmOperand fromTAC(const TacValue& v);
    void       fromTAC(const TacUnary& u);
    void       fromTAC(const TacBinary& b);
    void       fromTAC(const TacCopy& c);
    void       fromTAC(const TacReturn& ret);
    void       fromTAC(const TacInstruction& inst);
    void       fromTAC(const std::vector<TacInstruction>& insts);

public:

    ARM64Lowering() : instructions_({}) { };

    AsmFunctionDefinition fromTAC(const TacFunction& func);
    AsmProgram fromTAC(const TacProgram& c);

};


// AsmFunctionDefinition ARM64FromTAC(const TacFunction& func);

AsmProgram ARM64FromTAC(const TacProgram& c);


#endif