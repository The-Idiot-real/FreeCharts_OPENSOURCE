#include "Lexer.h"
#include <cctype>
#include <stdexcept>

namespace f3cp {

    Lexer::Lexer(const std::string& src) : source(src) {}

    std::vector<Token> Lexer::Tokenize() {
        std::vector<Token> tokens;
        while (!isAtEnd()) {
            skipWhitespace();
            if (isAtEnd()) break;
            tokens.push_back(nextToken());
        }
        tokens.push_back(Token{ END_OF_FILE, "" });
        return tokens;
    }

    Token Lexer::nextToken() {
        char c = peek();

        // Numbers
        if (std::isdigit(c)) {
            std::string num;
            while (std::isdigit(peek()) || peek() == '.') {
                num += advance();
            }
            return Token{ NUMBER, num };
        }

        // Identifiers & keywords
        if (std::isalpha(c) || c == '_') {
            std::string id;
            while (std::isalnum(peek()) || peek() == '_') {
                id += advance();
            }

            // Keywords
            if (id == "for") return Token{ FOR, id };
            if (id == "to") return Token{ TO, id };
            if (id == "do") return Token{ DO, id };
            if (id == "end") return Token{ END, id };
            if (id == "if") return Token{ IF, id };
            if (id == "then") return Token{ THEN, id };
            if (id == "else") return Token{ ELSE, id };

            return Token{ IDENTIFIER, id };
        }

        // Single-char operators
        advance();
        switch (c) {
        case '+': return Token{ PLUS, "+" };
        case '-': return Token{ MINUS, "-" };
        case '*': return Token{ STAR, "*" };
        case '/': return Token{ SLASH, "/" };
        case '(': return Token{ LPAREN, "(" };
        case ')': return Token{ RPAREN, ")" };
        case '[': return Token{ LBRACKET, "[" };
        case ']': return Token{ RBRACKET, "]" };
        case ',': return Token{ COMMA, "," };
        case '<':
            if (peek() == '=') { advance(); return Token{ LE, "<=" }; }
            return Token{ LT, "<" };
        case '>':
            if (peek() == '=') { advance(); return Token{ GE, ">=" }; }
            return Token{ GT, ">" };
        case '=':
            if (peek() == '=') { advance(); return Token{ EQ, "==" }; }
            return Token{ ASSIGN, "=" };
        case '!':
            if (peek() == '=') { advance(); return Token{ NE, "!=" }; }
            break;
        }

        throw std::runtime_error("Unknown character: " + std::string(1, c));
    }

    char Lexer::peek() const {
        return isAtEnd() ? '\0' : source[pos];
    }

    char Lexer::advance() {
        return source[pos++];
    }

    bool Lexer::isAtEnd() const {
        return pos >= source.size();
    }

    void Lexer::skipWhitespace() {
        while (!isAtEnd() && std::isspace(peek())) {
            advance();
        }
    }

} // namespace f3cp