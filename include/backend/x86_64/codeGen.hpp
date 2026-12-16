#ifndef __X86_64_CODE_GEN__

#define __X86_64_CODE_GEN__

#include "backend/x86_64/ast.hpp"
#include "backend/x86_64/codeEmitter.hpp"
#include "main.hpp"

namespace backend::x86_64 {

int build(const TacProgram& tacProgram, const OutputPaths& paths, const Target& target = DEFAULT_TARGET, const StageType& endStage = StageType::Link, bool debug = false);

}

#endif