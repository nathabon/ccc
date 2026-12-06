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
enum TokenType {
    Identifier, 

    LitInt,
    LitChar,
    LitString,

    KeyVoid,
    KeyInt,
    KeyReturn,

    SymSemi,
    SymParenthesisOpen,
    SymParenthesisClose,
    SymBraceOpen,
    SymBraceClose,
};

std::ostream& operator<< (std::ostream& stream, TokenType tt);

// MARK: TokenReg
struct TokenReg {
    TokenType id;
    std::regex rgx;
    bool isKeyword;

    TokenReg(TokenType _id, std::string _rgx, bool _isKeyword = true);

    inline bool matches(std::string str) const {
        return std::regex_match(str, rgx);
    }

    std::optional<std::smatch> matchesMax(const std::string& str) const;
};

inline std::vector<TokenReg> TOKENS = {
    {TokenType::Identifier,         "[a-zA-Z_]\\w*\\b", false},

    {TokenType::LitInt,             "[0-9]+\\b", false},

    {TokenType::KeyInt,             "int\\b"},
    {TokenType::KeyVoid,            "void\\b"},
    {TokenType::KeyReturn,          "return\\b"},
    
    {TokenType::SymSemi,             ";", false},
    {TokenType::SymParenthesisOpen, "\\(", false},
    {TokenType::SymParenthesisClose, "\\)", false},
    {TokenType::SymBraceOpen,        "\\{", false},
    {TokenType::SymBraceClose,       "\\}", false},  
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