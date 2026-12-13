#ifdef __APPLE__
#define ARCH_TARGET "arm64-macos"
#endif

#ifdef __linux__
#define ARCH_TARGET "arm64-linux"
#endif

#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <tuple>
#include <stdexcept>
#include <cstdlib>
#include <variant>
#include <unistd.h>
#include "argparse/argparse.hpp"

#include "lexer.hpp"
#include "parser.hpp"
#include "tac.hpp"
#include "semantic.hpp"

#include "backend/arm64/tacToAsm.hpp"
#include "backend/arm64/asmPasses.hpp"
#include "backend/arm64/codeEmitter.hpp"
#define VERSION "0.0.3"




// MARK: parse_args
void parse_args(argparse::ArgumentParser& program) {
    program.add_argument("files");

    program.add_argument("-o")
        .help("Path of the output file");
    program.add_argument("-arch")
        .help("Architecture of the output.")
        .default_value(std::string{"arm64"})
        .choices("arm64", "x86_64", "risc-v");
    program.add_argument("-target")
        .help("Target of the output")
        .default_value(std::string(ARCH_TARGET))
        .choices("arm64-macos", "arm64-linux");
    program.add_argument("--debug")
        .help("Show debug output")
        .flag();
    program.add_argument("--no-print")
        .help("Removes all the outputs by the compiler, except for errors")
        .flag();
    program.add_argument("--save-temps")
        .help("Save .s and .o files to the current folder")
        .flag();

    auto &group = program.add_mutually_exclusive_group();
    group.add_argument("--lex")
        .help("Directs it to run the lexer, but stop before parsing")
        .flag();
    group.add_argument("--parse")
        .help("Directs it to run the lexer and parser, but stop before semantic analysis")
        .flag();
    group.add_argument("--validate")
        .help("Directs it to run the lexer, parser and semantic analysis, but stop before TAC generation")
        .flag();
    group.add_argument("--tac")
        .help("Directs it to run the lexer and parser, semantic analysis and TAC generation but stop before assembly generation")
        .flag();
    group.add_argument("--code-gen")
        .help("Directs it to run the lexer and parser, semantic analysis, TAC generation, and assembly generation, but stop before code emission")
        .flag();
    group.add_argument("-S")
        .help("Directs it to run the lexer and parser, semantic analysis, TAC generation, assembly generation, and ASM file, but stop before object file")
        .flag();
    group.add_argument("-c")
        .help("Directs it to run the lexer and parser, semantic analysis, TAC generation, assembly generation, ASM file, and Object file, but stop before linker")
        .flag();

    program.add_description(std::string("Cool C Compiler v") + VERSION + ". Small C compiler written in C++");
    program.add_epilog("MIT License\nCopyright © 2026-2027 Bontoux Nathanaël");
}

enum class StageType {
    Lexer, Parser, SemanticAnalysis, Tac, Codegen, Assembly, Object, Link 
};

// MARK: Files

namespace fs = std::filesystem;

struct OutputPaths {
    fs::path cFile;
    fs::path stem;
    fs::path finalFile;
    fs::path asmFile;
    fs::path objectFile;
    bool asmIsTemp = false;
    bool objectIsTemp = false;
};

OutputPaths makeOutputPaths(const argparse::ArgumentParser& args, StageType endStage) {
    fs::path cFile = fs::path(args.get<std::string>("files"));
    fs::path stem = cFile.stem();
    bool saveTemps = args.get<bool>("--save-temps");
    std::optional<std::string> userOut = args.present<std::string>("-o");

    // stem + extension
    auto withExt = [&](const char* ext) { fs::path p = stem; p += ext; return p; };

    // unique name
    fs::path tmpDir = fs::temp_directory_path();
    std::string unique = "-" + std::to_string(getpid());
    auto tempFile = [&](const char* ext) { return tmpDir / (stem.string() + unique + ext); };

    OutputPaths p;
    p.cFile = cFile;
    p.stem = stem;

    // final output
    if (userOut)                                p.finalFile = *userOut;
    else if (endStage == StageType::Assembly)   p.finalFile = withExt(".s");
    else if (endStage == StageType::Object)     p.finalFile = withExt(".o");
    else                                        p.finalFile = stem;
    // assembly file
    if (endStage == StageType::Assembly)  p.asmFile = p.finalFile;
    else if (saveTemps)                   p.asmFile = withExt(".s");
    else { p.asmFile = tempFile(".s"); p.asmIsTemp = true; }

    // object file
    if (endStage == StageType::Object)    p.objectFile = p.finalFile;
    else if (saveTemps)                   p.objectFile = withExt(".o");
    else { p.objectFile = tempFile(".o"); p.objectIsTemp = true; }

    return p;
}

// delete the temp files
struct TempFileGuard {
    const OutputPaths& paths;
    ~TempFileGuard() {
        std::error_code ec;
        if (paths.asmIsTemp)    fs::remove(paths.asmFile, ec);
        if (paths.objectIsTemp) fs::remove(paths.objectFile, ec);
    }
};

int assembleAndLink(OutputPaths paths, StageType endStage = StageType::Link) {
    std::string oExe = "cc \"" + paths.asmFile.string() + "\" -o \"" + paths.finalFile.string() + "\"" + (endStage == StageType::Object ? "-c" : "");

    if (system(oExe.c_str()) != 0) {
        std::cerr << "failed" << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}


// MARK: main
int main(int argc, char* argv[]) {
    // Arg parser
    argparse::ArgumentParser arg_parser("ccc", VERSION, argparse::default_arguments::help);
    parse_args(arg_parser);

    try {
        arg_parser.parse_args(argc, argv);
    }
    catch (const std::exception& err) {
        std::cerr << err.what() << std::endl;
        std::cerr << arg_parser;
        return 1;
    }

    if (!arg_parser.get<bool>("--no-print")) {
        std::cout << "Welcome to Cool C Compiler v" << VERSION << "! \n\n";
        std::cout << "Compiling " << arg_parser.get("files") << std::endl;
    }
    

    StageType endStage = StageType::Link;
    if (arg_parser.get<bool>("--lex"))           endStage = StageType::Lexer;
    else if (arg_parser.get<bool>("--parse"))    endStage = StageType::Parser;
    else if (arg_parser.get<bool>("--validate"))    endStage = StageType::SemanticAnalysis;
    else if (arg_parser.get<bool>("--tac"))      endStage = StageType::Tac;
    else if (arg_parser.get<bool>("--code-gen")) endStage = StageType::Codegen;
    else if (arg_parser.get<bool>("-S"))         endStage = StageType::Assembly;
    else if (arg_parser.get<bool>("-c"))         endStage = StageType::Object;

    bool debug = arg_parser.get<bool>("--debug");
    OutputPaths paths = makeOutputPaths(arg_parser, endStage);
    TempFileGuard guard{paths};
    
    // Reading file
    std::ifstream file(paths.cFile);
    if (!file.is_open()) {
        std::cerr << "File does not exist or can't be open." << std::endl;

        return EXIT_FAILURE;
    }
    
    std::stringstream stream;
    stream << file.rdbuf();
    file.close();

    std::string str = stream.str();

    try {
    
        // Lexer
        Tokenizer tokenizer = Tokenizer(TOKENS);
        std::vector<Token> tokens = tokenizer.tokenize(str);

        if (debug) {
            std::cout << "Lexer finished : " << std::endl;
            for (const Token& token : tokens) std::cout << token << " - ";
            std::cout << std::endl;
        }
        if (endStage == StageType::Lexer) return EXIT_SUCCESS;
        
        // Parser
        Parser parser = Parser(tokens);
        Program program = parser.parseProgram();

        if (debug) {
            std::cout << "Parser finished : " << std::endl;
            print(program);
        }
        if (endStage == StageType::Parser) return EXIT_SUCCESS;

        // Semantic analysis
        semanticAnalysis(program);
        if (debug) {
            std::cout << "Analysis finished : " << std::endl;
        }
        if (endStage == StageType::SemanticAnalysis) return EXIT_SUCCESS;

        // TAC
        TacGenerator tac = TacGenerator();
        TacProgram tacProgram = tac.generate(program);

        if (debug) {
            std::cout << "TAC program generated" << std::endl;
        }
        if (endStage == StageType::Tac) return EXIT_SUCCESS;

        // Codegen
        AsmProgram asmProgram = ARM64FromTAC(tacProgram);
        totalPass(asmProgram);

        if (debug) {
            std::cout << "All passes done" << std::endl;
        }
        if (endStage == StageType::Codegen) return EXIT_SUCCESS;


        // Assembly file
        {
            std::ofstream out(paths.asmFile);
            CodeEmitter emitter(out, arg_parser.get("-target") == "arm64-macos");
            emitter << asmProgram;
        }
        if (endStage == StageType::Assembly) return EXIT_SUCCESS;
        

    } catch (const std::exception& e) {
        std::cerr << "Compiling failed due to " << e.what() << std::endl;

        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "Internal compiler error" << std::endl;

        return EXIT_FAILURE;
    }

    return assembleAndLink(paths, endStage);    
}