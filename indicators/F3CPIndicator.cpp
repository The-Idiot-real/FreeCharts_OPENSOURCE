#include "F3CPIndicator.h"
#include <cmath>

F3CPIndicator::F3CPIndicator() {}

const char* F3CPIndicator::Name() const
{
    return seriesName.empty() ? "F3CP" : seriesName.c_str();
}

void F3CPIndicator::Init(const std::vector<Candle>& candles)
{
    values.clear();
    values.resize(candles.size(), NAN);

    plots.clear();
    plots.push_back(IndicatorPlot{ &values });
}

void F3CPIndicator::Compute(const std::vector<Candle>& candles)
{
    engine.run(candles);

    auto& vars = engine.vm().vars;
    if (vars.empty())
        return;

    // take FIRST variable as plotted series
    auto it = vars.begin();
    seriesName = it->first;
    values = it->second;
}

std::vector<IndicatorPlot> F3CPIndicator::Plots() const
{
    return plots;
}

F3CPEngine& F3CPIndicator::Engine()
{
    return engine;
}