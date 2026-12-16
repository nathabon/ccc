#ifndef __ARM64_CODE_GEN__

#define __ARM64_CODE_GEN__

#include "backend/arm64/ast.hpp"
#include "backend/arm64/codeEmitter.hpp"
#include "main.hpp"

namespace backend::arm64 {

int build(const TacProgram& tacProgram, const OutputPaths& paths, const Target& target = DEFAULT_TARGET, const StageType& endStage = StageType::Link, bool debug = false);

}

#endif