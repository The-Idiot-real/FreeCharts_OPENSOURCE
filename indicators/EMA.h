#pragma once
#include "Indicator.h"

class EMA final : public Indicator
{
public:
    EMA(int period = 14);

    const char* Name() const override;
    void Init(const std::vector<Candle>& candles) override;
    void Compute(const std::vector<Candle>& candles) override;
    std::vector<IndicatorPlot> Plots() const override;

private:
    int period;
    double alpha;

    std::vector<double> ema;
    std::vector<IndicatorPlot> plots;
};
