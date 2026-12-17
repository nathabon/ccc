#include <iostream>
#include "backend/x86_64/ast.hpp"
#include "backend/x86_64/asmPasses.hpp"
#include "backend/x86_64/codeEmitter.hpp"
#include "backend/x86_64/tacToAsm.hpp"
#include "backend/x86_64/codeGen.hpp"
#include "main.hpp"

namespace backend::x86_64 {

// Codegen
AsmProgram buildingAsm(const TacProgram& tacProgram, bool debug) {
    std::cout << "c" << std::endl;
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
}

int assembleAndLink(const OutputPaths& paths, const StageType& endStage = StageType::Link) {
    // "nasm -f macho64 output.asm -o output.o
    std::string oExe = "nasm -f macho64 \"" + paths.asmFile.string() + "\" -o \"" + paths.objectFile.string() + "\"";
    if (endStage == StageType::Object) return EXIT_SUCCESS;
    // clang -arch x86_64 output.o -o output"
    std::string linkExe = "clang -arch x86_64 \"" + paths.objectFile.string() + "\" -o \"" + paths.finalFile.string() + "\"";

    if (system(oExe.c_str()) != 0 || system(linkExe.c_str()) != 0) {
        std::cerr << "failed" << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int build(const TacProgram& tacProgram, const OutputPaths& paths, const Target& target, const StageType& endStage, bool debug) {
    std::cout << "d" << std::endl;
    AsmProgram asmProgram = buildingAsm(tacProgram, debug);
    if (endStage == StageType::Codegen) return EXIT_SUCCESS;

    assembleFile(asmProgram, paths, target);
    if (endStage == StageType::Assembly) return EXIT_SUCCESS;

    return assembleAndLink(paths, endStage);
}

}