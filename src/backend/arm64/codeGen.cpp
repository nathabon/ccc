#include <iostream>
#include "backend/arm64/ast.hpp"
#include "backend/arm64/asmPasses.hpp"
#include "backend/arm64/codeEmitter.hpp"
#include "backend/arm64/tacToAsm.hpp"
#include "backend/arm64/codeGen.hpp"
#include "main.hpp"

namespace backend::arm64 {

// Codegen
AsmProgram buildingAsm(const TacProgram& tacProgram, bool debug) {
    AsmProgram asmProgram = FromTAC(tacProgram);
    totalPass(asmProgram);
    if (debug) {
        std::cout << "All passes done" << std::endl;
    }
    return asmProgram;
}


// Assembly file
void assembleFile(const AsmProgram& program, const OutputPaths& paths, const Target& target) {
    std::ofstream out(paths.asmFile);
    CodeEmitter emitter(out, target);
    emitter << program;
    out.close();
}

int assembleAndLink(const OutputPaths& paths, const StageType& endStage = StageType::Link) {
    std::string oExe = "cc \"" + paths.asmFile.string() + "\" -o \"" + paths.finalFile.string() + "\"" + (endStage == StageType::Object ? " -c" : "");

    if (system(oExe.c_str()) != 0) {
        std::cerr << "failed" << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int build(const TacProgram& tacProgram, const OutputPaths& paths, const Target& target, const StageType& endStage, bool debug) {
    AsmProgram asmProgram = buildingAsm(tacProgram, debug);
    if (endStage == StageType::Codegen) return EXIT_SUCCESS;

    assembleFile(asmProgram, paths, target);
    if (endStage == StageType::Assembly) return EXIT_SUCCESS;

    return assembleAndLink(paths, endStage);
}

}