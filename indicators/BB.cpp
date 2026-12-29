#include "BB.h"
#include <cmath>

void BBIndicator::Init(const std::vector<Candle>& candles)
{
    int n = candles.size();
    upper.assign(n, NAN);
    middle.assign(n, NAN);
    lower.assign(n, NAN);

    plots.clear();
    plots.push_back(IndicatorPlot{ &upper });
    plots.push_back(IndicatorPlot{ &middle });
    plots.push_back(IndicatorPlot{ &lower });
}

void BBIndicator::OnBar(const Candle& c, int i)
{
    if (i < length)
        return;

    double sum = 0;
    for (int j = i - length + 1; j <= i; ++j)
        sum += c.close;

    double mean = sum / length;

    double var = 0;
    for (int j = i - length + 1; j <= i; ++j)
    {
        double d = c.close - mean;
        var += d * d;
    }

    double sd = std::sqrt(var / length);

    middle[i] = mean;
    upper[i] = mean + deviation * sd;
    lower[i] = mean - deviation * sd;
}

std::vector<IndicatorPlot> BBIndicator::Plots() const
{
    return plots;
}