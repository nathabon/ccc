#ifndef __MAIN__

#define __MAIN__

#include <fstream>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstdlib>
#include <unistd.h>

#include "backend/target.hpp"

enum class StageType {
    Lexer, Parser, SemanticAnalysis, Tac, Codegen, Assembly, Object, Link 
};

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


#endif