#include "VIDYA.h"
#include <algorithm>
#include <cmath>

static double GetPrice(const Candle& c, PriceSource src)
{
    switch (src)
    {
    case PriceSource::Open:  return c.open;
    case PriceSource::High:  return c.high;
    case PriceSource::Low:   return c.low;
    case PriceSource::HL2:   return (c.high + c.low) * 0.5;
    case PriceSource::HLC3:  return (c.high + c.low + c.close) / 3.0;
    default:                 return c.close;
    }
}

static double CMO(const std::vector<double>& src, int i, int len)
{
    if (i < len) return 0.0;

    double up = 0.0, down = 0.0;
    for (int j = i - len + 1; j <= i; ++j)
    {
        double d = src[j] - src[j - 1];
        if (d >= 0) up += d;
        else down -= d;
    }

    double denom = up + down;
    if (denom == 0.0) return 0.0;

    return std::abs(100.0 * (up - down) / denom);
}

static double ATR(const std::vector<Candle>& c, int i, int len)
{
    double sum = 0.0;
    int count = 0;

    for (int j = std::max(1, i - len + 1); j <= i; ++j)
    {
        double tr = std::max({
            c[j].high - c[j].low,
            std::abs(c[j].high - c[j - 1].close),
            std::abs(c[j].low - c[j - 1].close)
            });
        sum += tr;
        count++;
    }
    return count ? sum / count : 0.0;
}

void VIDYAIndicator::Init(const std::vector<Candle>& candles)
{
    vidya.assign(candles.size(), 0.0);
    trendUp.assign(candles.size(), true);

    plots.clear();
    plots.push_back(IndicatorPlot{ &vidya });
}

void VIDYAIndicator::Compute(const std::vector<Candle>& candles)
{
    const int n = (int)candles.size();
    if (n == 0) return;

    std::vector<double> src(n);
    for (int i = 0; i < n; ++i)
        src[i] = GetPrice(candles[i], source);

    std::vector<double> raw(n, 0.0);
    raw[0] = src[0];

    double alpha = 2.0 / (vidyaLength + 1.0);

    for (int i = 1; i < n; ++i)
    {
        double k = alpha * CMO(src, i, momentumLength) / 100.0;
        raw[i] = k * src[i] + (1.0 - k) * raw[i - 1];
    }

    const int smoothLen = 15;
    std::vector<double> smooth(n, 0.0);

    for (int i = 0; i < n; ++i)
    {
        double sum = 0.0;
        int count = 0;
        for (int j = std::max(0, i - smoothLen + 1); j <= i; ++j)
        {
            sum += raw[j];
            count++;
        }
        smooth[i] = sum / count;
    }

    std::vector<double> atr(n, 0.0);
    std::vector<double> up(n, 0.0), down(n, 0.0);

    for (int i = 0; i < n; ++i)
    {
        atr[i] = ATR(candles, i, 200);
        up[i] = smooth[i] + atr[i] * bandDistance;
        down[i] = smooth[i] - atr[i] * bandDistance;
    }

    bool trend = true;
    for (int i = 0; i < n; ++i)
    {
        if (i > 0)
        {
            if (src[i] > up[i] && src[i - 1] <= up[i - 1]) trend = true;
            if (src[i] < down[i] && src[i - 1] >= down[i - 1]) trend = false;
        }

        trendUp[i] = trend;
        vidya[i] = trend ? down[i] : up[i];
    }
}

std::vector<IndicatorPlot> VIDYAIndicator::Plots() const
{
    return plots;
}
