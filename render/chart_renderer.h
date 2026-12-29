#pragma once

#include <vector>
#include <memory>

#include "imgui.h"
#include "../core/types.h"
#include "../indicators/Indicator.h"

class ChartRenderer
{
public:
    void draw(
        ImDrawList* draw,
        const ImVec2& origin,
        const std::vector<Candle>& candles,
        const ChartView& view,
        const std::vector<std::unique_ptr<Indicator>>& indicators
    );
};
