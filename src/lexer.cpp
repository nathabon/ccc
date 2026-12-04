#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <string>
#include <vector>
#include <fstream>
#include <tuple>

#include "lexer.hpp"

// MARK: TokenType
std::ostream& operator<< (std::ostream& stream, TokenType tt) {
    const std::string nameTT[] = { 
        "ID",
        "Int Lit", "Char Lit", "String Lit",
        "void Key", "int key", "return key",
        "Semi ;", "Parenthesis open (", "Parenthesis close )", "Brace open {", "Brace close }" 
    };
    return stream << nameTT[tt];
}


// MARK: TokenReg
TokenReg::TokenReg(TokenType _id, std::string _rgx, bool _isKeyword) : id(_id), rgx(std::regex(_rgx)), isKeyword(_isKeyword) { }

std::optional<std::smatch> TokenReg::matchesMax(const std::string& str) const {
    std::smatch match;

    if (std::regex_search(str, match, rgx,std::regex_constants::match_continuous))
        return match;

    return std::nullopt;
}

// MARK: Tokenizer
Tokenizer::Tokenizer(std::vector<TokenReg> _tokens) : tokens(_tokens), tokens_map(), tokens_keyword() {
    initialize_tokens_keywords();
    initialize_tokens_map();
}
void Tokenizer::initialize_tokens_map() {
    for (TokenReg token : tokens) {
        tokens_map.insert({token.id, token});
    }
}

void Tokenizer::initialize_tokens_keywords() {
    tokens_keyword.clear();
    std::copy_if(tokens.begin(), tokens.end(), std::back_inserter(tokens_keyword), [](const TokenReg& token){ return token.isKeyword; });
}


std::optional<Token> Tokenizer::matchesAnyToken(const std::string& str) {
    for (const TokenReg& token : tokens) {
        if (token.matches(str)) {
            return Token{token, str};
        }
    }
    return std::nullopt;
}

std::tuple<std::optional<Token>, std::smatch> Tokenizer::findLonguestMatch(std::string str) {    
    std::smatch mMatch;
    std::smatch match;
    std::optional<Token> token;
    for (const TokenReg& _token : tokens) {
        std::optional<std::smatch> _match = _token.matchesMax(str);

        if (_match.has_value()) {
            match = _match.value();

            if (match.length() == mMatch.length() && _token.isKeyword) { // prioritise keybord over identifier
                mMatch = match;
                token = Token{_token, match.str()};
            } else if  (match.length() > mMatch.length()) {
                mMatch = match;
                token = Token{_token, match.str()};
            }
        }
    }

    return {token, mMatch};
}

std::vector<Token> Tokenizer::tokenize(std::string str) {
    std::string espace = " \n\b";

    std::vector<Token> tokens;
    while (!str.empty()) {
        // remove whitespaces and backlines
        str.erase(0, str.find_first_not_of(espace));

        // find longuest token match
        std::tuple<std::optional<Token>, std::smatch> match(findLonguestMatch(str));

        // no token found
        if (!std::get<0>(match).has_value()) {
            std::cerr << "Wrong syntax" << str << std::endl;
            throw EXIT_FAILURE;
        }

        Token token = std::get<0>(match).value();
        std::smatch _match = std::get<1>(match);
        tokens.push_back(token);

        str.erase(0, _match.length());
    }

    return tokens;
}   


std::ostream& operator<< (std::ostream& stream, Token token) {
    return stream << "Token(" << token.type.id << ", '" << token.value.value() << "')";
}