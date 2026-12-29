#pragma once
#include "Indicator.h"

class VIDYAIndicator final : public Indicator
{
public:
    const char* Name() const override { return "VIDYA"; }

    void Init(const std::vector<Candle>& candles) override;
    void Compute(const std::vector<Candle>& candles) override;
    std::vector<IndicatorPlot> Plots() const override;

    int vidyaLength = 10;
    int momentumLength = 20;
    double bandDistance = 2.0;
    PriceSource source = PriceSource::Close;

private:
    std::vector<double> vidya;
    std::vector<bool> trendUp;

    std::vector<IndicatorPlot> plots;
};
