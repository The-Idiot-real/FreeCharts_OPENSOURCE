#include "F3CPEngine.h"

bool F3CPEngine::compile(const std::string& source, std::string& error)
{
    try {
        f3cp::Lexer lexer(source);
        auto tokens = lexer.Tokenize();

        f3cp::Parser parser(tokens);
        auto program = parser.Parse();

        m_vm.load(std::move(program));
        return true;
    }
    catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

void F3CPEngine::run(const std::vector<Candle>& candles)
{
    m_vm.run(candles);
}

ScriptVM& F3CPEngine::vm()
{
    return m_vm;
}

const ScriptVM& F3CPEngine::vm() const
{
    return m_vm;
}
