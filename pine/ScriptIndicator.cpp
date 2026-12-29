#include "ScriptIndicator.h"

ScriptIndicator::ScriptIndicator(std::string source)
    : m_source(std::move(source))
{
}

const char* ScriptIndicator::Name() const
{
    return engine.vm().name.c_str();
}

void ScriptIndicator::Init(const std::vector<Candle>& candles)
{
    std::string error;
    if (!engine.compile(m_source, error))
    {
        engine.vm().name = "Pine Error";
        return;
    }

    engine.run(candles);
}

void ScriptIndicator::Compute(const std::vector<Candle>& candles)
{
    // Full recompute (Indicator fallback)
    engine.run(candles);
}

ScriptVM& ScriptIndicator::GetVM()
{
    return engine.vm();
}
