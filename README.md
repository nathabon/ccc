# Cool C Compiler

A C Compiler for ARM64 on MacOS written in C++.

## Status and features

- [x] `main` function
- [x] `return` keyword with and int litteral
- [ ] Unary operators (`-`, `~`, ...)
- [ ] Binary operators (`+`, `-`, ...)
- [ ] Logical operators
- [ ] Local variables
- [ ] `if` statements
- [ ] Loops
- [ ] Functions
- [ ] Other types than `int`(`float`, `char`)
- [ ] Pointers and arrays

## Requirements

MacOS on Apple Silicon (M1 or newer) device is needed with the Xcode Command Line Tools `xcode-select --install`.

### Build

To build from source `git clone https://github.com/nathabon/ccc.git`, run `make`. Other make rules (`translate-gcc`) are used to compare the `.s` file with the one by GCC. 

```bash
make                                   # build ccc
make translate-gcc                     # test/main.c -> test/main.gcc.s
make translate-gcc CFILE=test/foo.c    # another file
```
The C++ standard is c++20, and [argparse](https://github.com/p-ranav/argparse) is needed to parse the arguments. 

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

## Usage

The usage is similar to GCC and Clang : `./ccc file.c` to compile, `./ccc file.c -o output`. 

```
Usage: ccc [--help] [-o VAR] [-arch VAR] [--debug] [--save-temps] [[--lex]|[--parse]|[--code-gen]|[-S]|[-c]] files

Cool C Compiler. Small C compiler written in C++

Positional arguments:
  files         

Optional arguments:
  -h, --help    shows help message and exits 
  -o            Path of the output file 
  -arch         Architecture of the output. [nargs=0..1] [default: "arm64"]
  --debug       Show debug output 
  --save-temps  Save .s and .o files to the current folder 
  --lex         Directs it to run the lexer, but stop before parsing 
  --parse       Directs it to run the lexer and parser, but stop before assembly generation 
  --code-gen    Directs it to perform lexing, parsing, and assembly generation, but stop before code emission 
  -S            Directs it to perform lexing, parsing, assembly generation, and ASM file, but stop before object file 
  -c            Directs it to perform lexing, parsing, assembly generation, ASM file, and Object file, but stop before linker 

MIT License
Copyright © 2026-2027 Bontoux Nathanaël
```

## How it works

I followed the usual compiler pipeline : lexer, parser, C AST, assembly AST, emitter, then the assembler and linker. 

See [C PCRE Syntax](#c-pcre-syntax), [C Formal Grammar](#c-formal-grammar) and [Assembly Grammar](#assembly-grammar) for the more informations. 

### C PCRE Syntax

This is the first step, the tokenizer. It's used to check if the syntax of the C code is correct. It has now just a few keyboards, and will expand in the future. 

| Token | Regex |
| - | - |
| Identifier | `[a-zA-Z_]\w*\b` |
| Int literal | `[0-9]+\b` |
| Char literal | none |
| String literal | none |
| void Keyword | `void\b` |
| int Keyword | `int\b` |
| return Keyword | `return\b` |

There are others token, that are self explanatory : `(`, `)`, `{`, `}`

### C Formal Grammar

This is the second step, the parser. It's used to check if every tokens are is the right place, that there is no missing semicolon or brace, that expressions are correctly formatted... It's small for now, and will expand in the future. 

```ebnf
<program> ::= <function>
<function> ::= "int" <identifier> "(" "void" ")" "{" <statement> "}"
<statement> ::= "return" <exp> ";"
<exp> ::= <int>
<identifier> ::= ? An identifier token ?
<int> ::= ? A constant token ?
```

### Assembly Grammar

```ASDL
program = Program(function_definition* functions)
function_definition = Function(identifier name, instruction* instructions)
instruction = Mov(location src, operand dst) | Ret
location = Register | Pseudo
operand = Imm(int) | Register | Pseudo
```

## Roadmap

For now, I just want to be able to compile a small C program. I would also want to deal with pointers, but I know it's a big step. Also, being able to build it and make it work for other architectures than ARM64 (X86, X64...) and other OS that MacOS would be great, but it's not my priority right now. 

## Credits

Based on the book [Writing a C Compiler](https://learning.oreilly.com/library/view/writing-a-c/9781098182229) by [Nora Sandler](https://github.com/nora-sandler)

Usage of AI to explain concepts and help with overall design, but I tried not to use it for code generation.  

## License

MIT License
Copyright© 2026-2027 Bontoux Nathanaël