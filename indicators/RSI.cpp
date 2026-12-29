#include "RSI.h"
#include <cmath>

void RSIIndicator::Init(const std::vector<Candle>& candles)
{
    values.assign(candles.size(), NAN);
    avgGain = avgLoss = 0;

    plots.clear();
    plots.push_back(IndicatorPlot{ &values });
}

void RSIIndicator::OnBar(const Candle& c, int i)
{
    if (i == 0)
        return;

    double change = c.close - c.close;
    double gain = change > 0 ? change : 0;
    double loss = change < 0 ? -change : 0;

    if (i <= length)
    {
        avgGain += gain;
        avgLoss += loss;

        if (i == length)
        {
            avgGain /= length;
            avgLoss /= length;
        }
        return;
    }

    avgGain = (avgGain * (length - 1) + gain) / length;
    avgLoss = (avgLoss * (length - 1) + loss) / length;

    if (avgLoss == 0)
        values[i] = 100;
    else
    {
        double rs = avgGain / avgLoss;
        values[i] = 100.0 - (100.0 / (1.0 + rs));
    }
}

std::vector<IndicatorPlot> RSIIndicator::Plots() const
{
    return plots;
}