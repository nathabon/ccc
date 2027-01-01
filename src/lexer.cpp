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
        "void Key", "int key", "return key", "if key", "else key", "do key", "while key", "for key", "break key", "continue key",
        "Semi ;", "Equal =", "Comma ,", "Parenthesis open (", "Parenthesis close )", "Brace open {", "Brace close }", "Question mark ?", "Colon :",
        "BitwiseNot ~", "BitwiseAnd &", "BitwiseOr |", "BitwiseXor ^", "Plus +", "Minus -", "Increment ++", "Decrement --", "Multiply *", "Divide /", "Percent %", "Shift left <<", "Shift right",
        "IBitwiseAnd &=", "IBitwiseOr |=", "IBitwiseXor ^=", "IPlus +=", "IMinus -=", "IMultiply *=", "IDivide /=", "IPercent %=", "IShift left <<=", "IShift right=",
        "Not !", "And &&", "Or ||", "Equal ==", "Not equal !=", "Greater than >" "Less than <", "Greater or equal >=", "Less or equal <=", 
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
Tokenizer::Tokenizer(std::vector<TokenReg> _tokens) : tokens(_tokens) { }

std::optional<Token> Tokenizer::matchesAnyToken(const std::string& str) {
    for (const TokenReg& token : tokens) {
        if (token.matches(str)) {
            return Token{token.id, str};
        }
    }
    return std::nullopt;
}

std::tuple<std::optional<Token>, size_t>
Tokenizer::findLonguestMatch(const std::string& str) {
    size_t maxLength = 0;
    std::optional<Token> token;

    for (const TokenReg& _token : tokens) {
        auto match = _token.matchesMax(str);

        if (!match.has_value()) continue;

        size_t length = match->length();
        // Ignore empty
        if (length == 0)
            continue;
        if (length > maxLength ||
            (length == maxLength && token.has_value() && _token.isKeyword)) {
            maxLength = length;
            token = Token{_token.id, match->str()};
        }
    }

    return {token, maxLength};
}

// TODO: add line and collumn
// TODO: switch to index rather than the whole file
std::vector<Token> Tokenizer::tokenize(std::string str) {
    std::string espace = " \t\n\r\f\v";

    std::vector<Token> tokens;
    while (!str.empty()) {
        // remove whitespaces and backlines
        str.erase(0, str.find_first_not_of(espace));
        if (str.empty()) break;

        // find longuest token match
        std::tuple<std::optional<Token>, size_t> match(findLonguestMatch(str));

        // no token found
        if (!std::get<0>(match).has_value()) {
            throw std::runtime_error("Wrong syntax here: " + str.substr(0, str.find_first_of(espace)));
        }

        Token token = std::get<0>(match).value();
        size_t size = std::get<1>(match);
        tokens.push_back(token);

        str.erase(0, size);
    }

    return tokens;
}   


std::ostream& operator<< (std::ostream& stream, Token token) {
    return stream << "Token(" << token.type << ", '" << token.value.value() << "')";
}