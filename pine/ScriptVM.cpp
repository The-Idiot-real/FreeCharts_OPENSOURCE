#include "ScriptVM.h"
#include <cmath>
#include <algorithm>

void ScriptVM::load(std::vector<std::unique_ptr<f3cp::Stmt>>&& stmts)
{
    program = std::move(stmts);
    vars.clear();
    scalars.clear();
}

void ScriptVM::run(const std::vector<Candle>& cands)
{
    if (program.empty() || cands.empty()) return;

    candles = &cands;
    const int N = (int)cands.size();

    // Pre-allocate series for top-level assignments
    for (auto& stmt : program) {
        if (auto* assign = dynamic_cast<f3cp::AssignStmt*>(stmt.get())) {
            vars[assign->name].assign(N, NAN);
        }
    }

    // Execute per bar
    for (int i = 0; i < N; ++i) {
        currentBar = i;
        scalars.clear();

        for (auto& stmt : program) {
            executeStmt(stmt.get());
        }
    }

    candles = nullptr;
}

void ScriptVM::executeStmt(f3cp::Stmt* stmt)
{
    using namespace f3cp;

    if (auto* assign = dynamic_cast<AssignStmt*>(stmt)) {
        double val = eval(assign->expr.get());
        vars[assign->name][currentBar] = val;
    }
    else if (auto* forStmt = dynamic_cast<ForStmt*>(stmt)) {
        int from = (int)eval(forStmt->from.get());
        int to = (int)eval(forStmt->to.get());

        for (int i = from; i <= to; ++i) {
            scalars[forStmt->var] = (double)i;
            for (auto& s : forStmt->body) {
                executeStmt(s.get());
            }
        }
    }
    else if (auto* ifStmt = dynamic_cast<IfStmt*>(stmt)) {
        double cond = eval(ifStmt->condition.get());
        if (cond != 0.0) {
            for (auto& s : ifStmt->thenBody) {
                executeStmt(s.get());
            }
        }
        else {
            for (auto& s : ifStmt->elseBody) {
                executeStmt(s.get());
            }
        }
    }
}

double ScriptVM::eval(const f3cp::Expr* expr)
{
    using namespace f3cp;

    if (!expr) return NAN;

    // Number literal
    if (auto* n = dynamic_cast<const NumberExpr*>(expr)) {
        return n->value;
    }

    // Variable
    if (auto* v = dynamic_cast<const VarExpr*>(expr)) {
        const std::string& name = v->name;

        // Built-in price series
        if (name == "close") return (*candles)[currentBar].close;
        if (name == "open")  return (*candles)[currentBar].open;
        if (name == "high")  return (*candles)[currentBar].high;
        if (name == "low")   return (*candles)[currentBar].low;

        // Special: bar_index
        if (name == "bar_index") return (double)currentBar;

        // Loop counter
        if (scalars.count(name)) return scalars[name];

        // Series variable
        auto it = vars.find(name);
        if (it != vars.end() && currentBar < (int)it->second.size()) {
            return it->second[currentBar];
        }

        return NAN;
    }

    // Array indexing
    if (auto* idx = dynamic_cast<const IndexExpr*>(expr)) {
        int offset = (int)eval(idx->offset.get());
        int targetBar = currentBar - offset;

        if (targetBar < 0 || targetBar >= (int)candles->size()) return NAN;

        if (idx->name == "close") return (*candles)[targetBar].close;
        if (idx->name == "open")  return (*candles)[targetBar].open;
        if (idx->name == "high")  return (*candles)[targetBar].high;
        if (idx->name == "low")   return (*candles)[targetBar].low;

        auto it = vars.find(idx->name);
        if (it != vars.end() && targetBar < (int)it->second.size()) {
            return it->second[targetBar];
        }

        return NAN;
    }

    // Binary operation
    if (auto* b = dynamic_cast<const BinaryExpr*>(expr)) {
        double lhs = eval(b->left.get());
        double rhs = eval(b->right.get());

        switch (b->op) {
        case '+': return lhs + rhs;
        case '-': return lhs - rhs;
        case '*': return lhs * rhs;
        case '/': return rhs != 0.0 ? lhs / rhs : NAN;
        case '<': return lhs < rhs ? 1.0 : 0.0;
        case '>': return lhs > rhs ? 1.0 : 0.0;
        case '=': return lhs == rhs ? 1.0 : 0.0; // ==
        case '!': return lhs != rhs ? 1.0 : 0.0; // !=
        }
    }

    // Function call
    if (auto* call = dynamic_cast<const CallExpr*>(expr)) {
        std::vector<double> args;
        for (auto& arg : call->args) {
            args.push_back(eval(arg.get()));
        }
        return callFunction(call->name, args);
    }

    return NAN;
}

double ScriptVM::callFunction(const std::string& name, const std::vector<double>& args)
{
    // SMA (simple moving average)
    if (name == "sma" && args.size() == 2) {
        int length = (int)args[1];
        if (currentBar < length - 1) return NAN;

        double sum = 0;
        for (int i = 0; i < length; ++i) {
            sum += (*candles)[currentBar - i].close;
        }
        return sum / length;
    }

    // EMA
    if (name == "ema" && args.size() == 2) {
        // Simplified: just return SMA for now
        // Full EMA requires state tracking
        int length = (int)args[1];
        if (currentBar < length - 1) return NAN;

        double sum = 0;
        for (int i = 0; i < length; ++i) {
            sum += (*candles)[currentBar - i].close;
        }
        return sum / length;
    }

    // MAX
    if (name == "max" && args.size() >= 2) {
        return *std::max_element(args.begin(), args.end());
    }

    // MIN
    if (name == "min" && args.size() >= 2) {
        return *std::min_element(args.begin(), args.end());
    }

    // ABS
    if (name == "abs" && args.size() == 1) {
        return std::abs(args[0]);
    }

    // SQRT
    if (name == "sqrt" && args.size() == 1) {
        return std::sqrt(args[0]);
    }

    return NAN;
}