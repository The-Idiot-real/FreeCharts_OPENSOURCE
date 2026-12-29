#pragma once

#include <string>
#include <vector>

#include "../pine/f3cp/Lexer.h"
#include "../pine/f3cp/Parser.h"
#include "../pine/ScriptVM.h"

class F3CPEngine {
public:
    bool compile(const std::string& source, std::string& error);
    void run(const std::vector<Candle>& candles);

    ScriptVM& vm();
    const ScriptVM& vm() const;   // ✅ CONST OVERLOAD

private:
    ScriptVM m_vm;
};
