#pragma once
#include <string>
#include <memory>
#include <vector>

namespace f3cp {

    // ================ EXPRESSIONS ================

    struct Expr {
        virtual ~Expr() = default;
    };

    struct NumberExpr : Expr {
        double value;
        explicit NumberExpr(double v) : value(v) {}
    };

    struct VarExpr : Expr {
        std::string name;
        explicit VarExpr(std::string n) : name(std::move(n)) {}
    };

    struct IndexExpr : Expr {
        std::string name;
        std::unique_ptr<Expr> offset;
        IndexExpr(std::string n, std::unique_ptr<Expr> o)
            : name(std::move(n)), offset(std::move(o)) {}
    };

    struct BinaryExpr : Expr {
        char op;
        std::unique_ptr<Expr> left;
        std::unique_ptr<Expr> right;

        BinaryExpr(char o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
            : op(o), left(std::move(l)), right(std::move(r)) {}
    };

    struct CallExpr : Expr {
        std::string name;
        std::vector<std::unique_ptr<Expr>> args;

        CallExpr(std::string n, std::vector<std::unique_ptr<Expr>> a)
            : name(std::move(n)), args(std::move(a)) {}
    };

    // ================ STATEMENTS ================

    struct Stmt {
        virtual ~Stmt() = default;
    };

    struct AssignStmt : Stmt {
        std::string name;
        std::unique_ptr<Expr> expr;

        AssignStmt(std::string n, std::unique_ptr<Expr> e)
            : name(std::move(n)), expr(std::move(e)) {}

        AssignStmt(AssignStmt&&) = default;
        AssignStmt& operator=(AssignStmt&&) = default;

        AssignStmt(const AssignStmt&) = delete;
        AssignStmt& operator=(const AssignStmt&) = delete;
    };

    struct ForStmt : Stmt {
        std::string var;
        std::unique_ptr<Expr> from;
        std::unique_ptr<Expr> to;
        std::vector<std::unique_ptr<Stmt>> body;

        ForStmt(std::string v, std::unique_ptr<Expr> f,
            std::unique_ptr<Expr> t, std::vector<std::unique_ptr<Stmt>> b)
            : var(std::move(v)), from(std::move(f)),
            to(std::move(t)), body(std::move(b)) {}

        ForStmt(ForStmt&&) = default;
        ForStmt& operator=(ForStmt&&) = default;

        ForStmt(const ForStmt&) = delete;
        ForStmt& operator=(const ForStmt&) = delete;
    };

    struct IfStmt : Stmt {
        std::unique_ptr<Expr> condition;
        std::vector<std::unique_ptr<Stmt>> thenBody;
        std::vector<std::unique_ptr<Stmt>> elseBody;

        IfStmt(std::unique_ptr<Expr> c,
            std::vector<std::unique_ptr<Stmt>> t,
            std::vector<std::unique_ptr<Stmt>> e)
            : condition(std::move(c)), thenBody(std::move(t)),
            elseBody(std::move(e)) {}

        IfStmt(IfStmt&&) = default;
        IfStmt& operator=(IfStmt&&) = default;

        IfStmt(const IfStmt&) = delete;
        IfStmt& operator=(const IfStmt&) = delete;
    };

} // namespace f3cp