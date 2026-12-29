#pragma once
#include <unordered_map>
#include <string>
#include "AST.h"

class VM {
public:
    void Execute(const std::vector<AssignStmt>& program);

    double Get(const std::string& name) const;

private:
    double eval(const Expr* e);

    std::unordered_map<std::string, double> vars;
};
