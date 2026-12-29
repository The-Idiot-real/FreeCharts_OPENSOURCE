#pragma once
#include "Token.h"
#include "AST.h"
#include <vector>
#include <memory>

namespace f3cp {

    class Parser {
    public:
        explicit Parser(const std::vector<Token>& tokens);
        std::vector<std::unique_ptr<Stmt>> Parse();

    private:
        const Token& peek() const;
        const Token& advance();
        bool match(TokenType t);
        void expect(TokenType t);

        std::unique_ptr<Stmt> statement();
        std::unique_ptr<Stmt> assignOrCall();
        std::unique_ptr<Stmt> forStatement();
        std::unique_ptr<Stmt> ifStatement();

        std::unique_ptr<Expr> expression();
        std::unique_ptr<Expr> comparison();
        std::unique_ptr<Expr> term();
        std::unique_ptr<Expr> factor();
        std::unique_ptr<Expr> primary();

        std::vector<Token> tokens;
        size_t pos = 0;
    };

} // namespace f3cp