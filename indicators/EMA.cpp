#include "EMA.h"

EMA::EMA(int p)
    : period(p)
{
    alpha = 2.0 / (period + 1.0);
}

const char* EMA::Name() const
{
    return "EMA";
}

void EMA::Init(const std::vector<Candle>& candles)
{
    ema.assign(candles.size(), 0.0);

    plots.clear();
    plots.push_back(IndicatorPlot{ &ema });
}

void EMA::Compute(const std::vector<Candle>& candles)
{
    if (candles.empty()) return;

    ema[0] = candles[0].close;

    for (size_t i = 1; i < candles.size(); ++i)
    {
        ema[i] = alpha * candles[i].close +
            (1.0 - alpha) * ema[i - 1];
    }
}

std::vector<IndicatorPlot> EMA::Plots() const
{
    return plots;
}
