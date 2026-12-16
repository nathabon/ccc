#ifndef __ARM64_ASM_PASSES__

#define __ARM64_ASM_PASSES__

#include <iostream>
#include "backend/arm64/ast.hpp"

namespace backend::arm64 {

// Calls f for every operand of the instrcution
template <typename F>
void forEachOperand(AsmInstruction& inst, F&& f);

// Calls f for every operand of the instrcution, but only to read
template <typename F>
void forEachOperand(const AsmInstruction& inst, F&& f);

// First pass
// We only replace the pseudos with the stack
void pseudoReplacementPass(AsmFunctionDefinition& func);

// First pass
// We only replace the pseudos with the stack
void pseudoReplacementPass(AsmProgram& unc);


void fixUpPass(AsmProgram& program);


// Third pass
// Add prologue and epilogue for the stack
void prologuePass(AsmFunctionDefinition& func);

// Third pass
// Add prologue and epilogue for the stack
void prologuePass(AsmProgram& unc);

// TODO: add optimisation flag
void totalPass(AsmProgram& prog);

}

#endif