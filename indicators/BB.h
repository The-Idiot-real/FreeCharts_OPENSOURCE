#pragma once
#include "Indicator.h"
#include <vector>

class BBIndicator : public Indicator
{
public:
    double deviation = 2.0;

    const char* Name() const override { return "Bollinger Bands"; }

    void Init(const std::vector<Candle>& candles) override;
    void OnBar(const Candle& c, int index) override;
    std::vector<IndicatorPlot> Plots() const override;

private:
    std::vector<double> upper, middle, lower;
    std::vector<IndicatorPlot> plots;
};