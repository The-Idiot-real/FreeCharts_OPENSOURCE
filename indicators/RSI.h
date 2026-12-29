#pragma once
#include "Indicator.h"
#include <vector>

class RSIIndicator : public Indicator
{
public:
    const char* Name() const override { return "RSI"; }

    void Init(const std::vector<Candle>& candles) override;
    void OnBar(const Candle& c, int index) override;
    std::vector<IndicatorPlot> Plots() const override;

private:
    std::vector<double> values;
    std::vector<IndicatorPlot> plots;
    double avgGain = 0;
    double avgLoss = 0;
};