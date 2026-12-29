#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include "f3cp/AST.h"
#include "../core/types.h"

class ScriptVM
{
public:
    std::string name = "F3CP";

    // Compiled program
    std::vector<std::unique_ptr<f3cp::Stmt>> program;

    // Variables → series values (per-bar storage)
    std::unordered_map<std::string, std::vector<double>> vars;

    // Loop counters & temp scalars
    std::unordered_map<std::string, double> scalars;

public:
    ScriptVM() = default;

    ScriptVM(const ScriptVM&) = delete;
    ScriptVM& operator=(const ScriptVM&) = delete;

    ScriptVM(ScriptVM&&) noexcept = default;
    ScriptVM& operator=(ScriptVM&&) noexcept = default;

    void load(std::vector<std::unique_ptr<f3cp::Stmt>>&& stmts);
    void run(const std::vector<Candle>& candles);

private:
    const std::vector<Candle>* candles = nullptr;
    int currentBar = 0;

    void executeStmt(f3cp::Stmt* stmt);
    double eval(const f3cp::Expr* expr);

    // Built-in functions
    double callFunction(const std::string& name, const std::vector<double>& args);
};