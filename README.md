# Cool C Compiler

A C Compiler for ARM64 / X86_64 written in C++. 

## Table of Contents

* [Status and features](#status-and-features)
  * [Features](#features)
  * [What's working](#whats-working)
  * [Status](#status)
  * [Known issues](#known-issues)
* [Usage](#usage)
  * [Requirements](#requirements)
  * [Build](#build)
  * [Dependencies](#dependencies)
  * [Test units](#test-units)
* [How it works](#how-it-works)
  * [C PCRE Syntax](#c-pcre-syntax)
  * [C Formal Grammar](#c-formal-grammar)
  * [Three-Adress Code](#three-adress-code)
  * [Assembly Grammar](#assembly-grammar)
  * [Optimisations](#optimisations)
* [Roadmap](#roadmap)
* [Credits](#credits)
* [License](#license)

## Status and features

The backend for X86_64 is still in development, with heavy limitations. See the table below to see what's working on both architectures. 

### Features

- [x] `main` function (ARM64, X86_64)
- [x] `return` keyword with and int litteral (ARM64, X86_64)
- [x] Unary operators (`-`, `~`, ...) (ARM64, X86_64)
- [x] Binary arithmetic operators (`+`, `-`, ...) (ARM64, X86_64)
- [x] Binary bitwise operators (`&`, `|`, ...) (ARM64, X86_64)
- [x] Comparaisons (`<`, `>=`, ...) (ARM64, X86_64)
- [x] Logical operators (ARM64, X86_64)
- [x] Local variables (ARM64, X86_64)
- [x] `if` statements (ARM64, X86_64)
- [x] Loops (ARM64, X86_64)
- [x] Functions (ARM64)
- [ ] Better error management and report
- [ ] Other types than `int`(`float`, `char`)
- [ ] Pointers and arrays
- [ ] Preprocessor (comments and inlcludes)

### What's working ?

The ARM64 is working for Apple Silicon MacOS and Linux, and X86_64 is working for MacOS. 

Right now, a code like that is working for ARM64 and X86_64
```c
int add(int a, int b) {
  return a + b;
}

int main() {
  int a = 5;
  int b = 3;
  for (int i = 0; i > 5; i++) {
    if (a > b) {
      a += b * 2;
      a ^= b | 1;
    } else {
      a <<= 1;
    }
  }
  
  return add(a, b) + (a > 10) && (b != 0);
}
```

To see all what's working, see [valid tests](/test/valid).

### Status

I'm currently working on adding functions for X86_64, adding a pre-processor and having a better error management, and multifile system.

### Known issues

- Remaider symbol `%` is accepted during the lexer / parser, but is not implemented in the assembly translation
- Dividing by 0 return 1
- Tests on MacOs are very slow compared to those on Linux, because of `cc` I think
- X86_64 is only working for MacOS
- On x86_64-macos, the file is slow to run
- On x86_64-macos, this warning appears `ld: warning: no platform load command found in 'file', assuming: macOS`
- The code is not optimized at all...
- FUnctions are not yet implemented for X86_64

## Usage

The usage is similar to GCC and Clang : `./ccc file.c` to compile, `./ccc file.c -o output`. 

```
Usage: ccc [--help] [--output VAR] [--target VAR] [--debug] [--no-print] [--save-temps] [[--lex]|[--parse]|[--validate]|[--tac]|[--code-gen]|[-S]|[-c]] files

Cool C Compiler v0.0.10. Small C compiler written in C++

Positional arguments:
  files         

Optional arguments:
  -h, --help    shows help message and exits 
  -o, --output  Path of the output file 
  -t, --target  Target of the output [nargs=0..1] [default: "arm64-linux"]
  --debug       Show debug output 
  --no-print    Removes all the outputs by the compiler, except for errors 
  --save-temps  Save .s and .o files to the current folder 
  --lex         Directs it to run the lexer, but stop before parsing 
  --parse       Directs it to run the lexer and parser, but stop before semantic analysis 
  --validate    Directs it to run the lexer, parser and semantic analysis, but stop before TAC generation 
  --tac         Directs it to run the lexer, parser, semantic analysis and TAC generation but stop before assembly generation 
  --code-gen    Directs it to run the lexer, parser, semantic analysis, TAC generation, and assembly generation, but stop before code emission 
  -S            Directs it to run the lexer, parser, semantic analysis, TAC generation, assembly generation, and ASM file, but stop before object file 
  -c            Directs it to run the lexer, parser, semantic analysis, TAC generation, assembly generation, ASM file, and Object file, but stop before linker 

MIT License
Copyright © 2026-2027 Bontoux Nathanaël
```

### Requirements

MacOS on Apple Silicon (M1 or newer) or Linux for ARM64, and MacOS for X86_64. 

#### MacOs

To build on MacOs, you can do with the Xcode Command Line Tools `xcode-select --install` or with `brew install llvm`.

#### Linux
To build on Linux, install `gcc`.

```bash
$ sudo apt-get update
$ sudo apt install build-essential
```

### Build

To build from source `git clone https://github.com/nathabon/ccc.git`, run `make`. Other make rules (`translate-gcc`) are used to compare the `.s` file with the one by GCC. 

```bash
make                                # build ccc
make re                             # delete all objects and re-build
make translate-gcc                  # test/main.c -> test/main.gcc.s
make translate-gcc CFILE=test/foo.c # another file
```
The C++ standard is c++20

### Dependencies

They already are in the folder, but if you want the source, or to update them :
- [argparse](https://github.com/p-ranav/argparse) to parse the arguments
- [doctest](https://github.com/doctest/doctest) to make [test units](#test-units)

### Test units

I'm using [doctest](https://github.com/doctest/doctest/tree/master). 
If you want to test cases (valid, invalid, return codes...), there is test units for you to try

```bash
make test                          # build ccc and the tests, then run all
make test-build                    # build only
make test ARGS='-sc=return_2__3'   # one C file (subcase filter)
make test ARGS='-tc=*rejected*'    # only the invalid-programs test case
make test ARGS='-ltc'              # list the test cases
```

If however you want to test a specific feature or a part of the pipeline (lexer, parser, emitter...), you can do

```bash
./bin/test_runner -sf="*test_parser*"    # only tests defined in test_parser.cpp
./bin/test_runner -tc="*parser*"         # only test cases whose name matches
./bin/test_runner -sc="return_2*"        # only matching subcases (e.g. one C file)
```
or 
```bash
make test-parser
make test-lexer
```

## How it works

I followed the usual compiler pipeline : lexer, parser, C AST, semantic analysis, TAC, assembly AST, assembly passes, emitter, then the assembler and linker. 

See [C PCRE Syntax](#c-pcre-syntax), [C Formal Grammar](#c-formal-grammar), [Three-Adress Code](#three-adress-code), [Assembly Grammar](#assembly-grammar) for more informations. 

### C PCRE Syntax

This is the first step, the tokenizer. It's used to check if the syntax of the C code is correct. It has now just a few keyboards, and will expand in the future. 

| Token | Regex |
| - | - |
| Identifier | `[a-zA-Z_]\w*\b` |
| Int literal | `[0-9]+\b` |
| Char literal | none |
| String literal | none |
| key Keyword | `key\b` |

With a few keywords : `int`, `void`, `return`, `if`, `for`, `while`, `do`, `break`, `continue`...

There are others token, that are self explanatory : `(`, `)`, `{`, `}`, `+`, `-`...

The full implementation is in [lexer.hpp](/include/lexer.hpp)

### C Formal Grammar

This is the second step, the parser. It's used to check if every tokens are is the right place, that there is no missing semicolon or brace, that expressions are correctly formatted... It's small for now, and will expand in the future. 

The full implementation is in [parser.hpp](/include/parser.hpp)

```ebnf
<program> ::= <function>
<function> ::= "int" <identifier> "(" [ "void" ] ")" <block>
<block-item> ::= <statement> | <declaration>
<block> ::= "{" {<block-item>} "}"
<declaration> ::= "int" <identifier> ["=" <exp>] ";"
<statement> ::= 
  | "return" <exp> ";" 
  | <exp> ";" 
  | "if" "(" <exp> ")" <statement> ["else" <statement>] 
  | <block> 
  | "continue" ";"
  | "break" ";"
  | "while" "(" <exp> ")" <statement>
  | "do" <statement> "while" "(" <exp> ")" ";"
  | "for" "(" [ <for-init> | ";" ] [ <exp> ] ";" [ <exp> ] ")" <statement>
  | ";"
<exp> ::= <factor> | <exp> <binop> <exp> | <exp> "?" <exp> ":" <exp>
<factor>  ::= <unop> <factor> | ( "++" | "--" ) <factor> | <primary> { "++" | "--" }
<primary> ::= <int> | <identifier> | "(" <exp> ")"

<unop> ::= "-" | "~" | "!"
<binop> ::= 
  | "&" | "|" | "^"
  | "&=" | "|=" | "^="
  | "+" | "-" | "*" | "/" | "%" | "<<" | ">>"
  | "+=" | "-=" | "*=" | "/=" | "%=" | "<<=" | ">>="
  | "&&" | "||"
  | "==" | "!=" | ">" | "<" | ">=" | "<="
  | "="

<identifier> ::= ? An identifier token ?
<int> ::= ? A constant token ?

```

### Three-Adress Code

This step is to translate from the C grammar to the Assembly grammar. It is used to make compatibility with other assembly architectures easier. 

The full implementation is in [tac.hpp](/include/tac.hpp)

```
program = Program(function_definition* functions)
function_definition = Function(identifier name, instruction* instructions)
instruction = 
  | Return(value) 
  | Unary(unary_operator, value src, Var(identifier) dst) | Binary(binary_operator, Var(identifier) dst, Var(identifier) lhs, Var(identifier) rhs)
  | Label(identifier) | Jump(identifier) | JumpIfZero(value condition, identifier target) | JumpIfNotZero(value condition, identifier target)
value = Constant(int) | Var(identifier)
unary_operator = Complement | Negate | Not
binary_operator = 
  | BitwiseAnd | BitwiseOr | BitwiseXor,
  | Add | Subtract | Multiply | Divide | Remainder | ShiftLeft | ShiftRight
  | And | Or
  | Equal | NotEqual | GreaterThan | LessThan | GeaterOrEqual | LessOrEqual
```

### Assembly Grammar

The full implementation for ARM64 is in [ast.hpp](/include/backend/arm64/ast.hpp)

```
program = Program(function_definition* functions)
function_definition = Function(identifier name, instruction* instructions)
instruction = 
  | Ret
  | Mov(location src, operand dst) | Load(location dst, Mem src) | Store(location src, Mem dst)
  | Unary(unary_operator, location dst, operand src) | Binary(binary_operator, location dst, location lhs, location rhs) 
  | Cmp(operand lhs, operand rhs) | SetCond(cond, location dst)
  | Label(identifier) | Branch(identifier) | CondBranch(cond, identifier target) | BranchZero(operand cond, identifier target) | BranchNZero(operand cond, identifier target)
location = Register | Pseudo | Mem
operand = Imm(int) | Register | Pseudo | Mem
cond = EQ | NE | LT | LE | GT | GE | LO | LS | HI | HS
```

### Optimisations

- All temporary variables are stored in the stack

Right now there is none... In the future, constant folding and remove unnecessary Load / Store should be implemented. 

## Roadmap

For now, I just want to be able to compile a small C program. I would also want to deal with pointers, but I know it's a big step. Also, being able to build it and make it work for other architectures than ARM64 (X86_64, RISC-V...) and other OS that MacOS and Linux would be great, but it's not my priority right now. 

## Credits

Based on the book [Writing a C Compiler](https://learning.oreilly.com/library/view/writing-a-c/9781098182229) by [Nora Sandler](https://github.com/nora-sandler)

Usage of AI to explain concepts and help with overall design, but I tried not to use it for code generation.  

## License

MIT License
Copyright© 2026-2027 Bontoux Nathanaël