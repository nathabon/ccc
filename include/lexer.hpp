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
    _identifier, 

    _lit_int,
    _lit_char,
    _lit_string,

    _key_void,
    _key_int,
    _key_return,

    _key_semi,
    _key_parenthesis_open,
    _key_parenthesis_close,
    _key_brace_open,
    _key_brace_close,
};

std::ostream& operator<< (std::ostream& stream, TokenType tt);

// MARK: TokenReg
struct TokenReg {
    TokenType id;;
    std::regex rgx;
    bool isKeyword;

    TokenReg(TokenType _id, std::string _rgx, bool _isKeyword = true);

    inline bool matches(std::string str) const {
        return std::regex_match(str, rgx);
    }

    std::optional<std::smatch> matchesMax(const std::string& str) const;
};

inline std::vector<TokenReg> TOKENS = {
    {TokenType::_lit_int, "[0-9]+\\b", false},
    {TokenType::_key_int, "int\\b"},
    {TokenType::_key_void, "void\\b"},
    {TokenType::_key_return, "return\\b"},
    {TokenType::_identifier, "[a-zA-Z_]\\w*\\b", false},
    {TokenType::_key_parenthesis_open, "\\("},
    {TokenType::_key_parenthesis_close, "\\)"},
    {TokenType::_key_brace_open, "\\{"},
    {TokenType::_key_brace_close, "\\}"},
    {TokenType::_key_semi, ";"}
};

// MARK: Token
struct Token {
    TokenReg type;
    std::optional<std::string> value;
};

// MARK: Tokenizer
class Tokenizer {
public:
    std::vector<TokenReg> tokens;
    std::map<TokenType, TokenReg> tokens_map;
    std::vector<TokenReg> tokens_keyword;

    Tokenizer(std::vector<TokenReg> _tokens);

    void initialize_tokens_map();
    void initialize_tokens_keywords();

    std::optional<Token> matchesAnyToken(const std::string& str);
    std::tuple<std::optional<Token>, std::smatch> findLonguestMatch(std::string str);
    std::vector<Token> tokenize(std::string str);
};

std::ostream& operator<< (std::ostream& stream, Token token);

#endif