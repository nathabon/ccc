#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <fstream>
#include <tuple>
#include "argparse/argparse.hpp"

#include "lexer.hpp"

#define VERSION "0.0.1"

// MARK: parse_args
void parse_args(argparse::ArgumentParser& program) {
    program.add_argument("files");

    program.add_argument("-o", "--output")
        .help("Path of the output file")
        .flag();
    program.add_argument("-S", "--assembly")
        .help("Outputs an assembly file, but does not assemble or link it.")
        .flag();
    program.add_argument("-arch")
        .help("Architecture of the output.")
        .default_value(std::string{"arm64"})
        .choices("arm64", "x64", "x86");
    auto &group = program.add_mutually_exclusive_group();
    group.add_argument("--lex")
        .help("Directs it to run the lexer, but stop before parsing")
        .flag();
    group.add_argument("--parse")
        .help("Directs it to run the lexer and parser, but stop before assembly generation")
        .flag();
    group.add_argument("--code-gen")
        .help("Directs it to perform lexing, parsing, and assembly generation, but stop before code emission")
        .flag();

    program.add_description("Cool C Compiler. Small C compiler written in C++.");
    program.add_epilog("© 2026-2027 Nathanaël Bontoux.");
}

// MARK: main
int main(int argc, char* argv[]) {

    argparse::ArgumentParser program("ccc", "0.0.1", argparse::default_arguments::help, false);
    parse_args(program);

    try {
        program.parse_args(argc, argv);
    }
    catch (const std::exception& err) {
        std::cerr << err.what() << std::endl;
        std::cerr << program;
        return 1;
    }

    std::cout << "Welcome to Cool C Compiler v" << VERSION << std::endl;
    std::cout << "Compiling " << program.get("files") << "..." << std::endl;

    std::ifstream file(program.get("files"));
    std::stringstream stream;
    stream << file.rdbuf();

    file.close();

    std::cout << "File read successfully" << std::endl;

    std::string str = stream.str();

    Tokenizer tokenizer = Tokenizer(TOKENS);
    std::vector<Token> tokens = tokenizer.tokenize(str);

    std::cout << "Lexer finished... : " << std::endl;
    for (const Token& token : tokens) std::cout << token << " - ";
    std::cout << std::endl;

    return EXIT_SUCCESS;
}