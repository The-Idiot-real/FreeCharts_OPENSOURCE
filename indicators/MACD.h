#pragma once
#include "Indicator.h"
#include <vector>

class MACDIndicator : public Indicator
{
public:
    int fast = 12;
    int slow = 26;
    int signal = 9;

    const char* Name() const override { return "MACD"; }

    void Init(const std::vector<Candle>& candles) override;
    void OnBar(const Candle& c, int index) override;
    std::vector<IndicatorPlot> Plots() const override;

private:
    std::vector<double> emaFast, emaSlow;
    std::vector<double> macd, signalLine;
    std::vector<IndicatorPlot> plots;
};