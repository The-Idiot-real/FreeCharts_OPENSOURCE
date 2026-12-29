#pragma once
#include "Token.h"
#include <string>
#include <vector>

namespace f3cp {

    class Lexer {
    public:
        explicit Lexer(const std::string& source);
        std::vector<Token> Tokenize();

    private:
        Token nextToken();
        char peek() const;
        char advance();
        bool isAtEnd() const;
        void skipWhitespace();

        std::string source;
        size_t pos = 0;
    };

} // namespace f3cp