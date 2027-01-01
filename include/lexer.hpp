#pragma once

#ifndef __LEXER__

#define __LEXER__


#include <map>
#include <optional>
#include <regex>
#include <string>
#include <vector>
#include <fstream>
#include <tuple>

// MARK: TokenType

// TODO: add goto and label

enum TokenType {
    Identifier, 

    LitInt,
    LitChar,
    LitString,

    KeyVoid,
    KeyInt,
    KeyReturn,
    KeyIf,
    KeyElse,
    KeyDo,
    KeyWhile,
    KeyFor,
    KeyBreak,
    KeyContinue,

    SymSemi,
    SymEqual,
    SymComma,
    SymParenthesisOpen,
    SymParenthesisClose,
    SymBraceOpen,
    SymBraceClose,
    SymQuestionMark,
    SymColon,

    ArithmeticBitwiseNot,
    ArithmeticBitwiseAnd,
    ArithmeticBitwiseOr,
    ArithmeticBitwiseXor,
    ArithmeticPlus,
    ArithmeticMinus,
    ArithmeticIncrement,
    ArithmeticDecrement,
    ArithmeticMultiply,
    ArithmeticDivide,
    ArithmeticPercent,
    ArithmeticShiftLeft,
    ArithmeticShiftRight,
    ArithmeticIBitwiseAnd,
    ArithmeticIBitwiseOr,
    ArithmeticIBitwiseXor,
    ArithmeticIPlus,
    ArithmeticIMinus,
    ArithmeticIMultiply,
    ArithmeticIDivide,
    ArithmeticIPercent,
    ArithmeticIShiftLeft,
    ArithmeticIShiftRight,

    LogicNot,
    LogicAnd,
    LogicOr,
    LogicEqual,
    LogicNotEqual,
    LogicGreater,
    LogicLess,
    LogicGreaterEqual,
    LogicLessEqual,
};

std::ostream& operator<< (std::ostream& stream, TokenType tt);

// MARK: TokenReg
struct TokenReg {
    TokenType id;
    std::regex rgx;
    bool isKeyword;

    TokenReg(TokenType _id, std::string _rgx, bool _isKeyword = false);

    inline bool matches(std::string str) const {
        return std::regex_match(str, rgx);
    }

    std::optional<std::smatch> matchesMax(const std::string& str) const;
};

inline std::vector<TokenReg> TOKENS = {
    {TokenType::Identifier,         "[a-zA-Z_]\\w*\\b",},

    {TokenType::LitInt,             "[0-9]+\\b",},

    {TokenType::KeyInt,             "int\\b", true},
    {TokenType::KeyVoid,            "void\\b", true},
    {TokenType::KeyReturn,          "return\\b", true},
    {TokenType::KeyIf,              "if\\b", true},
    {TokenType::KeyElse,            "else\\b", true},
    {TokenType::KeyDo,              "do\\b", true},
    {TokenType::KeyWhile,           "while", true},
    {TokenType::KeyFor,             "for\\b", true},
    {TokenType::KeyBreak,           "break\\b", true},
    {TokenType::KeyContinue,        "continue\\b", true},
    
    {TokenType::SymSemi,             ";"},
    {TokenType::SymEqual,            "="},
    {TokenType::SymComma,             ","},
    {TokenType::SymParenthesisOpen,  "\\("},
    {TokenType::SymParenthesisClose, "\\)"},
    {TokenType::SymBraceOpen,        "\\{"},
    {TokenType::SymBraceClose,       "\\}"},  
    {TokenType::SymQuestionMark,     "\\?"},
    {TokenType::SymColon,            "\\:"},  

    {TokenType::ArithmeticBitwiseNot,  "~"},
    {TokenType::ArithmeticBitwiseAnd,  "&"},
    {TokenType::ArithmeticBitwiseOr,   "\\|"},
    {TokenType::ArithmeticBitwiseXor,  "\\^"},
    {TokenType::ArithmeticPlus,        "\\+"},
    {TokenType::ArithmeticMinus,       "-"},
    {TokenType::ArithmeticIncrement,   "\\+\\+"},
    {TokenType::ArithmeticDecrement,   "--"},
    {TokenType::ArithmeticMultiply,    "\\*"},
    {TokenType::ArithmeticDivide,      "/"},    
    {TokenType::ArithmeticPercent,     "%"},
    {TokenType::ArithmeticShiftLeft,   "<<"},
    {TokenType::ArithmeticShiftRight,  ">>"},
    {TokenType::ArithmeticIBitwiseAnd, "&="},
    {TokenType::ArithmeticIBitwiseOr,  "\\|="},
    {TokenType::ArithmeticIBitwiseXor, "\\^="},
    {TokenType::ArithmeticIPlus,       "\\+="},
    {TokenType::ArithmeticIMinus,      "-="}, 
    {TokenType::ArithmeticIMultiply,   "\\*="},
    {TokenType::ArithmeticIDivide,     "/="},
    {TokenType::ArithmeticIPercent,    "%="},
    {TokenType::ArithmeticIShiftLeft,  "<<="},
    {TokenType::ArithmeticIShiftRight, ">>="},

    {TokenType::LogicNot,          "!"},
    {TokenType::LogicAnd,          "&&"},
    {TokenType::LogicOr,           "\\|\\|"},
    {TokenType::LogicEqual,        "=="},
    {TokenType::LogicNotEqual,     "!="},
    {TokenType::LogicGreater,      ">"},
    {TokenType::LogicLess,         "<"},
    {TokenType::LogicGreaterEqual, ">="},
    {TokenType::LogicLessEqual,    "<="},
};

// MARK: Token
struct Token {
    // TODO: add line and collumn
    TokenType type;
    std::optional<std::string> value;
};

// MARK: Tokenizer
class Tokenizer {
public:
    std::vector<TokenReg> tokens;

    Tokenizer(std::vector<TokenReg> _tokens);

    std::optional<Token> matchesAnyToken(const std::string& str);
    std::tuple<std::optional<Token>, size_t> findLonguestMatch(const std::string&);
    std::vector<Token> tokenize(std::string str);
};

std::ostream& operator<< (std::ostream& stream, Token token);

#endif