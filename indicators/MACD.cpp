#include "MACD.h"
#include <cmath>

static double EMA(double price, double prev, int len)
{
    double a = 2.0 / (len + 1.0);
    return a * price + (1.0 - a) * prev;
}

void MACDIndicator::Init(const std::vector<Candle>& candles)
{
    int n = candles.size();
    emaFast.assign(n, NAN);
    emaSlow.assign(n, NAN);
    macd.assign(n, NAN);
    signalLine.assign(n, NAN);

    plots.clear();
    plots.push_back(IndicatorPlot{ &macd });
    plots.push_back(IndicatorPlot{ &signalLine });
}

void MACDIndicator::OnBar(const Candle& c, int i)
{
    if (i == 0)
    {
        emaFast[i] = emaSlow[i] = c.close;
        return;
    }

    emaFast[i] = EMA(c.close, emaFast[i - 1], fast);
    emaSlow[i] = EMA(c.close, emaSlow[i - 1], slow);

    macd[i] = emaFast[i] - emaSlow[i];

    if (i == 1)
        signalLine[i] = macd[i];
    else
        signalLine[i] = EMA(macd[i], signalLine[i - 1], signal);
}

std::vector<IndicatorPlot> MACDIndicator::Plots() const
{
    return plots;
}