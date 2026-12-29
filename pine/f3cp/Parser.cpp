#include "Parser.h"
#include <stdexcept>

namespace f3cp {

    Parser::Parser(const std::vector<Token>& toks) : tokens(toks) {}

    std::vector<std::unique_ptr<Stmt>> Parser::Parse() {
        std::vector<std::unique_ptr<Stmt>> stmts;
        while (peek().type != END_OF_FILE) {
            stmts.push_back(statement());
        }
        return stmts;
    }

    std::unique_ptr<Stmt> Parser::statement() {
        if (match(FOR)) return forStatement();
        if (match(IF)) return ifStatement();
        return assignOrCall();
    }

    std::unique_ptr<Stmt> Parser::forStatement() {
        std::string var = peek().text;
        expect(IDENTIFIER);
        expect(ASSIGN);
        auto from = expression();
        expect(TO);
        auto to = expression();
        expect(DO);

        std::vector<std::unique_ptr<Stmt>> body;
        while (!match(END)) {
            body.push_back(statement());
        }

        return std::make_unique<ForStmt>(var, std::move(from), std::move(to), std::move(body));
    }

    std::unique_ptr<Stmt> Parser::ifStatement() {
        auto cond = expression();
        expect(THEN);

        std::vector<std::unique_ptr<Stmt>> thenBody;
        while (peek().type != ELSE && peek().type != END && peek().type != END_OF_FILE) {
            thenBody.push_back(statement());
        }

        std::vector<std::unique_ptr<Stmt>> elseBody;
        if (match(ELSE)) {
            while (!match(END)) {
                elseBody.push_back(statement());
            }
        }
        else {
            expect(END);
        }

        return std::make_unique<IfStmt>(std::move(cond), std::move(thenBody), std::move(elseBody));
    }

    std::unique_ptr<Stmt> Parser::assignOrCall() {
        std::string name = peek().text;
        expect(IDENTIFIER);

        if (match(ASSIGN)) {
            auto expr = expression();
            return std::make_unique<AssignStmt>(name, std::move(expr));
        }

        throw std::runtime_error("Expected assignment");
    }

    std::unique_ptr<Expr> Parser::expression() {
        return comparison();
    }

    std::unique_ptr<Expr> Parser::comparison() {
        auto left = term();

        while (peek().type == LT || peek().type == GT ||
            peek().type == LE || peek().type == GE ||
            peek().type == EQ || peek().type == NE) {
            char op = advance().text[0];
            auto right = term();
            left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right));
        }

        return left;
    }

    std::unique_ptr<Expr> Parser::term() {
        auto left = factor();

        while (match(PLUS) || match(MINUS)) {
            char op = tokens[pos - 1].text[0];
            auto right = factor();
            left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right));
        }

        return left;
    }

    std::unique_ptr<Expr> Parser::factor() {
        auto left = primary();

        while (match(STAR) || match(SLASH)) {
            char op = tokens[pos - 1].text[0];
            auto right = primary();
            left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right));
        }

        return left;
    }

    std::unique_ptr<Expr> Parser::primary() {
        // Number
        if (match(NUMBER)) {
            return std::make_unique<NumberExpr>(std::stod(tokens[pos - 1].text));
        }

        // Parentheses
        if (match(LPAREN)) {
            auto expr = expression();
            expect(RPAREN);
            return expr;
        }

        // Variable or function call
        if (peek().type == IDENTIFIER) {
            std::string name = advance().text;

            // Array index: var[expr]
            if (match(LBRACKET)) {
                auto offset = expression();
                expect(RBRACKET);
                return std::make_unique<IndexExpr>(name, std::move(offset));
            }

            // Function call: func(arg1, arg2)
            if (match(LPAREN)) {
                std::vector<std::unique_ptr<Expr>> args;
                if (peek().type != RPAREN) {
                    args.push_back(expression());
                    while (match(COMMA)) {
                        args.push_back(expression());
                    }
                }
                expect(RPAREN);
                return std::make_unique<CallExpr>(name, std::move(args));
            }

            // Simple variable
            return std::make_unique<VarExpr>(name);
        }

        throw std::runtime_error("Unexpected token: " + peek().text);
    }

    const Token& Parser::peek() const {
        return tokens[pos];
    }

    const Token& Parser::advance() {
        return tokens[pos++];
    }

    bool Parser::match(TokenType t) {
        if (peek().type == t) {
            advance();
            return true;
        }
        return false;
    }

    void Parser::expect(TokenType t) {
        if (!match(t)) {
            throw std::runtime_error("Expected token type");
        }
    }

} // namespace f3cp