#pragma once
#include <string>

namespace f3cp {

    enum TokenType {
        NUMBER,
        IDENTIFIER,
        PLUS, MINUS, STAR, SLASH,
        LPAREN, RPAREN,
        LBRACKET, RBRACKET,      // NEW: [ ]
        ASSIGN,
        COMMA,                    // NEW: ,
        FOR, TO, DO, END,        // NEW: loop keywords
        IF, THEN, ELSE,          // NEW: conditionals
        LT, GT, LE, GE, EQ, NE,  // NEW: comparisons
        END_OF_FILE,
        UNKNOWN
    };

    struct Token {
        TokenType type;
        std::string text;
    };

} // namespace f3cp