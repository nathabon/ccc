#ifndef __X86_64_ASM_PASSES__

#define __X86_64_ASM_PASSES__

#include <iostream>
#include "backend/x86_64/ast.hpp"

namespace backend::x86_64 {

// First pass
// Replaces pseudos by the stack
void pseudoReplacementPass(AsmProgram& unc);

// Second pass
// Check that every instructions receives what it wants
void fixUpPass(AsmProgram& program);


// Third pass
// Add prologue and epilogue for the stack
void prologuePass(AsmProgram& unc);

// TODO: add optimisation flag

// Applies all three passes
void totalPass(AsmProgram& prog);

}

#endif