#pragma once

#include "../indicators/Indicator.h"
#include "../scripting/F3CPEngine.h"

class ScriptIndicator : public Indicator
{
public:
    explicit ScriptIndicator(std::string source);

    const char* Name() const override;

    void Init(const std::vector<Candle>& candles) override;
    void Compute(const std::vector<Candle>& candles) override;

    ScriptVM& GetVM();

private:
    std::string m_source;
    F3CPEngine engine;
};
