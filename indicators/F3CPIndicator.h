#pragma once
#include "Indicator.h"
#include "../scripting/F3CPEngine.h"

class F3CPIndicator : public Indicator
{
public:
    F3CPIndicator();

    const char* Name() const override;

    void Init(const std::vector<Candle>& candles) override;
    void Compute(const std::vector<Candle>& candles) override;
    std::vector<IndicatorPlot> Plots() const override;

    // script access
    F3CPEngine& Engine();

private:
    F3CPEngine engine;
    std::vector<double> values;
    std::vector<IndicatorPlot> plots;
    std::string seriesName;
};